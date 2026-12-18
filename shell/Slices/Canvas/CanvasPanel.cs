using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.Platform;

namespace OrionShell.CanvasSlice;

/// A port of the Swift app's ImageCanvas.swift and the picture slot of OrionApp+Canvas.swift:
/// the photograph at the viewport's zoom and pan, the compare split, and what a
/// press on the picture does — pan, the targeted tool's drag, the loupe's hover —
/// and what the wheel and the trackpad do: zoom about the pointer, pan.
/// Order 0, so the overlays (crop, mask, spots, compare) stack over it.
[Panel("canvas", Region.Canvas, 0)]
public sealed class CanvasPanel : Panel {
    readonly TextBlock _start = Hint("Open a photo to start, or a folder to browse a whole shoot.", Faces.Body),
                       _next = Hint("Then drag a slider on the right. The strip below steps through the folder.", Faces.Label);
    readonly StackPanel _welcome;
    readonly NodeGarden _garden = new();   // behind the welcome, at near-zero contrast
    readonly TextBlock _note = new() { FontSize = Faces.Label, Foreground = Palette.Dim, TextAlignment = TextAlignment.Center,
                                       TextWrapping = TextWrapping.Wrap, MaxWidth = 360 };
    readonly StackPanel _choices = new() { Orientation = Orientation.Horizontal, Spacing = Space.Sm, HorizontalAlignment = HorizontalAlignment.Center };
    readonly StackPanel _state;
    readonly BeltLoader _loader = new() { HorizontalAlignment = HorizontalAlignment.Center };
    CanvasState.Scene? _was;   // the scene last shown, so arriving in one starts its motion once
    readonly Drawn _picture;
    readonly SharedPicture _shared = new();   // under _picture: the canvas draws over it
    readonly CopiedPicture _copied = new();   // where _shared does not hold the picture (#386)
    internal CopiedPicture Copied => _copied;
    readonly Halvings _shown = new(), _original = new();
    readonly ClippingMask _clipped = new(), _clippedUnder = new();
    (CanvasState.Scene, int, string) _noted;   // what _note says, for which scene, photo and message
    int _version;   // the shown bitmap is reused render after render: same object, new pixels
    Point? _anchor;
    int? _band;
    readonly List<(ulong T, double V)> _x = [], _y = [];
    Interactive? _host;

    /// Set the first time a photo opens with settings to keep, which is at a window: until then the
    /// welcome carries the first-run hint. Headless there are no settings, so it always does there.
    const string OpenedKey = "photo-opened";
    static bool FirstRun => ShellSettings.Get(OpenedKey, 0) == 0;
    static bool _marked;

    static CanvasPanel() {
        EngineModel.Shared.Opened += MarkOpened;
        if (EngineModel.Shared.Handle != 0) MarkOpened();   // a photo that opened before this class was first used
    }

    /// Once a launch with settings, not on every photo the arrow keys step through: each look reads the file.
    static void MarkOpened() {
        if (_marked || ShellSettings.File == null) return;
        _marked = true;
        if (FirstRun) ShellSettings.Set(OpenedKey, 1);
    }

