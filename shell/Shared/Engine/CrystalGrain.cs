using Avalonia.Threading;

namespace OrionShell;

/// Crystal grain (research/film-grain-crystal.md): with the Film tab's Grain on
/// Crystal, a rest render of the full picture starts the engine rendering the
/// emulsion's grains, a step at a time (orion_engine_film_crystal_step), each
/// step posted at Background priority so input and drawing go first and the
/// UI thread never holds more than one step. Until the last tile the picture
/// keeps the stock's Standard grain and the status line counts up; then the
/// full picture is shown again, with Crystal's. A render starting (a drag, an
/// edit) or another photo stops it; the next rest render starts it again.
static class CrystalGrain {
    /// One step's GPU time, about a frame; a step runs one tile at least.
    const float BudgetMs = 16;
    static int _generation;
    static bool _showing;

    /// The last step's share done: -1 when there was nothing to render, 1 once it is in the picture.
    public static float Progress { get; private set; } = -1;

    public static void Watch(EngineModel engine) {
        engine.Rendered += () => { if (!_showing) Start(engine); };
        engine.Rendering += () => _generation++;
        engine.Leaving += () => _generation++;
    }

    static void Start(EngineModel engine) {
        if (engine.Interacting || engine.Shown.Graph != Graph.Full || engine.Get("film_grain_mode") != 1) return;
        int generation = ++_generation;
        Dispatcher.UIThread.Post(() => Step(engine, generation), DispatcherPriority.Background);
    }

    static void Step(EngineModel engine, int generation) {
        if (generation != _generation || engine.Handle == 0 || engine.Interacting) return;
        if (Native.orion_engine_film_crystal_step(engine.Handle, BudgetMs, out float done) != 0 || done < 0) {
            Progress = -1;
            return;
        }
        Progress = Math.Min(done, 1);
        if (done < 1) {
            engine.SetTiming($"crystal grain {done:P0}");
            Dispatcher.UIThread.Post(() => Step(engine, generation), DispatcherPriority.Background);
        } else if (done == 1) {
            // This step finished it and the engine rendered the full graph with it (2: it already had).
            _showing = true;
            try { engine.ShowFull(); } finally { _showing = false; }
        }
    }
}
