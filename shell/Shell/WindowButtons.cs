using Avalonia;
using Avalonia.Automation;
using Avalonia.Controls;
using Avalonia.Controls.Chrome;
using Avalonia.Input;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Media.Immutable;

namespace OrionShell;

/// macOS's traffic lights, drawn by the window on the systems that have none: close,
/// minimise and full screen at the toolbar's left, where a Mac puts its own, so the
/// toolbar is the title bar everywhere. Hovering the group shows all three glyphs; a
/// window in the background shows them grey until the pointer comes back.
public sealed class WindowButtons : StackPanel {
    /// The one platform check. macOS keeps its own buttons, which carry tiling,
    /// Option-click zoom and full-screen spaces. ORION_CHROME=custom draws these there
    /// too, to see the Windows and Linux toolbar on a Mac; a test sets it.
    public static bool Custom = !OperatingSystem.IsMacOS() || Environment.GetEnvironmentVariable("ORION_CHROME") == "custom";

    /// macOS's geometry: 12 px lights on 20 px centres, the first 20 px in from the window's edge.
    const double Diameter = 12, Pitch = 20, Edge = 20;

    public WindowButtons() {
        Orientation = Orientation.Horizontal;
        HorizontalAlignment = HorizontalAlignment.Left;
        VerticalAlignment = VerticalAlignment.Center;
        Margin = new Thickness(Edge - (Pitch - Diameter) / 2, 0, 0, 0);
        Background = Brushes.Transparent;   // the gaps are the group's: crossing one keeps the glyphs up
        Children.AddRange([
            new Light("close-window", "Close", Palette.TrafficClose, Glyph.Close),
            new Light("minimise-window", "Minimise", Palette.TrafficMinimise, Glyph.Minimise),
            new Light("full-screen", "Full screen", Palette.TrafficFullScreen, Glyph.FullScreen),
        ]);
        // Windows 11 offers Snap Layouts over whatever hit-tests as the maximise button (HTMAXBUTTON),
        // as a Mac offers tiling over its green button. Avalonia still hands this one the click.
        WindowDecorationProperties.SetElementRole(Children[2], WindowDecorationsElementRole.MaximizeButton);
    }

    /// The toolbar is the title bar: a press that no control took moves the window, and a
    /// double press maximises or restores it. A button takes its own press, so it never drags.
    public static void Drag(Window window, Control toolbar) =>
        toolbar.PointerPressed += (_, e) => {
            if (!e.GetCurrentPoint(toolbar).Properties.IsLeftButtonPressed || window.WindowState == WindowState.FullScreen) return;
            if (e.ClickCount == 2) Toggle(window, WindowState.Maximized);
            else window.BeginMoveDrag(e);
        };

    static WindowState _beforeFullScreen;

    /// Into `state`, or out of it to where the window was: full screen returns to maximised if it came from there.
    public static void Toggle(Window window, WindowState state) {
        if (window.WindowState == state) {
            window.WindowState = state == WindowState.FullScreen ? _beforeFullScreen : WindowState.Normal;
            return;
        }
        if (state == WindowState.FullScreen) _beforeFullScreen = window.WindowState;
        window.WindowState = state;
    }

    Window? _window;

    protected override void OnAttachedToVisualTree(VisualTreeAttachmentEventArgs e) {
        base.OnAttachedToVisualTree(e);
        _window = TopLevel.GetTopLevel(this) as Window;
        if (_window != null) _window.PropertyChanged += Repaint;
    }

    protected override void OnDetachedFromVisualTree(VisualTreeAttachmentEventArgs e) {
        if (_window != null) _window.PropertyChanged -= Repaint;
        base.OnDetachedFromVisualTree(e);
    }

    void Repaint(object? sender, AvaloniaPropertyChangedEventArgs e) {
        if (e.Property == WindowBase.IsActiveProperty || e.Property == Window.WindowStateProperty) Repaint();
    }

    void Repaint() { foreach (var light in Children) light.InvalidateVisual(); }

    protected override void OnPropertyChanged(AvaloniaPropertyChangedEventArgs change) {
        base.OnPropertyChanged(change);
        if (change.Property == IsPointerOverProperty || change.Property == IsKeyboardFocusWithinProperty) Repaint();
    }

