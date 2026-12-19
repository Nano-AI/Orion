using Avalonia;
using Avalonia.Controls;
using Avalonia.VisualTree;

namespace OrionShell.Develop;

/// The Film tab: a film stock picked from a menu of them by look (FilmPicker),
/// then how much of it and how much glow. The stocks are the engine's
/// (orion_film_stock_name), modelled from their makers' published curves
/// (research/film-emulation.md); picking one also sets the grain, glow and fog
/// it comes with, in one undo step, as a preset would.
[Panel("develop-film", Region.Tools, 10, Tab = "Film")]
public sealed class FilmPanel : StackPanel {
    /// What each stock is, under its name. Keyed by the engine's name, so a
    /// stock the engine adds before this table knows it just shows no line.
    static readonly Dictionary<string, string> About = new() {
        ["Portrait 400"] = "Soft contrast and warm skin, from Kodak's Portra 400 curves.",
        ["Vivid 100"] = "Saturated and fine-grained, from Kodak's Ektar 100 curves.",
        ["Portrait 800"] = "The portrait film faster, warmer and grainier, from Kodak's Portra 800 curves.",
        ["Golden 200"] = "Warm, golden everyday color, from Kodak's Gold 200 curves.",
        ["Everyday 400"] = "Punchy all-round color, from Kodak's UltraMax 400 curves.",
        ["Street 400"] = "Cool greens and crisp contrast, from Fujifilm's Superia 400 curves.",
        ["Night 1600"] = "Fast film for low light, grainy and cool, from Fujifilm's Superia 1600 curves.",
        ["Pastel 400"] = "Pale, airy pastels and soft greens, from Fujifilm's Pro 400H curves.",
        ["Cine 500T"] = "Motion-picture negative balanced for tungsten light, from Kodak's Vision3 500T curves.",
        ["Cine 800T Glow"] = "The cine film with its anti-halation backing removed: a red glow round every light.",
        ["Cine 250D"] = "Motion-picture negative for daylight, from Kodak's Vision3 250D curves.",
        ["Slide 50"] = "Deep blacks and dense color, from Fujifilm's Velvia 50 curves.",
        ["Tungsten Slide"] = "The tungsten cine film processed as a slide. No such stock was sold, so this one is a guess.",
        ["Heritage 64"] = "Rich reds and deep shadows, from Kodak's Kodachrome 64 curves.",
        ["Clean Slide 100"] = "Clean, neutral slide color, from Kodak's Ektachrome E100 curves.",
        ["Pro Slide 100"] = "Natural, faithful slide color, from Fujifilm's Provia 100F curves.",
        ["Mono 400"] = "Black and white, from Kodak's Tri-X 400 curves.",
        ["Newsreel 250"] = "Cine black and white on a gray base, from Kodak's Double-X 5222 curves.",
        ["Mono 3200"] = "Very fast black and white with coarse grain, from Kodak's T-Max P3200 curves.",
        ["Infrared (estimated)"] = "False-color infrared: foliage turns red. Estimated, since a RAW holds no infrared.",
        ["Aerial Slide"] = "Punchy slide film made for aerial survey, from Kodak's Aerochrome III MS 2427 curves.",
        ["Aerial Negative"] = "Fine-grained survey negative with no orange mask, from Kodak's Aerocolor III 2444 curves.",
        ["Aerial Negative IV"] = "The later survey negative, cooler and grainier, from Kodak's Aerocolor IV 2460 curves.",
        ["Vivid Cine 160T"] = "Saturated, contrasty motion-picture film for tungsten light, from Fujifilm's Eterna Vivid 160 curves.",
        ["Cine Slide 100"] = "Clean, saturated motion-picture slide film, from Kodak's Ektachrome 100D curves.",
        ["Classic Cine 500T"] = "Early-'90s tungsten cine negative, grainy and soft, from Kodak's EXR 500T 5298 curves.",
        ["Cinema Print"] = "A daylight cine negative printed onto release print film and projected: dense blacks, rolled-off highlights. From Kodak's Vision3 250D and Vision 2383 curves.",
        ["Premier Print"] = "The same negative on the premium print film, with even deeper blacks. From Kodak's Vision3 250D and Vision Premier 2393 curves.",
        ["Wild Colour 200"] = "Experimental color negative with no orange mask, high contrast and halation, from Harman's Phoenix 200 curves.",
        ["Mono Slide 200"] = "Black-and-white slide film with deep blacks, from Agfa's Scala 200x curves.",
        ["Infrared Mono 400"] = "Black-and-white infrared through a deep red filter: leaves glow white, blue skies go dark. From Agfa's Aviphot Pan 400S curves; the infrared is estimated.",
        ["Purple Swap"] = "Greens turn purple and blues turn green, as on LomoChrome Purple: a color negative with two layers' dyes swapped.",
        ["Turquoise Swap"] = "Blue skies turn golden and warm tones turn turquoise, as on LomoChrome Turquoise: red and blue swapped.",
        ["Cross-Processed"] = "Slide film developed as a negative: harsh contrast and bold color, from Kodak's Ektachrome E100 curves.",
        ["Redscale"] = "Film loaded backwards and exposed through its base, so everything goes red and orange. The layers' losses are estimated.",
        ["Two-Strip Colour"] = "Early two-color cinema: a red and a green record, printed in red-orange and blue-green.",
    };

