using System.Diagnostics;
using System.Runtime.InteropServices;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Media.Imaging;
using Avalonia.Threading;
using Avalonia.VisualTree;

namespace OrionShell;

/// The headless harness: --selftest, --bench, --command, --screenshot and the
/// --panel posing window. Its own file so tools/check-wiring.py can count it as
/// harness: a mechanism only these call is #181's shape (decision #380).
sealed partial class App {
    /// Headless: --selftest, --bench, --command, --screenshot. Returns the exit code.
    public static int RunUnattended() {
        if (Run.Bench && BenchScenario is { } scenario) return RunScenario(scenario);   // tools/bench.py (Unattended.Bench.cs)
        OpenPhotos();
        Pump(() => !Opening);
        try {
            if (Run.SelfTest) return SelfTest.Run() == 0 ? 0 : 1;
            var window = MakeWindow();
            if (window == null) return 2;
            window.Show();
            window.UpdateLayout();
            Dispatcher.UIThread.RunJobs();
            if (Run.Bench) Bench(window);
            int exit = 0;
            if (Run.Command is { } command) {
                // Inside the laid-out window, so a command that needs it (a tab, a sheet) has one.
                string said = Commands.Run(command);
                Dispatcher.UIThread.RunJobs();
                Console.WriteLine(said + (said.StartsWith("ran ") ? $" · photo {EngineModel.Shared.CurrentName}" : ""));
                exit = said.StartsWith("ran ") ? 0 : 1;
            }
            if (Run.Screenshot != null) {
                Pump(() => Library.StackSuggestion.Scanned.IsCompleted, 10);   // the folder's stack line, posted when its scan lands
                Dispatcher.UIThread.RunJobs();                                 // and shown
                // ORION_FEEDBACK_TOAST=1 poses the window with the feedback toast up, whatever the reminder's rule says:
                // arrived, since a still catches its fade-in where the headless clock left it.
                if (Environment.GetEnvironmentVariable("ORION_FEEDBACK_TOAST") == "1" && window is MainWindow main) {
                    var motion = Motion.Forced;
                    Motion.Forced = true;
                    main.FeedbackToast.Show();
                    Motion.Forced = motion;
                }
                if (Target is Border { Child: Sheets.StackSheet stack }) {
                    // ORION_STACK_MODE (noise, stars, landscape) poses the Stack sheet in that mode; then every frame's
                    // preview is read, so the still shows the strip filled.
                    if (Enum.TryParse(Environment.GetEnvironmentVariable("ORION_STACK_MODE"), ignoreCase: true, out Sheets.Stack.Mode mode))
                        stack.Mode = mode;
                    Pump(() => stack.PreviewsRead && (stack.Mode != Sheets.Stack.Mode.Landscape || stack.PreviewShown is Sheets.StackSplit), 30);
                    window.UpdateLayout();
                    Dispatcher.UIThread.RunJobs();
                    // With ORION_STACK_AVAILABLE (bytes free): press Stack, so the still is its memory warning.
                    if (ulong.TryParse(Environment.GetEnvironmentVariable("ORION_STACK_AVAILABLE"), out ulong free)) {
                        Sheets.Stack.AvailableOverride = free;
                        var press = stack.Press();
                        Pump(() => press.IsCompleted, 30);
                    }
                    // The headless clock runs only when ticked: tick it past the alert's arrival, so the still shows it arrived.
                    for (int i = 0; i < 30; i++) {
                        Avalonia.Headless.AvaloniaHeadlessPlatform.ForceRenderTimerTick();
                        Dispatcher.UIThread.RunJobs();
                        Thread.Sleep(16);
                    }
                    window.UpdateLayout();
                    Dispatcher.UIThread.RunJobs();
                }
                EngineModel.Shared.Render(preview: false);   // a still is for looking at, not for speed
                Pump(() => !Settled.Pending, 5);               // and its histogram, measured once the render settles
                window.UpdateLayout();
                Dispatcher.UIThread.RunJobs();
                Pump(() => !Library.Thumbnails.Busy);   // read in the background (#399): a still shows them all
                // A still shows where every motion ends: off the clock, what is running finishes at once.
                // The welcome rose in over half a second, and the still caught its first row half faded and the rest unseen.
                CanvasSlice.Motion.Detach(window);
                window.UpdateLayout();
                Dispatcher.UIThread.RunJobs();
                PoseFilmMenu(window);
                Shoot(window, Run.Screenshot);
            }
            window.Close();
            return exit;
        } finally {
            EngineModel.Shared.Close();
            Drain();
        }
    }

