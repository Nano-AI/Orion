using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Media.Imaging;
using Avalonia.VisualTree;
using OrionShell.Develop;

namespace OrionShell;

/// The Film tab, by pointer and key: the stock picker and its menu by look, the
/// thumbnails in it, a stock tried on the canvas, its grain, glow and fog, undo,
/// No film and the sliders.
static partial class SelfTest {
    /// The developer's groups and order (the engine's category names them).
    static readonly (string Name, string[] Stocks)[] FilmGroups = [
        ("Colour negative", ["Portrait 400", "Vivid 100", "Portrait 800", "Golden 200", "Everyday 400", "Street 400", "Night 1600", "Pastel 400"]),
        ("Cinema", ["Cine 500T", "Cine 800T Glow", "Cine 250D", "Vivid Cine 160T", "Cine Slide 100", "Classic Cine 500T"]),
        ("Slide", ["Slide 50", "Tungsten Slide", "Heritage 64", "Clean Slide 100", "Pro Slide 100"]),
        ("Black & white", ["Mono 400", "Newsreel 250", "Mono 3200", "Mono Slide 200"]),
        ("Infrared & experimental", ["Infrared (estimated)", "Infrared Mono 400"]),
        ("Aerial & military", ["Aerial Slide", "Aerial Negative", "Aerial Negative IV"]),
        ("Cinema print", ["Cinema Print", "Premier Print", "Two-Strip Colour"]),
        ("Lomography & experimental", ["Wild Colour 200", "Purple Swap", "Turquoise Swap", "Cross-Processed", "Redscale"]),
    ];