    public CanvasPanel() {
        _welcome = Welcome(_start, _next);
        Margin = new Thickness(CanvasState.Inset);
        Background = Brushes.Transparent;   // the whole canvas takes a press, as the MTKView does
        _picture = new Drawn(c => {
            var sw = System.Diagnostics.Stopwatch.StartNew();
            Draw(c);
            DrawMilliseconds += sw.Elapsed.TotalMilliseconds;
        });
        // Try again reopens this photo; Skip moves on. Neither takes the arrow keys, which keep browsing.
        _choices.Children.AddRange([
            new StateButton(null, "Try again", () => { var e = EngineModel.Shared; if (e.Current >= 0) e.Open(e.Current); }) { Focusable = false },
            new StateButton(null, "Skip", () => Commands.Run(Library.LibraryModel.Shared.Neighbour(EngineModel.Shared.Current, 1) != null
                                                             ? "next-photo" : "previous-photo")) { Focusable = false },
        ]);
        _state = new StackPanel { Spacing = Space.Md, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center,
                                  Children = { _loader, _note, _choices } };
        Children.AddRange([_shared, _picture, _garden, _welcome, _state]);
        _shared.Arrived += _picture.InvalidateVisual;
        _copied.Arrived += () => { _version++; _picture.InvalidateVisual(); };
        _copied.Showing = Showing;
        // Before the first draw says how wide the picture is: the first copy is not the whole render.
        SizeChanged += (_, e) => {
            _copied.Seed(e.NewSize.Width * (TopLevel.GetTopLevel(this)?.RenderScaling ?? 1));
            Tell();   // a resized view shows more or less of the picture
        };
        CanvasState.Changed += Refresh;
        CompareState.Moved += _picture.InvalidateVisual;   // a divider drag repaints the picture and nothing else
        Clipping.Changed += _picture.InvalidateVisual;
        EngineModel.Shared.Shown.Changed += () => { _version++; Refresh(); };   // the picture: only through this seam
        EngineModel.Shared.PropertyChanged += (_, e) => {
            if (e.PropertyName is nameof(EngineModel.Current) or nameof(EngineModel.Timing)) Refresh();
        };
        // Over the welcome, the garden's nodes light up under the pointer.
        PointerMoved += (_, e) => { if (_garden.IsVisible) _garden.Pointer = e.GetPosition(_garden); };
        PointerExited += (_, _) => _garden.Pointer = null;
        if (CanvasState.Alone("canvas")) CanvasScenes.Canvas();
        Refresh();
    }

    void Refresh() {
        Tell();
        var scene = CanvasState.Now;
        var engine = EngineModel.Shared;
        bool over = Over(scene == CanvasState.Scene.Picture && engine.Opening);
        _garden.IsVisible = _welcome.IsVisible = scene == CanvasState.Scene.Welcome;
        _state.IsVisible = over || scene is CanvasState.Scene.Loading or CanvasState.Scene.Failed;
        _choices.IsVisible = scene == CanvasState.Scene.Failed;
        _note.IsVisible = !over;
        _loader.IsVisible = over || scene == CanvasState.Scene.Loading;
        if (scene != _was) Arrive(scene);
        if (_loader.IsVisible != _loading) Load();
        if (_state.IsVisible && !over) {
            // Failure reads the raw file to say why: once per photo and message, not on every
            // viewport change (a pan over a failed render read 86 MB a frame, #401).
            var key = (scene, engine.Current, engine.Timing);
            if (key != _noted) (_noted, _note.Text) = (key, scene == CanvasState.Scene.Loading ? $"Decoding {engine.CurrentName}" : Failure(engine));
            _note.Foreground = scene == CanvasState.Scene.Loading ? Palette.Dim : Palette.Text;
        }
        _picture.InvalidateVisual();   // same bitmap, new pixels
    }

    /// The loader's light, from the moment it shows until it hides.
    void Load() {
        _loading = _loader.IsVisible;
        if (!_loading) return;
        _loader.Reset();
        Motion.Run(_loader, dt => { _loader.Advance(dt); return _loading; });
    }
    bool _loading;

    /// A kept or embedded picture stands in while the photo decodes: the loader
    /// joins it only once `waiting` has held for OverAfter, as the histogram's
    /// pulse waits, so the usual swap never flashes it. Timed on the clock, not
    /// the loader's frames, which Reduce Motion runs all at once.
    bool Over(bool waiting) {
        if (!waiting) { _overFrom = 0; return false; }
        if (_overFrom == 0) {
            _overFrom = System.Diagnostics.Stopwatch.GetTimestamp();
            Avalonia.Threading.DispatcherTimer.RunOnce(Refresh, OverAfter);
        }
        return System.Diagnostics.Stopwatch.GetElapsedTime(_overFrom) >= OverAfter;
    }
    long _overFrom;
    static readonly TimeSpan OverAfter = TimeSpan.FromMilliseconds(500);