    public enum Glyph { Close, Minimise, FullScreen }

    /// One light: a button with no template, drawn in Render, that runs its command by name.
    public sealed class Light : Button {
        static readonly IBrush Ink = new ImmutableSolidColorBrush(((ISolidColorBrush)Palette.Groove).Color, 0.6);
        static readonly IBrush Shade = new ImmutableSolidColorBrush(((ISolidColorBrush)Palette.Groove).Color, 0.25);
        static readonly IPen Stroke = new Pen(Ink, 1.2, lineCap: PenLineCap.Round);

        public string Runs { get; }
        readonly IBrush _fill;
        readonly Glyph _glyph;
        bool _keyboardFocus;

        public Light(string command, string name, IBrush fill, Glyph glyph) {
            (Runs, _fill, _glyph) = (command, fill, glyph);
            Width = Height = Pitch;
            FocusAdorner = null;
            AutomationProperties.SetName(this, name);
            Click += (_, _) => Commands.Run(command);
        }

        protected override void OnPropertyChanged(AvaloniaPropertyChangedEventArgs change) {
            base.OnPropertyChanged(change);
            if (change.Property == IsPressedProperty) InvalidateVisual();
        }

        protected override void OnGotFocus(FocusChangedEventArgs e) {
            base.OnGotFocus(e);
            _keyboardFocus = e.NavigationMethod is NavigationMethod.Tab or NavigationMethod.Directional;
            InvalidateVisual();
        }

        protected override void OnLostFocus(FocusChangedEventArgs e) {
            base.OnLostFocus(e);
            _keyboardFocus = false;
            InvalidateVisual();
        }

        public override void Render(DrawingContext c) {
            var group = Parent as Control;
            bool glyphs = group is { IsPointerOver: true } or { IsKeyboardFocusWithin: true };
            var window = TopLevel.GetTopLevel(this) as Window;
            const double r = Diameter / 2;
            var o = new Point(Bounds.Width / 2, Bounds.Height / 2);
            c.DrawEllipse(glyphs || window is not { IsActive: false } ? _fill : Palette.Rail, null, o, r, r);
            if (IsPressed) c.DrawEllipse(Shade, null, o, r, r);
            if (glyphs) Draw(c, o, window?.WindowState == WindowState.FullScreen);
            if (_keyboardFocus) StateButton.DrawFocusRing(c, new Rect(o.X - r, o.Y - r, Diameter, Diameter), r);
        }

        void Draw(DrawingContext c, Point o, bool full) {
            switch (_glyph) {
                case Glyph.Close:   // one path, so the translucent ink does not darken where the strokes cross
                    var x = new StreamGeometry();
                    using (var k = x.Open()) {
                        k.BeginFigure(o + new Vector(-2.5, -2.5), false); k.LineTo(o + new Vector(2.5, 2.5)); k.EndFigure(false);
                        k.BeginFigure(o + new Vector(-2.5, 2.5), false); k.LineTo(o + new Vector(2.5, -2.5)); k.EndFigure(false);
                    }
                    c.DrawGeometry(null, Stroke, x);
                    break;
                case Glyph.Minimise:
                    c.DrawLine(Stroke, o + new Vector(-3, 0), o + new Vector(3, 0));
                    break;
                case Glyph.FullScreen:
                    // Two triangles on the diagonal pointing out to the corners; in full screen, in to the centre.
                    double at = full ? 1 : 3, leg = full ? -3.5 : 3.5;
                    Triangle(c, o + new Vector(-at, -at), leg);
                    Triangle(c, o + new Vector(at, at), -leg);
                    break;
            }
        }

        /// A right-angled triangle with its corner at `p` and both legs `leg` long, along x and y.
        static void Triangle(DrawingContext c, Point p, double leg) {
            var g = new StreamGeometry();
            using (var k = g.Open()) {
                k.BeginFigure(p, true);
                k.LineTo(p + new Vector(leg, 0));
                k.LineTo(p + new Vector(0, leg));
                k.EndFigure(true);
            }
            c.DrawGeometry(Ink, null, g);
        }
    }
}
