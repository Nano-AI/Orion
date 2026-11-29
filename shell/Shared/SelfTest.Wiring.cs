using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.LogicalTree;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.Styling;
using Avalonia.Threading;
using Avalonia.VisualTree;
using OrionShell.CanvasSlice;
using OrionShell.Chrome;
using OrionShell.Develop;
using OrionShell.Library;
using OrionShell.Sheets;

namespace OrionShell;

/// Stage 1c (#315): the commands the toolbar and keys reach, compare's one
/// state, the gallery, undo, the trash's confirmation, and the drag picture.
static partial class SelfTest {
    static partial void WiringChecks() {
        Check(Application.Current!.TryGetResource("SystemAccentColor", ThemeVariant.Dark, out var accent)
              && accent is Color c && c == ((ISolidColorBrush)Palette.Accent).Color, "Fluent's SystemAccentColor is Palette.Accent");
        Check(GalleryMode.Moved(0, GalleryMode.Direction.Right, 3, 5) == 1 && GalleryMode.Moved(3, GalleryMode.Direction.Up, 3, 5) == 0
              && GalleryMode.Moved(2, GalleryMode.Direction.Down, 3, 5) == 4 && GalleryMode.Moved(4, GalleryMode.Direction.Down, 3, 5) == 4
              && GalleryMode.Moved(0, GalleryMode.Direction.Left, 3, 5) == 0, "gallery arrows follow GalleryLayout.move");
        var plan = ExportRun.Plan(["/a/x.arw", "/b/x.arw"], "/out", "jpg", p => p == Path.Combine("/out", "x.jpg"));
        Check(plan.Select(j => j.Destination).SequenceEqual([Path.Combine("/out", "x-2.jpg"), Path.Combine("/out", "x-3.jpg")]), "batch names never overwrite (BatchExport.plan)");
        Check(ExportRun.Plan(["/a/X.arw", "/b/x.arw", "/c/caf\u00e9.arw", "/d/cafe\u0301.arw"], "/out", "jpg", _ => false).Select(j => j.Destination)
                  .SequenceEqual([Path.Combine("/out", "X.jpg"), Path.Combine("/out", "x-2.jpg"),
                                  Path.Combine("/out", "caf\u00e9.jpg"), Path.Combine("/out", "cafe\u0301-2.jpg")]),
              "names that differ only in case or in how an accent is written never share a file");

        var engine = EngineModel.Shared;
        if (engine.Handle == 0) return;
        UndoChecks(engine);
        UndoPerPhoto(engine);
        CompareChecks(engine);
        CompareSwitch(engine);
        DragPictureChecks(engine);
        GalleryChecks(engine);
        TrashChecks(engine);
        ExportChecks(engine);
        CommandSweep();
    }

    static void UndoChecks(EngineModel engine) {
        EditHistory.Restart();   // a clean history: earlier checks' settled renders are steps too
        float ev = engine.Get("exposure_ev"), contrast = engine.Get("contrast");
        // Renders slower than the fold window. EditHistory's static constructor, which Restart
        // has run, subscribed first, so the sleep is render time and not a pause.
        int slower = (int)EditHistory.Coalesce.TotalMilliseconds + 100;
        Action slow = () => Thread.Sleep(slower);
        engine.Rendering += slow;
        engine.Set("exposure_ev", ev + 1);
        engine.Set("exposure_ev", ev + 1.5f);   // the same control at once: one step, however long it renders
        engine.Rendering -= slow;
        Check(EditHistory.CanUndo && EditHistory.UndoLabel == "exposure_ev", $"an edit is one undo step named for its field ('{EditHistory.UndoLabel}')");
        engine.Set("contrast", contrast + 0.2f);
        Commands.Run("undo");
        Check(engine.Get("contrast") == contrast && engine.Get("exposure_ev") == ev + 1.5f, "undo restores the last control only");
        Thread.Sleep(slower);
        engine.Set("exposure_ev", ev + 2);   // after a pause: a step of its own
        Commands.Run("undo");
        float once = engine.Get("exposure_ev");
        Commands.Run("undo");
        Check(once == ev + 1.5f && engine.Get("exposure_ev") == ev && !EditHistory.CanUndo,
              $"undo: two edits of one control at once are one step however long each renders, one after a pause its own ({once - ev:+0.0;-0.0;0}, then {engine.Get("exposure_ev") - ev:+0.0;-0.0;0} EV)");
        Commands.Run("redo");
        Check(engine.Get("exposure_ev") == ev + 1.5f && EditHistory.CanRedo, "redo puts it back");
        Commands.Run("reset-adjustments");
        Check(engine.Get("exposure_ev") == ev && engine.Get("contrast") == contrast && EditHistory.UndoLabel == "Reset" && !EditHistory.CanRedo,
              "reset is the as-shot look, one step, and drops the redo tail");
        Commands.Run("undo");
        Check(engine.Get("exposure_ev") == ev + 1.5f, "a reset undoes");
        engine.Set("exposure_ev", ev);
    }