    /// A scene's motion, started once as the canvas arrives in it: the welcome
    /// rises in and its garden starts drifting. It stops when its scene goes.
    /// Under Reduce Motion, Motion.Run runs a frame or two and stops, so
    /// everything simply appears.
    internal void Arrive(CanvasState.Scene scene) {
        _was = scene;
        if (scene != CanvasState.Scene.Welcome) return;
        _start.IsVisible = _next.IsVisible = FirstRun;
        Motion.Run(_garden, dt => { _garden.Advance(dt); return CanvasState.Now == CanvasState.Scene.Welcome; });
        // The rows fade in turn; the rise is the column's, whose transform is ours alone. A row's own
        // transform is not: the Open button animates it for its press, and casting it crashed the app.
        var rows = _welcome.Children.ToArray();
        var rise = new TranslateTransform(0, 10);
        _welcome.RenderTransform = rise;
        foreach (var row in rows) row.Opacity = 0;
        double t = 0, length = 0.5 + rows.Length * 0.07;
        Motion.Run(_welcome, dt => {
            t += dt;
            for (int i = 0; i < rows.Length; i++)
                rows[i].Opacity = OrionShell.Motion.EaseOut.Ease(Math.Clamp((t - i * 0.07) / 0.5, 0, 1));
            rise.Y = 10 * (1 - OrionShell.Motion.EaseOut.Ease(Math.Clamp(t / length, 0, 1)));
            return t < length;
        });
    }

    /// Past fit the engine renders only what is on screen (#22): tells it what
    /// that is, the part of the picture in view and the device pixels it covers,
    /// and what moves it: a hand (a pan renders under it, #401) or a spring,
    /// whose landing renders while it glides.
    void Tell() {
        var size = Bounds.Size;
        double a = CanvasState.ImageAspect;
        var vp = CanvasState.Viewport;
        // A canvas no window shows still hears CanvasState: its view is nobody's, and two
        // canvases telling theirs in turn would each render the other's away.
        if (!Showing() || CropEdit.Previewing || a <= 0 || size.Width <= 0 || size.Height <= 0) return;
        vp.Measure(a, size.Width / size.Height);
        if (ViewAt(null) is not { } seen) return;
        var engine = EngineModel.Shared;
        engine.View = seen;
        if (vp.Held) engine.Pan();
        else if (vp.Live && vp.Landing is { } landing && ViewAt(landing) is { } there) engine.Land(there);
    }

    bool Showing() => TopLevel.GetTopLevel(this) is { IsVisible: true } && IsEffectivelyVisible;

    /// The part of the picture in view at `at` (the zoom and centre on screen
    /// when null), and the device pixels it covers.
    (Rect Uv, PixelSize Pixels)? ViewAt((double Zoom, Point Center)? at) {
        var size = Bounds.Size;
        var whole = CanvasState.Whole(size, at);
        var seen = whole.Intersect(new Rect(size));
        if (seen.Width <= 0 || seen.Height <= 0) return null;
        double scaling = TopLevel.GetTopLevel(this)?.RenderScaling ?? 1;
        return (new Rect((seen.X - whole.X) / whole.Width, (seen.Y - whole.Y) / whole.Height, seen.Width / whole.Width, seen.Height / whole.Height),
                new PixelSize((int)Math.Round(seen.Width * scaling), (int)Math.Round(seen.Height * scaling)));
    }

    /// Seconds of frames a hand holds the view still before that counts as
    /// rest for rendering (not for the spring, which waits for the release):
    /// three frames at 60 Hz, past the gap between a moving hand's events.
    internal const double StillFor = 0.05;
    readonly object _still = new();

    void Still() {
        double waited = 0;
        Motion.Run(_still, dt => {
            if ((waited += dt) < StillFor) return true;
            if (_anchor != null) EngineModel.Shared.Rested();
            return false;
        });
    }

    /// What failed, as far as the shell can tell without the engine's word for it.
    static string Failure(EngineModel engine) {
        string path = engine.Photos[engine.Current], name = engine.CurrentName;
        if (engine.Timing.StartsWith("render failed: ")) return $"Couldn't render {name}: {engine.Timing["render failed: ".Length..]}";
        if (!File.Exists(path)) return $"Couldn't find {name}: it was moved or deleted.";
        // Any photo fails the same way with no GPU the engine can use: never "could not decode" (#393).
        if (Session.OpenFailure(path) is { } why && why.StartsWith("the GPU engine", StringComparison.Ordinal))
            return $"Couldn't open {name}: {why}";
        if (Chrome.CaptureInfo.ReadFile(path) == null) return $"Couldn't read {name}: it isn't a raw file the decoder understands.";
        return $"Couldn't open {name}: the engine could not decode it.";
    }