    static partial void FilmChecks() {
        var engine = EngineModel.Shared;
        if (engine.Handle == 0) return;
        engine.Open(engine.Current);   // a clean history
        Arrived(engine);
        var window = Shell();
        Click(window, TabButton(window, "Film"));
        var host = window.FindControl<StackPanel>("ToolsHost")!;
        var picker = host.GetVisualDescendants().OfType<FilmPicker>().First();
        var menu = picker.Menu;
        bool LookShown() => host.GetVisualDescendants().OfType<AdjustmentSlider>().Any(s => s.IsEffectivelyVisible && Named(s, "Halation"));
        int Stock() => (int)engine.Get("film_stock");
        int Index(string name) => Enumerable.Range(1, DevelopFacade.orion_film_stock_count()).First(i => FilmPanel.StockName(i) == name);

        // The menu: No film, a separator, then each category with its stocks, in the developer's order.
        var groups = menu.Items.OfType<MenuItem>().Where(m => m.Tag is string).ToList();
        var listed = groups.Select(g => ((string)g.Tag!, g.Items.OfType<MenuItem>().Select(i => FilmPanel.StockName((int)i.Tag!)).ToArray())).ToList();
        bool same = listed.Count == FilmGroups.Length && listed.Zip(FilmGroups).All(p => p.First.Item1 == p.Second.Name && p.First.Item2.SequenceEqual(p.Second.Stocks));
        bool counted = groups.All(g => g.Header is DockPanel d && d.Children.OfType<TextBlock>().Any(t => t.Text == g.Items.Count.ToString()));
        Check(menu.Items[0] is MenuItem { Tag: 0 } && menu.Items[1] is Separator && same && counted
              && FilmPicker.Order.Length == 1 + DevelopFacade.orion_film_stock_count(),
              $"the Film menu lists No film, then every category with its count and its stocks: {string.Join("; ", listed.Select(l => $"{l.Item1}: {string.Join(", ", l.Item2)}"))}");
        Check(Stock() == 0 && !LookShown() && picker.Button.Label == "No film", "the picker opens on No film, with no Look sliders");

        // At the window's size the sliders sit under the picker, none past the bottom of the column.
        var scroller = host.FindAncestorOfType<ScrollViewer>()!;
        var fog = host.GetVisualDescendants().OfType<AdjustmentSlider>().First(s => Named(s, "Fog"));
        double bottom = fog.TranslatePoint(new Point(0, fog.Bounds.Height), scroller)?.Y ?? double.MaxValue;
        Check(scroller.Offset.Y == 0 && bottom <= scroller.Bounds.Height,
              $"the Glow and Fog sliders show under the picker without scrolling (Fog's bottom {bottom:0} of {scroller.Bounds.Height:0} px)");

        // Opening the menu renders a thumbnail for every row on a second engine, off this thread.
        engine.Render(preview: false);
        long plain = Fingerprint(engine.Picture);
        var sw = System.Diagnostics.Stopwatch.StartNew();
        Click(window, picker.Button);
        bool opened = menu.IsOpen;
        bool placeholders = picker.Rows.Values.Count(r => r.Thumb.Source == null) > 0;
        Pump(() => FilmPicker.Order.All(i => FilmPreviews.Kept(i) != null), seconds: 120);
        double all = sw.Elapsed.TotalMilliseconds;
        var thumbs = FilmPicker.Order.Select(FilmPreviews.Kept).ToList();
        var (mean, spread) = Spread(thumbs[1]);
        int portrait = Index("Portrait 400"), mono = Index("Mono 400"), glow = Index("Cine 800T Glow");
        long difference = Difference(FilmPreviews.Kept(portrait), FilmPreviews.Kept(mono));
        Console.WriteLine($"note: film previews: {thumbs.Count} thumbnails in {all:0} ms with the decode, the last {FilmPreviews.LastMs:0.0} ms; " +
                          $"{FilmPreviews.Bytes / 1024} KB kept ({thumbs[0]?.PixelSize.Width}×{thumbs[0]?.PixelSize.Height})");
        Check(opened && placeholders && thumbs.All(t => t != null) && picker.Rows.All(r => r.Value.Thumb.Source == FilmPreviews.Kept(r.Key)),
              $"opening the menu shows placeholders, then a thumbnail of the photo on every row ({thumbs.Count(t => t != null)} of {thumbs.Count} in {all:0} ms)");
        Check(mean is > 8 and < 247 && spread > 4 && difference > 0 && Chroma(FilmPreviews.Kept(mono)) < 2 && Chroma(FilmPreviews.Kept(portrait)) > 2,
              $"a thumbnail is a picture, not a blank (mean {mean:0}, spread {spread:0.0}), and Portrait 400's differs from Mono 400's, which is gray ({difference})");

        // Resting on a stock tries it on the canvas: no undo step, and leaving puts the photo back.
        string? label = EditHistory.UndoLabel;
        var cinema = groups.First(g => (string)g.Tag! == "Cinema");
        cinema.Open();
        Settle(window);
        picker.Rows[glow].Item.IsSelected = true;
        Settle(window);
        bool tried = Stock() == glow && engine.Interacting && Fingerprint(engine.Picture) != plain;
        menu.Hide();
        Settle(window);
        engine.Render(preview: false);
        Check(tried && Stock() == 0 && !engine.Interacting && EditHistory.UndoLabel == label && engine.Get("film_glow") == 0
              && Fingerprint(engine.Picture) == plain,
              "resting on Cine 800T Glow shows it on the canvas, and closing the menu puts the photo back with no undo step");

        // A click in a category's submenu picks the stock, its grain, glow and fog, in one undo step named for it.
        Develop.DevelopFacade.orion_film_stock_glow_fog(glow, out float glowAmount, out float fogAmount);
        Develop.DevelopFacade.orion_film_stock_grain(glow, out float grain, out float size);
        Click(window, picker.Button);
        cinema.Open();
        Settle(window);
        picker.Rows[glow].Item.IsSelected = true;   // the pointer passes over it on the way to the click
        Settle(window);
        picker.Rows[glow].Item.RaiseEvent(new Avalonia.Interactivity.RoutedEventArgs(MenuItem.ClickEvent));
        menu.Hide();
        Settle(window);
        engine.Render(preview: false);
        long glowing = Fingerprint(engine.Picture);
        bool picked = Stock() == glow && engine.Get("grain_amount") == grain && engine.Get("grain_size") == size
                      && engine.Get("film_glow") == glowAmount && engine.Get("film_fog") == fogAmount && LookShown()
                      && engine.Get("film_balance") == 1
                      && EditHistory.UndoLabel == "Cine 800T Glow" && picker.Button.Label == "Cine 800T Glow" && glowing != plain;
        Commands.Run("undo");
        engine.Render(preview: false);
        bool undone = Stock() == 0 && engine.Get("grain_amount") == 0 && engine.Get("film_glow") == 0 && engine.Get("film_fog") == 0
                      && engine.Get("film_balance") == 0
                      && Fingerprint(engine.Picture) == plain && EditHistory.UndoLabel == label;
        Commands.Run("redo");
        Check(picked && undone && Stock() == glow,
              "picking Cine 800T Glow from the Cinema submenu sets it, its grain, glow, fog and own color balance, as one undo step named for it");
        // The own-color-balance switch shows the stamp, and turning it off is one edit that renders the neutral stock.
        Settle(window);
        var balance = host.GetVisualDescendants().OfType<ToggleSwitch>().First(t => t.Content as string == "Film's own color balance");
        bool shownOn = balance.IsChecked == true && balance.IsEffectivelyVisible;
        balance.IsChecked = false;
        Settle(window);
        engine.Render(preview: false);
        bool off = engine.Get("film_balance") == 0 && Fingerprint(engine.Picture) != glowing && EditHistory.UndoLabel == "Film's own color balance";
        Commands.Run("undo");
        Settle(window);
        engine.Render(preview: false);
        Check(shownOn && off && engine.Get("film_balance") == 1 && balance.IsChecked == true && Fingerprint(engine.Picture) == glowing,
              "the own color balance switch shows the stock's, turns it off in one undo step, and undo turns it back on");
        Pump(() => picker.Thumb.Source != null && picker.Thumb.Source == FilmPreviews.Kept(glow), seconds: 30);
        Check(picker.Thumb.Source == FilmPreviews.Kept(glow) && picker.Thumb.Source != null, "the picker's own thumbnail follows the stock");

        // ↓ and ↑ on the picker, and its arrows, step through the menu's order.
        int at = Array.IndexOf(FilmPicker.Order, glow);
        picker.Button.Focus(NavigationMethod.Tab);
        Type(window, Key.Down, PhysicalKey.ArrowDown);
        int down = Stock();
        Type(window, Key.Up, PhysicalKey.ArrowUp);
        int up = Stock();
        var arrows = picker.GetVisualDescendants().OfType<StateButton>().Where(b => b != picker.Button).ToList();
        Click(window, arrows[0]);
        int previous = Stock();
        Check(down == FilmPicker.Order[at + 1] && up == glow && previous == FilmPicker.Order[at - 1] && arrows.Count == 2,
              $"↓, ↑ and the previous arrow step from {FilmPanel.StockName(glow)} to {FilmPanel.StockName(down)}, back, and to {FilmPanel.StockName(previous)}");

        double colour = Chroma(engine.Picture);
        FilmPanel.Pick(mono);
        double grey = Chroma(engine.Picture);
        Check(Stock() == mono && grey < 2 && colour > grey + 5, $"Mono 400 renders the photograph gray (chroma {colour:0.0} → {grey:0.0})");

        // Grain on Crystal: one undo step; the full picture keeps Standard's grain until the tiles, posted behind
        // everything else, are done, then shows Crystal's without a render asked for; undo puts Standard back.
        var grainMode = host.GetVisualDescendants().OfType<Segmented>().First(g => g.IsEffectivelyVisible
            && g.GetVisualDescendants().OfType<TextBlock>().Any(t => t.Text == "Crystal"));
        var crystalCell = grainMode.GetVisualDescendants().OfType<StateButton>().First(b => b.GetVisualDescendants().OfType<TextBlock>().Any(t => t.Text == "Crystal"));
        grainMode.BringIntoView();
        Settle(window);
        engine.Render(preview: false);
        long standardGrain = Fingerprint(engine.Picture);
        engine.Apply(s => s.Set("film_grain_mode", 1));   // the render the button makes, with nothing pumped after it
        bool standardFirst = Fingerprint(engine.Picture) == standardGrain && CrystalGrain.Progress < 1;
        engine.Apply(s => s.Set("film_grain_mode", 0));
        var crystalClock = System.Diagnostics.Stopwatch.StartNew();
        Click(window, crystalCell);
        Pump(() => CrystalGrain.Progress >= 1, seconds: 300);
        long crystalGrain = Fingerprint(engine.Picture);
        Console.WriteLine($"note: crystal grain, Mono 400: {crystalClock.Elapsed.TotalSeconds:0.0} s from the click to the picture");
        Check(engine.Get("film_grain_mode") == 1 && grainMode.Selected == 1 && EditHistory.UndoLabel == "Crystal grain" && standardFirst
              && CrystalGrain.Progress >= 1 && crystalGrain != standardGrain,
              $"Grain on Crystal is one undo step, shows Standard's grain, then Crystal's when its tiles are done ({crystalClock.Elapsed.TotalSeconds:0.0} s)");
        Commands.Run("undo");
        engine.Render(preview: false);
        long reverted = Fingerprint(engine.Picture);
        Check(engine.Get("film_grain_mode") == 0 && grainMode.Selected == 0 && reverted == standardGrain,
              "undo puts Standard grain back, to the byte");

        // Strength at 0 is the photograph without the stock's rendering: only the grain is left of it.
        var strength = host.GetVisualDescendants().OfType<AdjustmentSlider>().First(s => Named(s, "Strength"));
        var track = strength.GetVisualDescendants().OfType<AnalogTrack>().First();
        track.BringIntoView();
        Settle(window);
        var from = new Point(track.Bounds.Width * 0.9, 9.5);
        Drag(window, track, from, from - new Vector(track.Bounds.Width, 0));
        double faded = Chroma(engine.Picture);
        Check(engine.Get("film_amount") == 0 && strength.Value == 0 && faded > grey + 5,
              $"Strength dragged to 0 brings the color back (chroma {grey:0.0} → {faded:0.0})");
        Commands.Run("undo");

        FilmPanel.Pick(0);
        Check(Stock() == 0 && engine.Get("grain_amount") == 0 && !LookShown() && picker.Button.Label == "No film",
              "No film takes the film off, and the grain it came with");
        Commands.Run("undo");
        engine.Set("grain_amount", 0.04f);
        FilmPanel.Pick(0);
        Check(Stock() == 0 && engine.Get("grain_amount") == 0.04f, "No film leaves grain that was changed after the stock was picked");

        // Glow and Fog work with no stock: each slider, dragged up, changes the picture.
        foreach (var (name, field) in new[] { ("Glow", "film_glow"), ("Fog", "film_fog") }) {
            engine.Render(preview: false);
            long before = Fingerprint(engine.Picture);
            var slider = host.GetVisualDescendants().OfType<AdjustmentSlider>().First(s => Named(s, name));
            var bar = slider.GetVisualDescendants().OfType<AnalogTrack>().First();
            bar.BringIntoView();
            Settle(window);
            var start = new Point(bar.Bounds.Width * 0.05, 9.5);
            Drag(window, bar, start, start + new Vector(bar.Bounds.Width * 0.9, 0));
            engine.Render(preview: false);
            Check(slider.IsEffectivelyVisible && Stock() == 0 && engine.Get(field) > 0.5f && Fingerprint(engine.Picture) != before,
                  $"{name} dragged up with no stock ({engine.Get(field):0.00}) changes the picture");
            Commands.Run("undo");
        }

        // An edit outside the film fields makes every thumbnail stale.
        engine.Set("exposure_ev", engine.Get("exposure_ev") + 1);
        Pump(() => FilmPreviews.Kept(1) == null, seconds: 2);
        Check(FilmPreviews.Kept(1) == null, "an exposure change drops the thumbnails rendered for the edit before it");
        Commands.Run("undo");

        Commands.Run("reset-adjustments");
        Check(Stock() == 0 && engine.Get("film_amount") == 1 && engine.Get("film_halation") == 1
              && engine.Get("film_glow") == 0 && engine.Get("film_fog") == 0 && picker.Button.Label == "No film",
              "Reset takes the film off, puts Strength and Halation back to 1 and Glow and Fog to 0");
        window.Close();
    }