    /// Each photo keeps its own history across a switch, as Lightroom's does:
    /// two photos of one raw, so the same pixels and two histories.
    static void UndoPerPhoto(EngineModel engine) {
        var list = engine.Photos.ToList();
        int current = engine.Current;
        string dir = Directory.CreateTempSubdirectory("orion-undo-").FullName;
        try {
            string a = Path.Combine(dir, "a.ARW"), b = Path.Combine(dir, "b.ARW");
            File.CreateSymbolicLink(a, list[current]);
            File.CreateSymbolicLink(b, list[current]);
            engine.Load([a, b]);
            void Go(int i) { engine.Open(i); Arrived(engine); }
            Go(0);
            float ev = engine.Get("exposure_ev");
            engine.Set("exposure_ev", ev + 1);
            Go(1);
            bool fresh = !EditHistory.CanUndo;
            engine.Set("contrast", engine.Get("contrast") + 0.2f);
            Go(0);
            bool kept = EditHistory.CanUndo && EditHistory.UndoLabel == "exposure_ev";
            Commands.Run("undo");
            bool undone = engine.Get("exposure_ev") == ev && !EditHistory.CanUndo && EditHistory.CanRedo;
            Go(1);
            Check(fresh && kept && undone && EditHistory.UndoLabel == "contrast" && !EditHistory.CanRedo,
                  $"undo survives a switch of photos: A's edit undoes after B, and B's history is its own (B fresh {fresh}, A kept {kept}, A undone {undone}, B's step '{EditHistory.UndoLabel}')");
        } finally {
            engine.Load(list);
            engine.Open(current);
            Arrived(engine);
            Directory.Delete(dir, recursive: true);
        }
    }

    /// The toolbar and the canvas read one compare state: toggling either way, both follow.
    static void CompareChecks(EngineModel engine) {
        float ev = engine.Get("exposure_ev");
        engine.Set("exposure_ev", ev + 2);   // edited far brighter than the original
        var toolbar = new ToolbarPanel();
        var canvas = new CanvasPanel();
        var overlay = new CompareOverlay();
        Grid.SetRow(canvas, 1);
        Grid.SetRow(overlay, 1);
        var window = Show(new Grid { RowDefinitions = new("Auto,*"), Children = { toolbar, canvas, overlay } });
        StateButton Compare() => toolbar.GetVisualDescendants().OfType<StateButton>().First(b => b.Label == "Compare");

        var edited = Halves(window, canvas);
        Commands.Run("compare");
        var (left, right) = Halves(window, canvas);
        Check(CompareState.Comparing && Compare().On && Commands.CanRun("swap-split")
              && left < edited.Left - 10 && Math.Abs(right - edited.Right) < 2,
              $"compare on: the toolbar says so and the canvas shows the original on the left ({edited.Left:0} → {left:0}, right {right:0})");
        for (int i = 0; i < 3; i++) CanvasState.Touch();   // repaints must not move the labels
        window.UpdateLayout();
        var frame = CanvasState.DrawnFrame(overlay.Bounds.Size);
        double Centre(string text) => overlay.GetVisualDescendants().OfType<TextBlock>().FirstOrDefault(t => t.Text == text)?.Parent is Border b
            ? b.Bounds.Center.X : double.NaN;
        Check(Math.Abs(Centre("Original") - (frame.X + frame.Width * 0.25)) < 2 && Math.Abs(Centre("Edited") - (frame.X + frame.Width * 0.75)) < 2,
              $"the compare labels stay centred in their halves ({Centre("Original"):0}, {Centre("Edited"):0} in {frame})");
        Commands.Run("compare");
        (left, right) = Halves(window, canvas);
        Check(!CompareState.Comparing && !Compare().On && Math.Abs(left - edited.Left) < 2,
              $"compare off: the toolbar and the canvas both say so (left {left:0})");
        CompareState.SetSplit(0.5);   // any other route in (the overlay's drag) reaches the toolbar too
        Dispatcher.UIThread.RunJobs();
        Check(Compare().On, "a split set without the button still lights the button");
        CompareState.Clear();
        window.Close();
        engine.Set("exposure_ev", ev);
    }

