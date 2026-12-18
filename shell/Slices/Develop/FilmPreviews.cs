using System.Diagnostics;
using System.Text.Json.Nodes;
using Avalonia;
using Avalonia.Media.Imaging;
using Avalonia.Platform;
using Avalonia.Threading;

namespace OrionShell.Develop;

/// The open photo through each film stock, small, for the Film menu: a second
/// engine on one worker thread, as compare's original is (CompareOverlay.Sharpen),
/// rendering its preview graph at the photo's edit with only what picking a
/// stock writes changed (FilmPanel.Stamp). Kept for one photo and edit; the
/// stamped fields are left out of that key, so picking a stock keeps them all.
/// One engine, closed a few seconds after its last thumbnail.
static class FilmPreviews {
    /// The widest thumbnail: a 64-point menu row at 2×.
    public const int Width = 128;
    static readonly TimeSpan Linger = TimeSpan.FromSeconds(5);

    // UI thread.
    static readonly Dictionary<int, WriteableBitmap> _kept = new();
    static string? _key;

    // Under Gate: the edit to render and the stocks still owed, first first.
    static readonly object Gate = new();
    static (string Path, string Key, JsonObject State)? _job;
    static readonly List<int> _owed = new();
    static bool _working;

    /// A stock's thumbnail arrived. UI thread.
    public static event Action<int>? Landed;
    /// The photo or its edit changed: every thumbnail kept is gone. UI thread.
    public static event Action? Cleared;
    /// The last thumbnail's milliseconds on the worker: stamp, render, read and shrink.
    public static double LastMs { get; private set; }

    public static WriteableBitmap? Kept(int stock) => _kept.GetValueOrDefault(stock);
    /// Bytes of pixels kept.
    public static long Bytes => _kept.Values.Sum(b => (long)b.PixelSize.Width * b.PixelSize.Height * 4);

    /// These stocks' thumbnails, ahead of any owed, at the edit on screen now; a
    /// stock already kept for it is not rendered again.
    public static void Want(IEnumerable<int> stocks) {
        if (EngineModel.Shared.Session is not { } s) return;
        var state = s.Capture();
        var unstamped = (JsonObject)state.DeepClone();
        foreach (var k in FilmPanel.Stamped) unstamped.Remove(k);
        string key = s.Path + "\n" + unstamped.ToJsonString();
        if (key != _key) {
            _key = key;
            _kept.Clear();   // not disposed: a menu row may still be drawing one
            Cleared?.Invoke();
        }
        var missing = stocks.Where(i => !_kept.ContainsKey(i)).Distinct().ToList();
        lock (Gate) {
            if (_job?.Key != key) _owed.Clear();
            _job = (s.Path, key, state);
            _owed.RemoveAll(missing.Contains);
            _owed.InsertRange(0, missing);
            if (_owed.Count == 0) return;
            if (_working) { Monitor.Pulse(Gate); return; }
            _working = true;
        }
        // Foreground, so a process quitting mid-render waits for it to close its engine.
        new Thread(Work) { IsBackground = false, Name = "film previews" }.Start();
    }

    static void Work() {
        try {
            while (Run(out bool more) && more) { }
        } catch (Exception e) {
            Console.Error.WriteLine($"film previews: {e.Message}");
            lock (Gate) { _owed.Clear(); _working = false; }
        }
    }

    /// One engine's life: opened for the job's photo, rendering until nothing has
    /// been owed for Linger. False when it would not open; `more` when a stock
    /// came owed as it closed, or for another photo.
    static bool Run(out bool more) {
        more = false;
        string? path;
        lock (Gate) path = _job?.Path;
        if (path == null) { lock (Gate) _working = false; return false; }
        using (var s = Session.Open(path)) {
            if (s == null) { lock (Gate) { _owed.Clear(); _working = false; } return false; }
            s.ApplyLensProfile();
            string? applied = null;
            while (true) {
                int stock;
                (string Path, string Key, JsonObject State) job;
                lock (Gate) {
                    if (_owed.Count == 0) Monitor.Wait(Gate, Linger);
                    if (_owed.Count == 0 || _job!.Value.Path != path) break;
                    stock = _owed[0];
                    _owed.RemoveAt(0);
                    job = _job.Value;
                }
                var sw = Stopwatch.StartNew();
                if (applied != job.Key) {
                    var state = (JsonObject)job.State.DeepClone();
                    s.ToFrameSpace(state);
                    s.Apply(state);
                    MatteStore.Upload(s, Session.Rows(state));
                    applied = job.Key;
                }
                foreach (var k in FilmPanel.Stamped) s.Set(Session.Snake(k), DevelopJson.Float(job.State[k])!.Value);
                FilmPanel.Stamp(s, stock, (int)s.Get("film_stock"));
                var picture = Shrink(s.Rgba(s.Render(preview: true), out int w, out int h), w, h);
                double ms = sw.Elapsed.TotalMilliseconds;
                Dispatcher.UIThread.Post(() => {
                    if (picture == null || job.Key != _key) return;
                    _kept[stock] = picture;
                    LastMs = ms;
                    Landed?.Invoke(stock);
                });
            }
        }
        lock (Gate) {
            more = _owed.Count > 0;
            if (!more) _working = false;
        }
        return true;
    }

    /// An area average down to Width wide: a box over each output pixel.
    static unsafe WriteableBitmap? Shrink(byte[]? rgba, int w, int h) {
        if (rgba == null || w == 0 || h == 0) return null;
        int ow = Math.Min(Width, w), oh = Math.Max(1, (int)Math.Round((double)h * ow / w));
        var bitmap = new WriteableBitmap(new PixelSize(ow, oh), new Vector(96, 96), PixelFormat.Rgba8888, AlphaFormat.Opaque);
        using var fb = bitmap.Lock();
        for (int y = 0; y < oh; y++) {
            int y0 = y * h / oh, y1 = Math.Max(y0 + 1, (y + 1) * h / oh);
            byte* row = (byte*)fb.Address + y * fb.RowBytes;
            for (int x = 0; x < ow; x++) {
                int x0 = x * w / ow, x1 = Math.Max(x0 + 1, (x + 1) * w / ow), r = 0, g = 0, b = 0;
                for (int yy = y0; yy < y1; yy++)
                    for (int i = (yy * w + x0) * 4, end = (yy * w + x1) * 4; i < end; i += 4) { r += rgba[i]; g += rgba[i + 1]; b += rgba[i + 2]; }
                int n = (x1 - x0) * (y1 - y0);
                (row[x * 4], row[x * 4 + 1], row[x * 4 + 2], row[x * 4 + 3]) = ((byte)(r / n), (byte)(g / n), (byte)(b / n), 255);
            }
        }
        return bitmap;
    }
}