    /// Mean and standard deviation of a thumbnail's green channel.
    static unsafe (double Mean, double Spread) Spread(WriteableBitmap? b) {
        if (b == null) return (0, 0);
        using var fb = b.Lock();
        double sum = 0, squares = 0;
        int n = fb.Size.Width * fb.Size.Height;
        for (int y = 0; y < fb.Size.Height; y++)
            for (int x = 0; x < fb.Size.Width; x++) {
                double v = ((byte*)fb.Address)[y * fb.RowBytes + x * 4 + 1];
                (sum, squares) = (sum + v, squares + v * v);
            }
        double mean = sum / n;
        return (mean, Math.Sqrt(Math.Max(0, squares / n - mean * mean)));
    }

    /// Summed absolute byte difference of two same-sized thumbnails; -1 when either is missing or they differ in size.
    static unsafe long Difference(WriteableBitmap? a, WriteableBitmap? b) {
        if (a == null || b == null || a.PixelSize != b.PixelSize) return -1;
        using var fa = a.Lock();
        using var fbb = b.Lock();
        long d = 0;
        for (int y = 0; y < fa.Size.Height; y++)
            for (int x = 0; x < fa.Size.Width * 4; x++)
                d += Math.Abs(((byte*)fa.Address)[y * fa.RowBytes + x] - ((byte*)fbb.Address)[y * fbb.RowBytes + x]);
        return d;
    }
}