    /// Switching photos while comparing: the split is gone the moment the next photo's picture is up,
    /// not once its session has decoded. The canvas draws the split only while Showing (CanvasPanel.Draw).
    static void CompareSwitch(EngineModel engine) {
        var list = engine.Photos.ToList();
        int current = engine.Current;
        string dir = Directory.CreateTempSubdirectory("orion-compare-switch-").FullName;
        try {
            var links = Enumerable.Range(0, 6).Select(i => Path.Combine(dir, $"f{i}{Path.GetExtension(list[current])}")).ToList();
            foreach (var link in links) File.CreateSymbolicLink(link, list[current]);
            engine.Load(links);
            OpenAndWait(engine, 0);
            OpenAndWait(engine, 5);
            // Six photos are more than the cache decodes beside the one on screen (CachePlan.SessionSlots, up to 4):
            // photo 0 keeps its picture and loses its session. A change to that size is what "decoding False" means.
            Pump(() => !engine.Cache.Busy, 30);
            Commands.Run("compare");
            Pump(() => CompareState.Original?.PixelSize.Width >= CanvasNative.ImageSize.Width, 60);   // the sharp one: its worker is done with the links
            bool showing = CompareState.Showing;
            LibraryModel.Shared.ClickStrip(LibraryModel.Shared.Photos[0], PhotoSelection.Modifiers.None);
            bool decoding = engine.Opening && engine.Shown.Bitmap != null;
            Check(showing && decoding && !CompareState.Showing && !CompareState.Comparing,
                  $"a switch while comparing drops the split as the next photo's picture goes up (showing before {showing}, decoding {decoding}, " +
                  $"showing after {CompareState.Showing}, comparing {CompareState.Comparing})");
        } finally {
            CompareState.Clear();
            engine.Load(list);
            OpenAndWait(engine, current);
            Directory.Delete(dir, recursive: true);
        }
    }

    /// The drag picture: the quarter-size preview lands on exactly the full
    /// picture's rectangle, and each is drawn faithfully from its own bitmap.
    static void DragPictureChecks(EngineModel engine) {
        var canvas = new CanvasPanel();
        var window = Show(canvas);
        float ev = engine.Get("exposure_ev");
        engine.BeginInteraction();
        engine.Set("exposure_ev", ev + 0.5f);
        var (previewRect, previewError) = Drawn(window, canvas, engine.Shown.Bitmap!);
        bool preview = engine.Shown.Graph == Graph.Preview;
        engine.EndInteraction();
        var (fullRect, fullError) = Drawn(window, canvas, engine.Shown.Bitmap!);
        engine.Set("exposure_ev", ev);
        window.Close();
        Check(preview && previewRect == fullRect && previewRect.Width > 100,
              $"the drag picture fits the full picture's rectangle ({previewRect} vs {fullRect})");
        Check(previewError < 3 && fullError < 3,
              $"the canvas draws each graph as its bitmap holds it (mean block error {previewError:0.0} preview, {fullError:0.0} full)");
    }

    static void GalleryChecks(EngineModel engine) {
        var window = new MainWindow();
        window.Show();
        Dispatcher.UIThread.RunJobs();
        var face = window.FindControl<Control>("DevelopFace")!;
        var gallery = window.FindControl<Grid>("GalleryHost")!;
        Commands.Run("gallery");
        Dispatcher.UIThread.RunJobs();
        Check(GalleryMode.On && gallery.IsVisible && !face.IsVisible && gallery.Children.Count == 1 && GalleryMode.Focus == LibraryModel.Shared.Open,
              "G shows the gallery in place of the canvas, focused on the open photo");
        Check(!Commands.CanRun("compare") && !Commands.CanRun("fit") && !Commands.CanRun("reset-adjustments"),
              "the canvas's commands grey out in the gallery");
        Check(Press(window, Key.D9) && CanvasState.Viewport.IsFit, "the gallery swallows the canvas keys");
        if (engine.Photos.Count >= 2) {
            var open = LibraryModel.Shared.Open!;
            Press(window, Key.Right);
            var focus = GalleryMode.Focus!;
            int stars = focus.Rating;
            Commands.Run("rate-3");
            Check(focus != open && focus.Rating == 3 && engine.Current == open.Index,
                  "an arrow moves the focus, not the canvas, and the keys rate the focus");
            LibraryModel.Shared.SetRating(focus, stars);
            Press(window, Key.Left);
        }
        Press(window, Key.Escape);
        Check(!GalleryMode.On && face.IsVisible && !gallery.IsVisible, "Escape leaves the gallery for the canvas, which never closed");
        window.Close();
    }