    // The bench's only reach into the cache, so a baseline build swaps four lines.
    static bool Opening => EngineModel.Shared.Opening;
    static bool Busy => EngineModel.Shared.Cache.Busy;
    static string Kept => $"{EngineModel.Shared.Cache.Sessions} sessions + {EngineModel.Shared.Cache.Pictures} pictures kept";

    /// Runs the UI thread's queue until `done`: background decodes post their results there.
    static void Pump(Func<bool> done, double seconds = 60) {
        var sw = Stopwatch.StartNew();
        while (!done() && sw.Elapsed.TotalSeconds < seconds) {
            Dispatcher.UIThread.RunJobs();
            Thread.Sleep(1);
        }
    }

    /// One panel alone, at its region's size, for comparing with a Swift scene.
    /// A canvas overlay is drawn over the canvas so it has a picture under it.
    static Window PanelWindow(Panels.Entry entry) {
        Control body = Panels.Create(entry.Type);
        if (entry.Region == Region.Canvas && entry.Name != "canvas" && Panels.Find("canvas") is { } canvas)
            body = new Grid { Children = { Panels.Create(canvas.Type), body } };
        var window = new Window {
            Title = entry.Name,
            Background = entry.Region switch {
                Region.Tools or Region.Status or Region.Toolbar or Region.Sheet => Palette.Panel,
                Region.Filmstrip => Palette.Panel,
                _ => Palette.Surround,
            },
        };
        // The frame, not the window, is the screenshot: macOS sizes windows
        // as it likes, and Width is ignored once SizeToContent is set.
        var frame = new Border {
            Background = window.Background,
            Child = body,
            VerticalAlignment = Avalonia.Layout.VerticalAlignment.Top,
            HorizontalAlignment = Avalonia.Layout.HorizontalAlignment.Left,
        };
        (frame.Width, frame.Height) = entry.Region switch {
            Region.Tools or Region.Status => (Layout.ToolCol, double.NaN),   // as tall as the panel
            Region.Toolbar => (1440, Layout.Toolbar),
            Region.Filmstrip => (1440, Layout.Filmstrip),
            _ => (1100, 800),
        };
        // A sheet that resizes (the Stack sheet) fills its frame: ORION_SHEET_SIZE=WxH poses it at that size.
        if (entry.Region == Region.Sheet && Environment.GetEnvironmentVariable("ORION_SHEET_SIZE")?.Split('x') is [var w, var h]
            && double.TryParse(w, out double width) && double.TryParse(h, out double height))
            (frame.Width, frame.Height) = (width, height);
        if (entry.Region == Region.Tools) frame.Padding = new Thickness(Space.Pad, 0, Space.Pad, Space.Pad);
        window.Content = new ScrollViewer { Content = frame };
        Target = frame;
        return window;
    }

    /// What --screenshot captures: the panel's frame, or the whole window.
    static Visual? Target;

    /// ORION_FILM_MENU=CATEGORY poses the Film tab's menu open on that category with every thumbnail
    /// landed; ORION_FILM_ROW=STOCK rests on that stock's row, so the canvas shows it tried.
    static void PoseFilmMenu(Window window) {
        if (Environment.GetEnvironmentVariable("ORION_FILM_MENU") is not { } category
            || window.GetVisualDescendants().OfType<Develop.FilmPicker>().FirstOrDefault() is not { } picker) return;
        double before = Footprint().Footprint;
        picker.Menu.ShowAt(picker.Button);
        Dispatcher.UIThread.RunJobs();
        if (picker.Menu.Items.OfType<MenuItem>().FirstOrDefault(m => m.Tag as string == category) is { } group) {
            group.IsSelected = true;
            group.Open();
        }
        Pump(() => Develop.FilmPicker.Order.All(i => Develop.FilmPreviews.Kept(i) != null), 120);
        Console.WriteLine($"film menu: footprint {before:0} MB before, {Footprint().Footprint:0} MB with the thumbnails' engine open; " +
                          $"{Develop.FilmPreviews.Bytes / 1024} KB of thumbnails, the last {Develop.FilmPreviews.LastMs:0.0} ms");
        if (picker.Rows.Values.FirstOrDefault(r => Avalonia.Automation.AutomationProperties.GetName(r.Item)
                                                   == Environment.GetEnvironmentVariable("ORION_FILM_ROW")) is { Item: { } row }) {
            row.IsSelected = true;
            Pump(() => false, 0.3);
        }
        window.UpdateLayout();
        Dispatcher.UIThread.RunJobs();
    }