    protected override void OnAttachedToVisualTree(VisualTreeAttachmentEventArgs e) {
        base.OnAttachedToVisualTree(e);
        var top = TopLevel.GetTopLevel(this);
        CanvasState.FollowShell(top);
        Motion.Attach(top);
        // A scene's motion asked for before there was a window ran once and stopped: start it again on this clock.
        _was = null;
        Refresh();
        // The wheel and the pinch work wherever the pointer is on the canvas, the
        // compare divider and the mask handles included: those are this panel's
        // siblings, so their events bubble to the region and never through here.
        _host = Parent as Interactive ?? this;
        _host.AddHandler(PointerWheelChangedEvent, Wheel);
        _host.AddHandler(PointerTouchPadGestureMagnifyEvent, Magnify);
    }

    protected override void OnDetachedFromVisualTree(VisualTreeAttachmentEventArgs e) {
        base.OnDetachedFromVisualTree(e);
        _host?.RemoveHandler(PointerWheelChangedEvent, Wheel);
        _host?.RemoveHandler(PointerTouchPadGestureMagnifyEvent, Magnify);
        _host = null;
        Motion.Detach(e.RootVisual as TopLevel);
    }

    /// For the bench's pan: this thread's milliseconds in the canvas's draws and
    /// in its pointer moves (the viewport, and every panel that follows it).
    public static double DrawMilliseconds { get; private set; }
    public static double MoveMilliseconds { get; private set; }