    static void TrashChecks(EngineModel engine) {
        FreedesktopTrashCheck();
        var open = LibraryModel.Shared.Open!;
        var moved = new List<string>();
        var dialog = Trash.Dialog([open], p => { moved.Add(p); return null; });
        Button Pressing(string title) => dialog.GetLogicalDescendants().OfType<StateButton>().First(b => b.Label == title);
        Check(dialog.Title == $"Move {open.Name} to the Trash?" && Trash.Question([open, open]) == "Move 2 photos to the Trash?",
              "the trash asks the counted question");
        Pressing("Cancel").RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Check(moved.Count == 0, "Cancel moves nothing");
        if (engine.Photos.Count < 2) return;
        var list = engine.Photos.ToList();
        int current = engine.Current;
        float ev = engine.Get("exposure_ev");
        var other = LibraryModel.Shared.Photos.First(p => p != open);
        engine.Set("exposure_ev", ev + 0.7f);
        dialog = Trash.Dialog([other], p => { moved.Add(p); return null; });
        Pressing("Move to Trash").RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Check(moved.FirstOrDefault() == other.Path && !engine.Photos.Contains(other.Path) && engine.Photos[engine.Current] == open.Path
              && engine.Get("exposure_ev") == ev + 0.7f, "a confirmed trash moves that photo and keeps the open one with its edits");
        engine.Load(list);
        engine.Open(current);
    }

    /// The real move on Linux, into a scratch XDG_DATA_HOME (the photographer's Trash is never touched):
    /// a photo off the library's list and its siblings land in Trash/files, each with its .trashinfo.
    static void FreedesktopTrashCheck() {
        if (!OperatingSystem.IsLinux()) return;
        string folder = Directory.CreateTempSubdirectory("orion-trash-").FullName, data = Path.Combine(folder, "data");
        string? was = Environment.GetEnvironmentVariable("XDG_DATA_HOME");
        Environment.SetEnvironmentVariable("XDG_DATA_HOME", data);
        try {
            string photo = Path.Combine(folder, "caf\u00e9 1.ARW"), trash = Path.Combine(data, "Trash");
            var names = new[] { "caf\u00e9 1.ARW", "caf\u00e9 1.xmp", "caf\u00e9 1.orion-snapshots.json", "caf\u00e9 1.orion-matte-a.png" };
            foreach (var n in names) File.WriteAllText(Path.Combine(folder, n), "x");
            string? why = LibraryFiles.Trash([photo], Trash.Move);   // what "Move to Trash" calls; no Trash folder exists yet
            string info = File.Exists(Path.Combine(trash, "info", names[0] + ".trashinfo")) ? File.ReadAllText(Path.Combine(trash, "info", names[0] + ".trashinfo")) : "";
            Check(why == null && !File.Exists(photo) && names.All(n => File.Exists(Path.Combine(trash, "files", n)) && File.Exists(Path.Combine(trash, "info", n + ".trashinfo")))
                  && info.StartsWith($"[Trash Info]\nPath={Uri.EscapeDataString(photo).Replace("%2F", "/")}\nDeletionDate=") && info.Contains("caf%C3%A9%201.ARW"),
                  $"Linux trash: the photo, its sidecar and versions go to the freedesktop.org Trash, each with its .trashinfo ({why ?? info.Replace('\n', ' ')})");
            File.WriteAllText(photo, "y");
            Check(Trash.Move(photo) == null && File.ReadAllText(Path.Combine(trash, "files", "caf\u00e9 1.2.ARW")) == "y"
                  && File.ReadAllText(Path.Combine(trash, "files", names[0])) == "x", "Linux trash: a second photo of the same name never replaces the first");
        } finally {
            Environment.SetEnvironmentVariable("XDG_DATA_HOME", was);
            Directory.Delete(folder, recursive: true);
        }
    }