    /// The develop keys Pick writes with a stock; a change to any other is an edit of the photo.
    public static readonly string[] Stamped = ["filmStock", "grainAmount", "grainSize", "filmGlow", "filmFog", "filmBalance"];

    readonly FilmPicker _picker = new();
    readonly TextBlock _about = Develop.Note("");
    readonly StackPanel _look;
    /// Film's own color balance: the stock sees the as-shot light against the
    /// light it was made for. On for a stock picked fresh (Stamp).
    readonly ToggleSwitch _balance = new() {
        Content = "Film's own color balance", OnContent = null, OffContent = null,
    };
    /// Grain: Standard, the grain node the stock sets; Crystal, every grain
    /// rendered (research/film-grain-crystal.md, CrystalGrain).
    readonly Segmented _grain = new(["Standard", "Crystal"], 0);

    static EngineModel Engine => EngineModel.Shared;

    /// 1..count, as film_stock takes them; 0 is no film.
    public static string StockName(int stock) => stock == 0 ? "No film" : DevelopFacade.Text(DevelopFacade.orion_film_stock_name(stock));

    public static string Category(int stock) => DevelopFacade.Text(DevelopFacade.orion_film_stock_category(stock));

    public static string Describe(int stock) =>
        stock == 0 ? "The photograph as developed, without a film stock." : About.GetValueOrDefault(StockName(stock), "");