    void Draw(DrawingContext c) {
        var engine = EngineModel.Shared;
        double a = CanvasState.ImageAspect;
        var size = Bounds.Size;
        if (CanvasState.Now != CanvasState.Scene.Picture || !engine.Shown.Any || a <= 0 || size.Width <= 0 || size.Height <= 0) {
            _shared.Place(null, default, default, 0);
            return;
        }

        var vp = CanvasState.Viewport;
        vp.Measure(a, size.Width / size.Height);
        var whole = CanvasState.Whole(size);
        double scaling = TopLevel.GetTopLevel(this)?.RenderScaling ?? 1;
        vp.FitScale = CanvasLayout.FrameRect(a, size).Width * scaling / Math.Max(CanvasNative.ImageSize.Width, 1);
        // Past 4× a pixel is a square, not a blur; below it, filtered.
        var mode = vp.FitScale * vp.Zoom > 4 ? BitmapInterpolationMode.None : BitmapInterpolationMode.HighQuality;
        // A region sits where its part of the picture is, and moves with it until the next.
        Rect At(Rect uv) => new(whole.X + uv.X * whole.Width, whole.Y + uv.Y * whole.Height, uv.Width * whole.Width, uv.Height * whole.Height);
        var dest = At(engine.Shown.Graph == Graph.Region ? engine.Shown.Uv : new Rect(0, 0, 1, 1));
        double pixels = dest.Width * scaling;   // the shown picture's width on screen, in device pixels
        // The render straight from the GPU when the shared surface holds it (#317), else its screen-sized copy (#386),
        // which may be of the render before, where its own pixels belong.
        // ponytail: the crop tool's turned clip takes the CPU copy (CompositionVisual.Clip is internal); a mask over the visual lifts that.
        // The clipping overlay reads the copy's pixels, so it takes the copy too.
        bool shared = _shared.Place(CropEdit.Previewing || Clipping.Any ? null : engine.Shown, dest, mode, pixels);
        Bitmap? picture = null;
        if (!shared) {
            picture = _copied.For(engine.Shown, whole.Size, pixels, engine.Interacting || vp.Live);
            if (picture != null) dest = At(_copied.Uv);
            else picture = engine.Shown.Bitmap;
        }

        // The whole picture into its place, clipped to the view (a rubber band shows
        // the surround past its edge), or to the turned frame while the crop tool previews.
        using var clip = c.PushGeometryClip(CropEdit.Previewing ? TurnedFrame(whole) : new RectangleGeometry(new Rect(size)));
        // Around a region, the preview: what a pan uncovers until the next region lands.
        if (dest != whole && engine.Session?.Picture is { } under) {
            var outside = new CombinedGeometry(GeometryCombineMode.Exclude, new RectangleGeometry(whole), new RectangleGeometry(dest));
            using (c.PushGeometryClip(outside)) {
                DrawImage(under, whole);
                if (Clipping.Any && _clippedUnder.For(under, _version) is { } mask) DrawImage(mask, whole);
            }
        }
        if (picture != null) {
            // A copy taken in this very draw is new pixels in the same bitmap: its version too.
            var shown = _shown.For(picture, HashCode.Combine(_version, _copied.Version), dest.Width * scaling);
            DrawImage(shown, dest);
            if (Clipping.Any && _clipped.For(shown, HashCode.Combine(_version, _copied.Version)) is { } mask) DrawImage(mask, dest);
        }
        if (CompareState.Showing && CompareState.Original is { } original) {
            // The split lives in view space: it holds still while the picture pans under it.
            var held = _original.For(original, 0, pixels);
            using (c.PushGeometryClip(CompareState.OriginalSide(CanvasState.DrawnFrame(size))))
                DrawImage(held, whole);
        }

        // Every bitmap here is already the smallest halving at least as wide as its place (CopiedPicture.Level,
        // Halvings), so a downscale is under 2x and bilinear holds it. Skia's HighQuality downscale is mipmapped,
        // and CPU Skia (headless, a software window) rebuilds the chain for every new picture: ~90 ms at fit.
        // Pushed per image and never around them: Avalonia keeps an outer push's mode over an inner one's.
        void DrawImage(Bitmap b, Rect into) {
            var m = mode == BitmapInterpolationMode.None || b.PixelSize.Width < into.Width * scaling ? mode : BitmapInterpolationMode.LowQuality;
            using (c.PushRenderOptions(new RenderOptions { BitmapInterpolationMode = m })) c.DrawImage(b, new Rect(b.Size), into);
        }
    }

    /// While the crop tool previews, the turned frame on the canvas: outside it the
    /// engine's canvas is empty, and the surround shows there as it does in Swift.
    static Geometry TurnedFrame(Rect dest) {
        var (origin, size) = CropEdit.Canvas;
        var corners = CanvasLayout.TurnedFrame(CanvasNative.FrameAspect, EngineModel.Shared.Get("straighten_deg"))
            .Select(p => new Point(dest.X + (p.X - origin.X) / size * dest.Width, dest.Y + (p.Y - origin.Y) / size * dest.Height));
        return new PolylineGeometry(corners.ToList(), true);
    }

    /// `imageUV`: the displayed-picture point under `p`, or null off the picture.
    Point? Uv(Point p) {
        var u = CanvasState.Map(Bounds.Size).ToUnit(p);
        return u.X is >= 0 and <= 1 && u.Y is >= 0 and <= 1 ? u : null;
    }

    /// A view point as a fraction of the view: what zoom keeps still.
    Point Anchor(Point p) => new(p.X / Math.Max(Bounds.Width, 1), p.Y / Math.Max(Bounds.Height, 1));

    /// A hand on the viewport, which first learns this view's shape.
    Viewport Hold() {
        Motion.Stop(this);   // a wheel's pending rest: the new hand outlives it
        var vp = CanvasState.Viewport;
        vp.Measure(CanvasState.ImageAspect, Bounds.Width / Math.Max(Bounds.Height, 1));
        vp.Begin();
        return vp;
    }

    /// After a wheel or pinch event: settle now if AppKit says the fingers are off
    /// (no latency on the way back), else 80 ms of frames after the last event,
    /// which is how long a pinch's or a scroll's events can pause and still be one gesture.
    void Rest() {
        if (CanvasNative.GestureEnded() == true) { CanvasState.Viewport.Settle(); return; }
        double waited = 0;
        Motion.Run(this, dt => {
            if ((waited += dt) < 0.08) return true;
            CanvasState.Viewport.Settle();
            return false;
        });
    }