    static void Shoot(Window window, string path) {
        var target = Target ?? window;
        double scale = 2;   // Retina, like the Swift references; headless reports 1
        var size = new PixelSize((int)(target.Bounds.Width * scale), (int)(target.Bounds.Height * scale));
        using var rtb = new RenderTargetBitmap(size, new Vector(96 * scale, 96 * scale));
        rtb.Render(target);
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        rtb.Save(path, new PngBitmapEncoderOptions());
        Console.WriteLine($"screenshot {path}");
    }

    /// Photo swaps, a held-arrow burst and memory over the photos given (pass
    /// the same RAWs several times for a list long enough to cache), then a
    /// 60-tick exposure drag through the same path a hand takes.
    static void Bench(Window window) {
        CacheReplay.Print();
        var engine = EngineModel.Shared;
        if (engine.Handle == 0) return;
        if (PanOnly) { Pan(window); return; }
        int n = engine.Photos.Count;
        void Settle() => Pump(() => !Opening && !Busy);
        // To laid out: the session active, its picture rendered, the window laid out.
        // `returned` collects how long the step itself took: the engine and the panels' Opened, no layout.
        var returned = new List<double>();
        double Swap(Func<bool> step) {
            var sw = Stopwatch.StartNew();
            step();
            returned.Add(sw.Elapsed.TotalMilliseconds);
            Pump(() => !Opening);
            window.UpdateLayout();
            Dispatcher.UIThread.RunJobs();
            return sw.Elapsed.TotalMilliseconds;
        }
        // One photo has no neighbour to swap to: say so rather than take the median of nothing.
        static string Ms(List<double> t) => t.Count == 0 ? "none (one photo)"
            : $"{string.Join(", ", t.Select(x => $"{x:0}"))} ms (median {t.Order().ElementAt(t.Count / 2):0})";

        Settle();
        Console.WriteLine($"bench list: {n} photos · settled at photo {engine.Current} · {Kept} · {Memory()}");
        // A neighbour after a pause long enough for the cache to fill: the arrow key at reading speed.
        var neighbour = new List<double>();
        for (int i = 0; i < Math.Min(5, n - 1); i++) { neighbour.Add(Swap(() => engine.Step(engine.Current + 1))); Settle(); }
        Console.WriteLine($"bench neighbour swap (cached): {Ms(neighbour)} to laid out; Step returned in {Ms(returned)}; " +
                          $"last engine {engine.Last.Render:0.0} ms + copy {engine.Last.Copy:0.0} ms");

        // A jump past both tiers: nothing kept there.
        var cold = new List<double>();
        foreach (int target in new[] { engine.Current + n / 2, engine.Current }) {
            if (target >= n) continue;
            cold.Add(Swap(() => engine.Open(target)));
            Settle();
        }
        Console.WriteLine($"bench cold swap: {Ms(cold)} to laid out");

        // Held arrow: ten presses 30 ms apart, each on time or as soon as the last one returns.
        int pictured = 0;
        var clock = Stopwatch.StartNew();
        for (int press = 0; press < 10; press++) {
            while (clock.Elapsed.TotalMilliseconds < press * 30) { Dispatcher.UIThread.RunJobs(); Thread.Sleep(1); }
            engine.Step(engine.Current + 1);
            if (engine.Shown.Bitmap != null) pictured++;
        }
        double pressed = clock.Elapsed.TotalMilliseconds;
        Pump(() => !Opening);
        window.UpdateLayout();
        Dispatcher.UIThread.RunJobs();
        Console.WriteLine($"bench burst 10 × 30 ms to photo {engine.Current}: shown {clock.Elapsed.TotalMilliseconds - 270:0} ms after the last press was due " +
                          $"(the presses took {pressed:0} ms; {pictured}/10 put a picture up at once)");

        // Back and forth across the list at 60 ms a press, watching memory.
        Settle();
        double peak = Footprint().Footprint;   // one photo browses nowhere: still a number
        foreach (int dir in new[] { 1, -1, 1, -1 })
            for (int i = 0; i < Math.Min(15, n - 1); i++) {
                engine.Step(engine.Current + dir);
                var until = Stopwatch.StartNew();
                while (until.ElapsedMilliseconds < 60) { Dispatcher.UIThread.RunJobs(); Thread.Sleep(1); }
                peak = Math.Max(peak, Footprint().Footprint);
            }
        Settle();
        Console.WriteLine($"bench memory after browsing back and forth: {Memory()}, peak footprint {peak:0} MB · {Kept}");

        float start = engine.Get("exposure_ev");
        foreach (bool preview in new[] { true, false }) Drag(engine, preview);
        engine.Set("exposure_ev", start);
    }

