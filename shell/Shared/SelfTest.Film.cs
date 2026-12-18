using Avalonia;
using Avalonia.Controls;
using Avalonia.VisualTree;

namespace OrionShell;

/// The Film tab, by pointer: a stock picked from the list, its grain with it, undo, None and the sliders.
static partial class SelfTest {
    static partial void FilmChecks() {
        var engine = EngineModel.Shared;
        if (engine.Handle == 0) return;
        engine.Open(engine.Current);   // a clean history
        Arrived(engine);
        var window = Shell();
        Click(window, TabButton(window, "Film"));
        var host = window.FindControl<StackPanel>("ToolsHost")!;
        StateButton Stock(int i) => host.GetVisualDescendants().OfType<StateButton>().First(b => b.Tag is int t && t == i);
        bool LookShown() => host.GetVisualDescendants().OfType<AdjustmentSlider>().Any(s => s.IsEffectivelyVisible && Named(s, "Halation"));

        int count = Develop.DevelopFacade.orion_film_stock_count();
        var names = Enumerable.Range(1, count).Select(i => Stock(i).Label).ToList();
        Check(count == 7 && names.All(n => n is { Length: > 0 }) && Stock(0).On && !LookShown(),
              $"the Film tab lists None and the engine's {count} stocks ({string.Join(", ", names)}), None chosen, no sliders yet");

        // Full renders on both sides of each comparison: the picture the photo
        // opened with can be the quick preview, which never matches a full one.
        engine.Render(preview: false);
        long plain = Fingerprint(engine.Picture);
        Develop.DevelopFacade.orion_film_stock_grain(1, out float grain, out float size);
        Click(window, Stock(1));
        long portrait = Fingerprint(engine.Picture);
        Check(engine.Get("film_stock") == 1 && Stock(1).On && !Stock(0).On && portrait != plain && LookShown()
              && engine.Get("grain_amount") == grain && engine.Get("grain_size") == size,
              $"a click on {names[0]} renders through it, shows it chosen with its sliders, and sets its grain ({grain}, {size} px)");
        Commands.Run("undo");
        engine.Render(preview: false);
        bool undone = engine.Get("film_stock") == 0 && engine.Get("grain_amount") == 0 && Stock(0).On && !LookShown()
                      && Fingerprint(engine.Picture) == plain;
        Commands.Run("redo");
        Check(undone && engine.Get("film_stock") == 1 && Stock(1).On,
              "undo takes the stock and its grain back in one step, to the same picture, and redo brings them back");

        double colour = Chroma(engine.Picture);
        Click(window, Stock(7));
        double grey = Chroma(engine.Picture);
        Check(engine.Get("film_stock") == 7 && grey < 2 && colour > grey + 5,
              $"{names[6]} renders the photograph gray (chroma {colour:0.0} → {grey:0.0})");

        // Strength at 0 is the photograph without the stock's rendering: only the grain is left of it.
        var strength = host.GetVisualDescendants().OfType<AdjustmentSlider>().First(s => Named(s, "Strength"));
        var track = strength.GetVisualDescendants().OfType<AnalogTrack>().First();
        track.BringIntoView();
        Settle(window);
        var at = new Point(track.Bounds.Width * 0.9, 9.5);
        Drag(window, track, at, at - new Vector(track.Bounds.Width, 0));
        double faded = Chroma(engine.Picture);
        Check(engine.Get("film_amount") == 0 && strength.Value == 0 && faded > grey + 5,
              $"Strength dragged to 0 brings the color back (chroma {grey:0.0} → {faded:0.0})");
        Commands.Run("undo");

        Click(window, Stock(0));
        Check(engine.Get("film_stock") == 0 && engine.Get("grain_amount") == 0 && !LookShown(),
              "None takes the film off, and the grain it came with");
        Commands.Run("undo");
        engine.Set("grain_amount", 0.04f);
        Click(window, Stock(0));
        Check(engine.Get("film_stock") == 0 && engine.Get("grain_amount") == 0.04f,
              "None leaves grain that was changed after the stock was picked");

        Commands.Run("reset-adjustments");
        Check(engine.Get("film_stock") == 0 && engine.Get("film_amount") == 1 && engine.Get("film_halation") == 1 && Stock(0).On,
              "Reset takes the film off and puts Strength and Halation back to 1");
        window.Close();
    }
}