    /// ImageCanvas.swift `handleScroll`: ⌘ (Ctrl) or a mouse wheel zooms about
    /// the pointer; a trackpad's two fingers pan, the content under them 1:1.
    void Wheel(object? sender, PointerWheelEventArgs e) {
        var d = e.Delta;
        var (precise, points) = Scroll.Read(e);   // a wheel zooms, a touchpad pans
        bool zoomKey = e.KeyModifiers.HasFlag(KeyModifiers.Meta) || e.KeyModifiers.HasFlag(KeyModifiers.Control);
        // At fit there is nothing to pan: a two-finger sideways swipe steps photos, as Photos does.
        if (precise && !zoomKey && CanvasState.Viewport.IsFit && Math.Abs(d.X) > Math.Abs(d.Y)) {
            Swipe(d.X * points, e.Timestamp);
            e.Handled = true;
            return;
        }
        var vp = Hold();
        if (!precise || e.KeyModifiers.HasFlag(KeyModifiers.Meta) || e.KeyModifiers.HasFlag(KeyModifiers.Control))
            vp.ZoomBy(Math.Exp(0.01 * d.Y * points), Anchor(e.GetPosition(this)));
        else
            vp.Pan(new Vector(d.X * points / Math.Max(Bounds.Width, 1), d.Y * points / Math.Max(Bounds.Height, 1)));
        Rest();
        e.Handled = true;
    }

    /// Points of sideways travel that make a swipe, and the pause that starts a new one where
    /// AppKit gives no gesture phase (Windows, Linux). The pause is read on the events' own
    /// clock, not when the UI thread gets to them: a thread busy opening the photo the swipe
    /// stepped to delivers the rest of the gesture late, all at once.
    const double SwipeStep = 80, SwipeGapMs = 300;
    double _swipe;
    bool _swiped;
    ulong _swipeAt;
    /// Photo steps a swipe has made: the selftest's count (one a gesture, however far it goes).
    internal static int Swiped;

    /// One step a gesture: fingers left (content moving left, natural scrolling) is the next photo.
    /// The momentum glide after the fingers lift is not a second swipe.
    void Swipe(double dx, ulong at) {
        if (CanvasNative.Momentum()) return;
        if (at < _swipeAt || at - _swipeAt > SwipeGapMs) (_swipe, _swiped) = (0, false);
        _swipeAt = at;
        if (!_swiped && Math.Abs(_swipe += dx) >= SwipeStep) {
            _swiped = true;
            Swiped++;
            Commands.Run(_swipe < 0 ? "next-photo" : "previous-photo");
        }
        if (CanvasNative.GestureEnded() == true) (_swipe, _swiped) = (0, false);
    }

    /// ImageCanvas.swift `handleMagnify`: the trackpad pinch (NSEvent magnify,
    /// raised by Avalonia as PointerTouchPadGestureMagnify), 1:1 about the pointer.
    void Magnify(object? sender, PointerDeltaEventArgs e) {
        Hold().ZoomBy(1 + Math.Max(e.Delta.X, -0.9), Anchor(e.GetPosition(this)));
        Rest();
        e.Handled = true;
    }