    static void ExportChecks(EngineModel engine) {
        var settings = ExportSettings.Shared;
        int size = settings.Size, format = settings.Format, space = settings.Space;
        settings.Size = Array.FindIndex(ExportSettings.Sizes, s => s.Code == 1024);
        settings.Space = Array.FindIndex(ExportSettings.Spaces, s => s.Code == 1);
        string folder = Directory.CreateTempSubdirectory("orion-selftest-").FullName;
        try {
            var run = ExportRun.Run(ExportRun.Plan([engine.Photos[engine.Current]], folder, "jpg"));
            while (!run.IsCompleted) Dispatcher.UIThread.RunJobs();
            var written = Directory.GetFiles(folder);
            Check(run.Result == "Exported 1 photo." && written.Length == 1 && new FileInfo(written[0]).Length > 10_000 && ExportRun.Progress == null,
                  $"a batch writes through the engine and says so ('{run.Result}')");
            // Off macOS the writer is ImageWriterPortable.cpp: the camera's EXIF and a
            // Display P3 profile, as ImageIO writes them on macOS.
            if (!OperatingSystem.IsMacOS() && written.Length == 1) {
                var segments = JpegSegments(File.ReadAllBytes(written[0]));
                string model = CaptureInfo.ReadFile(engine.Photos[engine.Current])?.Camera.Split(' ', 2).Last() ?? "?";
                Check(segments.Any(s => s.Marker == 0xE1 && Ascii(s.Body).StartsWith("Exif\0\0", StringComparison.Ordinal) && Ascii(s.Body).Contains(model)),
                      $"an export carries the camera's EXIF ('{model}')");
                Check(segments.Any(s => s.Marker == 0xE2 && Ascii(s.Body).StartsWith("ICC_PROFILE", StringComparison.Ordinal) && Ascii(s.Body).Contains("Display P3")),
                      "choosing Display P3 embeds a Display P3 profile");
            }

            // JPEG XL (issue 6): the format choice reaches the engine. With metadata the
            // file is the ISO BMFF container, which opens with a 12-byte "JXL " box.
            settings.Format = Array.FindIndex(ExportSettings.Formats, f => f.Code == 3);
            var jxl = ExportRun.Run(ExportRun.Plan([engine.Photos[engine.Current]], folder, settings.Extension));
            while (!jxl.IsCompleted) Dispatcher.UIThread.RunJobs();
            var file = Directory.GetFiles(folder, "*.jxl");
            byte[] head = file.Length == 1 ? File.ReadAllBytes(file[0])[..12] : [];
            bool signed = head.AsSpan().SequenceEqual((byte[])[0, 0, 0, 12, (byte)'J', (byte)'X', (byte)'L', (byte)' ', 13, 10, 0x87, 10]);
            Check(jxl.Result == "Exported 1 photo." && signed,
                  $"choosing JPEG XL writes a .jxl through the engine ('{jxl.Result}')");
        } finally {
            settings.Size = size;
            settings.Format = format;
            settings.Space = space;
            Directory.Delete(folder, true);
        }
    }

    /// A JPEG's marker segments before the scan (ITU-T T.81 B.1.1).
    static List<(byte Marker, byte[] Body)> JpegSegments(byte[] b) {
        var segments = new List<(byte, byte[])>();
        for (int i = 2; i + 4 <= b.Length && b[i] == 0xFF && b[i + 1] != 0xDA;) {
            int length = b[i + 2] << 8 | b[i + 3];
            if (length < 2 || i + 2 + length > b.Length) break;
            segments.Add((b[i + 1], b[(i + 4)..(i + 2 + length)]));
            i += 2 + length;
        }
        return segments;
    }

    static string Ascii(byte[] b) => System.Text.Encoding.Latin1.GetString(b);

    /// Every built command runs headless without throwing. The ones that need a
    /// window or a person (a file dialog, a confirmation) do nothing here.
    static void CommandSweep() {
        var failed = new List<string>();
        foreach (var command in Commands.All.Where(c => c.Built && c.CanRun())) {
            try {
                if (!Commands.Run(command.Name).StartsWith("ran ")) failed.Add(command.Name);
            } catch (Exception e) {
                failed.Add($"{command.Name} ({e.GetType().Name}: {e.Message})");
            }
            Dispatcher.UIThread.RunJobs();
        }
        if (GalleryMode.On) GalleryMode.Leave();
        CompareState.Clear();
        Commands.Run("reset-adjustments");
        Check(failed.Count == 0, "every built command that can run, runs" + (failed.Count > 0 ? ": " + string.Join(", ", failed) : ""));
        int stubs = Commands.All.Count(c => !c.Built);
        Check(stubs <= 3, $"{stubs} commands left as stubs: {string.Join(", ", Commands.All.Where(c => !c.Built).Select(c => c.Name))}");
    }

    static Window Show(Control content) {
        var window = new Window { Width = 1140, Height = 720, Content = content };
        window.Show();
        window.UpdateLayout();
        Dispatcher.UIThread.RunJobs();
        return window;
    }