    /// 60 ticks of an exposure drag, each followed by the frame the canvas draws
    /// (a forced headless render tick): the engine's time, this thread's time
    /// copying the picture, process CPU (all threads) and how many renders the
    /// drawn picture trails the engine (#386).
    static void Drag(EngineModel engine, bool preview) {
        var renders = new List<double>();
        var copies = new List<double>();
        int behind = 0, behindMax = 0;
        TimeSpan cpu0 = default;
        if (preview) engine.BeginInteraction();
        for (int i = 0; i < 60; i++) {
            if (i == 5) cpu0 = Process.GetCurrentProcess().TotalProcessorTime;
            double copied = CanvasSlice.CopiedPicture.Milliseconds;
            engine.Set("exposure_ev", -1 + 2 * i / 59f);
            Dispatcher.UIThread.RunJobs();
            Avalonia.Headless.AvaloniaHeadlessPlatform.ForceRenderTimerTick();
            Dispatcher.UIThread.RunJobs();
            if (i < 5) continue;
            renders.Add(engine.Last.Render);
            copies.Add(engine.Last.Copy + CanvasSlice.CopiedPicture.Milliseconds - copied);
            behind += CanvasSlice.CopiedPicture.Behind;
            behindMax = Math.Max(behindMax, CanvasSlice.CopiedPicture.Behind);
        }
        double cpu = (Process.GetCurrentProcess().TotalProcessorTime - cpu0).TotalMilliseconds;
        var shown = engine.Session?.Size(engine.Shown.Graph);
        string Shown = $"{engine.Shown.Graph} {shown?.Width}×{shown?.Height}";
        engine.EndInteraction();
        renders.Sort(); copies.Sort();
        int n = renders.Count;
        Console.WriteLine($"bench {(preview ? "preview" : "full   ")}: {Shown} drawn at {CanvasSlice.CopiedPicture.Size} · engine median {renders[n / 2]:0.0} ms " +
                          $"(p90 {renders[n * 9 / 10]:0.0}), copy median {copies[n / 2]:0.00} ms (p90 {copies[n * 9 / 10]:0.00}) · " +
                          $"process CPU {cpu / n:0.0} ms a frame · canvas behind the engine: mean {(double)behind / n:0.0}, " +
                          $"max {behindMax} renders · copies begun {CanvasSlice.CopiedPicture.Begun}, taken {CanvasSlice.CopiedPicture.Taken}");
    }

    [DllImport("libc")]
    static extern int proc_pid_rusage(int pid, int flavor, byte[] buffer);

    /// rusage_info_v0: resident_size at byte 64, phys_footprint (what Activity Monitor calls memory, GPU buffers included) at 72.
    /// Elsewhere there is no proc_pid_rusage: the working set, and it plus the GPU memory Dawn holds (#392).
    static (double Rss, double Footprint) Footprint() {
        if (!OperatingSystem.IsMacOS()) {
            Native.orion_engine_gpu_memory(EngineModel.Shared.Handle, out ulong gpu);
            return (Environment.WorkingSet / 1048576.0, (Environment.WorkingSet + (long)gpu) / 1048576.0);
        }
        var info = new byte[256];
        proc_pid_rusage(Environment.ProcessId, 0, info);
        return (BitConverter.ToUInt64(info, 64) / 1048576.0, BitConverter.ToUInt64(info, 72) / 1048576.0);
    }

    static string Memory() => Footprint() is var (rss, footprint) ? $"RSS {rss:0} MB, footprint {footprint:0} MB" : "";
}