    protected override void OnPointerPressed(PointerPressedEventArgs e) {
        var engine = EngineModel.Shared;
        var p = e.GetPosition(this);
        if (e.GetCurrentPoint(this).Properties.IsRightButtonPressed) { CanvasState.Viewport.Reset(); return; }

        // The mask colour picker consumes the click and disarms: a pick, not a mode.
        if (engine.Tool == CanvasTool.MaskColor) {
            // Engine+Mask.swift's pickMaskColor: the scene colour under the click, not the edited one.
            if (Uv(p) is { } at && CanvasNative.Sample(at) is { } picked) Masks.MaskGroup.Shared.PickColor(picked.Scene, picked.Display);
            engine.Tool = CanvasTool.None;
            return;
        }
        // The white balance selector: one pick, then disarmed, as Lightroom's.
        if (engine.Tool == CanvasTool.WhiteBalance) {
            if (Uv(p) is { } at) Develop.WhiteBalanceTools.Pick(at);
            engine.Tool = CanvasTool.None;
            return;
        }
        if (engine.Tool == CanvasTool.Targeted && Uv(p) is { } uv && CanvasNative.Sample(uv) is { } s
            && ColorLoupe.Hue(s.Scene) is { } hue) {
            _band = ColorLoupe.Band(hue);
            Develop.TargetedAdjust.Begin((Develop.HueBand)_band);   // the mixer follows the pick
            engine.BeginInteraction();
        } else if (e.ClickCount == 2) {
            // A double-click: 1:1 about the point clicked, or back to fit, by spring.
            var vp = CanvasState.Viewport;
            vp.AnimateZoom(vp.PastFit ? 1 : 1 / Math.Max(vp.FitScale, 0.0001), Anchor(p));
            return;
        } else {
            Hold();
            _x.Clear();
            _y.Clear();
        }
        _anchor = p;
        e.Pointer.Capture(this);
    }

    protected override void OnPointerMoved(PointerEventArgs e) {
        var sw = System.Diagnostics.Stopwatch.StartNew();
        try { Move(e); } finally { MoveMilliseconds += sw.Elapsed.TotalMilliseconds; }
    }

    void Move(PointerEventArgs e) {
        var p = e.GetPosition(this);
        CanvasState.Pointer = Anchor(p);
        ColorLoupe.Track(p, Bounds.Size);
        if (_anchor is not { } anchor) return;
        double dx = (p.X - anchor.X) / Math.Max(Bounds.Width, 1), dy = (p.Y - anchor.Y) / Math.Max(Bounds.Height, 1);
        _anchor = p;

        // Armed, a vertical drag adjusts the band under the cursor; up increases.
        if (_band is { } band) {
            // The mode the Color panel chose: hue, saturation (the default) or luminance.
            var engine = EngineModel.Shared;
            string field = Develop.TargetedAdjust.Field(Develop.TargetedAdjust.Current);
            engine.Set(field, Math.Clamp(engine.Get(field, band) - (float)dy * 2, -1, 1), band);
            return;
        }
        // The picture follows the hand 1:1, and past an edge with growing resistance.
        var vp = CanvasState.Viewport;
        vp.Pan(new Vector(dx, dy));
        _x.Add((e.Timestamp, vp.Raw.X));
        _y.Add((e.Timestamp, vp.Raw.Y));
        Still();
    }

    protected override void OnPointerReleased(PointerReleasedEventArgs e) => Let(e.Timestamp, e.Pointer);

    protected override void OnPointerCaptureLost(PointerCaptureLostEventArgs e) => Let(0, null);

    /// The hand let go: a flick carries on at its speed (Apple's projection), a
    /// placed drag stays, and past an edge it springs back.
    void Let(ulong now, IPointer? pointer) {
        if (_anchor == null) return;
        _anchor = null;
        Motion.Stop(_still);
        pointer?.Capture(null);
        if (_band != null) {
            _band = null;
            Develop.TargetedAdjust.End();
            EngineModel.Shared.EndInteraction();
            return;
        }
        CanvasState.Viewport.Settle(now == 0 ? default : new Vector(Motion.Velocity(_x, now), Motion.Velocity(_y, now)));
    }

    protected override void OnPointerExited(PointerEventArgs e) {
        CanvasState.Pointer = null;
        CanvasState.ClearHover();
    }

    /// The welcome mark's size and glow, as the brand sets them (#407): 112 points,
    /// and a soft light of its own brightest star (Alnilam, read from the file) at 16%.
    public const double WelcomeMark = 112;
    static readonly Color Alnilam = BrandArt.Load("symbol-animatable.svg").Shapes.Single(s => s.Id == "star-mid").Fill!.Value;