    static bool Press(Window window, Key key) {
        var e = new KeyEventArgs { RoutedEvent = InputElement.KeyDownEvent, Key = key, Source = window };
        window.RaiseEvent(e);
        Dispatcher.UIThread.RunJobs();
        return e.Handled;
    }

    /// The window at 2× (Retina) as rows of four bytes, and the canvas's rectangle in it.
    static (byte[] Pixels, int Stride, Rect Canvas) Pixels(Window window, Control canvas) {
        window.UpdateLayout();
        Dispatcher.UIThread.RunJobs();
        var size = new PixelSize((int)(window.Bounds.Width * 2), (int)(window.Bounds.Height * 2));
        using var rtb = new RenderTargetBitmap(size, new Vector(192, 192));
        rtb.Render(window);
        var pixels = new byte[size.Width * size.Height * 4];
        unsafe { fixed (byte* p = pixels) rtb.CopyPixels(new PixelRect(size), (nint)p, pixels.Length, size.Width * 4); }
        var at = canvas.TranslatePoint(default, window) ?? default;
        return (pixels, size.Width * 4, new Rect(at.X * 2, at.Y * 2, canvas.Bounds.Width * 2, canvas.Bounds.Height * 2));
    }

    /// Mean of R, G and B over a rectangle, every other pixel: blind to channel order.
    static double Mean(byte[] px, int stride, Rect r) {
        double sum = 0;
        long n = 0;
        for (int y = (int)r.Y; y < (int)r.Bottom; y += 2)
            for (int x = (int)r.X; x < (int)r.Right; x += 2, n++) {
                int i = y * stride + x * 4;
                sum += (px[i] + px[i + 1] + px[i + 2]) / 3.0;
            }
        return n == 0 ? 0 : sum / n;
    }

    /// The picture's left and right halves (the compare split sits at half).
    static (double Left, double Right) Halves(Window window, Control canvas) {
        var (px, stride, c) = Pixels(window, canvas);
        var frame = CanvasState.DrawnFrame(canvas.Bounds.Size);
        var r = new Rect(c.X + frame.X * 2 + 4, c.Y + frame.Y * 2 + 4, frame.Width * 2 - 8, frame.Height * 2 - 8);
        return (Mean(px, stride, r.WithWidth(r.Width / 2 - 8)), Mean(px, stride, new Rect(r.Center.X + 8, r.Y, r.Width / 2 - 8, r.Height)));
    }

    /// Where the canvas drew the picture (anything off the black behind it), and the
    /// mean difference between an 8 × 12 grid of its blocks and the same blocks of `bitmap`.
    static unsafe (Rect Drawn, double Error) Drawn(Window window, Control canvas, Bitmap bitmap) {
        var (px, stride, c) = Pixels(window, canvas);
        int x0 = int.MaxValue, y0 = int.MaxValue, x1 = -1, y1 = -1;
        for (int y = (int)c.Y; y < (int)c.Bottom; y++)
            for (int x = (int)c.X; x < (int)c.Right; x++) {
                int i = y * stride + x * 4;
                if (px[i] + px[i + 1] + px[i + 2] <= 6) continue;
                (x0, y0, x1, y1) = (Math.Min(x0, x), Math.Min(y0, y), Math.Max(x1, x), Math.Max(y1, y));
            }
        if (x1 < 0 || bitmap is not WriteableBitmap wb) return (default, double.MaxValue);
        var drawn = new Rect(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
        using var fb = wb.Lock();
        int bw = fb.Size.Width, bh = fb.Size.Height;
        const int gx = 8, gy = 12;
        double error = 0;
        for (int j = 0; j < gy; j++)
            for (int i = 0; i < gx; i++) {
                double onCanvas = Mean(px, stride, new Rect(drawn.X + drawn.Width * i / gx, drawn.Y + drawn.Height * j / gy, drawn.Width / gx, drawn.Height / gy));
                double sum = 0;
                long n = 0;
                for (int y = bh * j / gy; y < bh * (j + 1) / gy; y += 2) {
                    byte* row = (byte*)fb.Address + (long)y * fb.RowBytes;
                    for (int x = bw * i / gx; x < bw * (i + 1) / gx; x += 2, n++) sum += (row[x * 4] + row[x * 4 + 1] + row[x * 4 + 2]) / 3.0;
                }
                error += Math.Abs(onCanvas - sum / Math.Max(n, 1));
            }
        return (drawn, error / (gx * gy));
    }
}