    public FilmPanel() {
        Spacing = SectionPlate.Gap;
        Children.Add(new SectionPlate("Film stock",
            "Each stock is built from its maker's published curves: how each color layer responds to light, how the " +
            "layers bleed into one another, and how the negative is printed or the slide projected. Picking one also sets " +
            "the grain it comes with, which you can change on the Detail tab, and its glow and fog.",
            _picker, _about));

        _look = new SectionPlate("Look",
            "Strength blends the film's rendering with the photograph's own. Halation is the glow light makes when it " +
            "goes through the film and bounces back off the base: 1 is the stock as made, 0 none. Grain on Crystal " +
            "renders the emulsion grain by grain, sized from the stock's datasheet; it takes seconds to render once " +
            "the photo is still, and shows Standard grain until then.",
            new AdjustmentSlider("Strength", "film_amount", 0, 1),
            new AdjustmentSlider("Halation", "film_halation", 0, 3),
            _balance,
            Develop.Row(8, [Develop.Note("Grain")], _grain));
        _grain.Changed += mode => {
            EditHistory.Label(mode == 1 ? "Crystal grain" : "Standard grain");
            Engine.Apply(s => s.Set("film_grain_mode", mode), reread: true);
        };
        Children.Add(_look);

        // In front of the lens, so they work with or without a stock.
        Children.Add(new SectionPlate("Glow and fog",
            "Glow is a diffusion filter on the lens: a share of all the light is spread wide, so bright areas bloom into " +
            "their surroundings and contrast softens. Fog is haze in the air: the scene's own light, scattered, lifts the " +
            "blacks, warm under lamps and cool under a blue sky. Both work with or without a stock, before the film sees the light.",
            new AdjustmentSlider("Glow", "film_glow", 0, 1),
            new AdjustmentSlider("Fog", "film_fog", 0, 1)));

        ToolTip.SetTip(_balance, "On, the film sees the light the photo was taken in, as film in a camera does: a daylight " +
            "stock goes orange under tungsten, a tungsten stock blue in daylight. Off, every stock sees a neutral white.");
        _balance.IsCheckedChanged += (_, _) => {
            float on = _balance.IsChecked == true ? 1 : 0;
            if (Engine.Handle == 0 || Engine.Get("film_balance") == on) return;
            EditHistory.Label("Film's own color balance");
            Engine.Set("film_balance", on);
        };
        Engine.Opened += Show;
        Engine.ValuesChanged += Show;
        Show();
    }

    protected override void OnAttachedToVisualTree(VisualTreeAttachmentEventArgs e) {
        base.OnAttachedToVisualTree(e);
        Show();
    }

    /// The stock, its grain, glow and fog in one write, one render and one undo
    /// step. Back to None takes each away too, unless it has been changed since.
    public static void Pick(int stock) {
        if (Engine.Handle == 0) return;
        int was = (int)Engine.Get("film_stock");
        if (stock == was) return;
        EditHistory.Label(StockName(stock));
        Engine.Apply(s => Stamp(s, stock, was), reread: true);
    }

    /// Pick's writes onto any session, `was` the stock it had: the Film menu's
    /// thumbnails and its hover preview stamp a stock the same way.
    public static void Stamp(Session s, int stock, int was) {
        s.Set("film_stock", stock);
        // A stock picked onto a photo without one sees the light as film does;
        // switching between stocks keeps whatever was chosen. A sidecar saved
        // before the switch existed reads 0 and renders as it did.
        if (was == 0 && stock != 0) s.Set("film_balance", 1);
        if (stock != 0 && DevelopFacade.orion_film_stock_grain(stock, out float amount, out float size) == 0) {
            s.Set("grain_amount", amount);
            s.Set("grain_size", size);
        } else if (stock == 0 && DevelopFacade.orion_film_stock_grain(was, out float had, out _) == 0
                   && s.Get("grain_amount") == had) {
            s.Set("grain_amount", 0);
        }
        if (stock != 0 && DevelopFacade.orion_film_stock_glow_fog(stock, out float glow, out float fog) == 0) {
            s.Set("film_glow", glow);
            s.Set("film_fog", fog);
        } else if (stock == 0 && DevelopFacade.orion_film_stock_glow_fog(was, out float hadGlow, out float hadFog) == 0) {
            if (s.Get("film_glow") == hadGlow) s.Set("film_glow", 0);
            if (s.Get("film_fog") == hadFog) s.Set("film_fog", 0);
        }
    }

    /// The chosen stock, read from the photo so undo and a reset answer it.
    void Show() {
        int stock = Engine.Handle == 0 ? 0 : (int)Engine.Get("film_stock");
        _picker.Show(stock);
        string about = stock == 0 ? "" : Describe(stock);
        _about.Text = about;
        _about.IsVisible = about.Length > 0;
        _look.IsVisible = stock != 0;
        _balance.IsChecked = Engine.Handle != 0 && Engine.Get("film_balance") != 0;
        _grain.Selected = Engine.Handle == 0 ? 0 : (int)Engine.Get("film_grain_mode");
    }
}