    /// Nothing open yet: the mark, the name, one line, and the two ways in, a photo (the one primary
    /// button) or a folder. On a first run `start` says where to begin and `next` where to go after.
    static StackPanel Welcome(TextBlock start, TextBlock next) => new() {
        HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center, Spacing = Space.Sm,
        Children = {
            new Artwork("welcome-mark.svg", WelcomeMark) {
                HorizontalAlignment = HorizontalAlignment.Center,
                Effect = new DropShadowEffect { OffsetX = 0, OffsetY = 0, BlurRadius = 18, Color = Alnilam, Opacity = 0.16 },
            },
            new TextBlock { Text = "Orion", FontSize = Faces.Display, FontWeight = FontWeight.SemiBold, HorizontalAlignment = HorizontalAlignment.Center },
            new TextBlock { Text = "A darkroom for raw files.", Foreground = Palette.Dim, HorizontalAlignment = HorizontalAlignment.Center },
            new StackPanel { Spacing = Space.Md, Margin = new Thickness(0, Space.Lg, 0, 0), Children = {
                start,
                new StackPanel { Orientation = Orientation.Horizontal, Spacing = Space.Sm, HorizontalAlignment = HorizontalAlignment.Center, Children = {
                    new StateButton(null, "Open a photo", () => Commands.Run("open-photo"), ButtonKind.Primary) { Height = 28 },
                    new StateButton(null, "Open a folder", () => Commands.Run("open-folder")) { Height = 28 },
                } },
                next,
            } },
            new TextBlock { Text = "ARW, DNG, NEF, CR2, CR3, RAF, ORF, RW2. Sony is the tested one.", FontSize = Faces.Mark,
                            Foreground = Palette.Dim, Margin = new Thickness(0, Space.Sm, 0, 0), HorizontalAlignment = HorizontalAlignment.Center },
        },
    };

    /// Label, not Dim: Dim on the surround is 4.2:1, under the 4.5 words need.
    static TextBlock Hint(string text, double size) => new() {
        Text = text, FontSize = size, Foreground = Palette.Label, TextWrapping = TextWrapping.Wrap,
        TextAlignment = TextAlignment.Center, HorizontalAlignment = HorizontalAlignment.Center,
    };
}

/// CanvasReduce.swift's chain, on the CPU: a picture halved by 2 × 2 boxes as
/// many times as the screen allows, once per picture, never per frame. Measured
/// in the window with compare on over a 24 MP render: drawn from the render
/// itself a divider frame took 33 ms, Skia sampling two 24 MP bitmaps down every
/// frame; drawn from the halvings, 16.7 ms, the display's own rate.
/// ponytail: halved on the UI thread, ~40 ms once per full render; a worker if that shows.
sealed class Halvings {
    Bitmap? _source;
    int _version;
    readonly List<WriteableBitmap> _levels = [];

    /// `source`, or its smallest halving still at least `pixels` wide.
    public Bitmap For(Bitmap source, int version, double pixels) {
        if (source != _source || version != _version) {
            foreach (var level in _levels) level.Dispose();   // 6 MB and less each, freed now rather than by a finalizer
            _levels.Clear();
            (_source, _version) = (source, version);
        }
        Bitmap b = source;
        for (int i = 0; b.PixelSize.Width / 2 >= pixels && b is WriteableBitmap w; i++) {
            if (i == _levels.Count) _levels.Add(Halve(w));
            b = _levels[i];
        }
        return b;
    }

    static unsafe WriteableBitmap Halve(WriteableBitmap source) {
        using var s = source.Lock();
        int w = s.Size.Width / 2, h = s.Size.Height / 2, ss = s.RowBytes;
        var half = new WriteableBitmap(new PixelSize(w, h), s.Dpi, s.Format, AlphaFormat.Opaque);
        using var d = half.Lock();
        nint from = s.Address, to = d.Address;
        int ds = d.RowBytes;
        Parallel.For(0, h, y => {
            byte* a = (byte*)from + 2L * y * ss, b = a + ss, o = (byte*)to + (long)y * ds;
            for (int x = 0; x < w; x++, a += 8, b += 8, o += 4)
                for (int k = 0; k < 4; k++) o[k] = (byte)((a[k] + a[k + 4] + b[k] + b[k + 4] + 2) >> 2);
        });
        return half;
    }
}
