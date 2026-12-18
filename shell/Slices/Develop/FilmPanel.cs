using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.VisualTree;

namespace OrionShell.Develop;

/// The Film tab: a film stock picked from a list, then how much of it and how
/// much glow. The stocks are the engine's (orion_film_stock_name), modelled
/// from their makers' published curves (research/film-emulation.md); picking
/// one also sets the grain it comes with, in one undo step, as a preset would.
[Panel("develop-film", Region.Tools, 10, Tab = "Film")]
public sealed class FilmPanel : StackPanel {
    /// What each stock is, under its name. Keyed by the engine's name, so a
    /// stock the engine adds before this table knows it just shows no line.
    static readonly Dictionary<string, string> About = new() {
        ["Portrait 400"] = "Color negative: soft contrast and warm skin, from Kodak's Portra 400 curves.",
        ["Vivid 100"] = "Color negative: saturated and fine-grained, from Kodak's Ektar 100 curves.",
        ["Cine 500T"] = "Motion-picture negative balanced for tungsten light, from Kodak's Vision3 500T curves.",
        ["Cine 800T Glow"] = "The cine film with its anti-halation backing removed: a red glow round every light.",
        ["Slide 50"] = "Color slide: deep blacks and dense color, from Fujifilm's Velvia 50 curves.",
        ["Tungsten Slide"] = "The tungsten cine film processed as a slide. No such stock was sold, so this one is a guess.",
        ["Mono 400"] = "Black and white, from Kodak's Tri-X 400 curves.",
    };

    readonly StackPanel _stocks = new() { Spacing = Space.Xs };
    readonly TextBlock _about = Develop.Note("");
    readonly StackPanel _look;

    static EngineModel Engine => EngineModel.Shared;

    /// 1..count, as film_stock takes them; 0 is no film.
    public static string StockName(int stock) => DevelopFacade.Text(DevelopFacade.orion_film_stock_name(stock));

    public FilmPanel() {
        Spacing = SectionPlate.Gap;
        _stocks.Children.Add(Row(0, "None"));
        for (int i = 1; i <= DevelopFacade.orion_film_stock_count(); i++) _stocks.Children.Add(Row(i, StockName(i)));
        Children.Add(new SectionPlate("Film stock",
            "Each stock is built from its maker's published curves: how each color layer responds to light, how the " +
            "layers bleed into one another, and how the negative is printed or the slide projected. Picking one also sets " +
            "the grain it comes with, which you can change on the Detail tab.",
            _stocks, _about));

        _look = new SectionPlate("Look",
            "Strength blends the film's rendering with the photograph's own. Halation is the glow light makes when it " +
            "goes through the film and bounces back off the base: 1 is the stock as made, 0 none.",
            new AdjustmentSlider("Strength", "film_amount", 0, 1),
            new AdjustmentSlider("Halation", "film_halation", 0, 3));
        Children.Add(_look);

        Engine.Opened += Show;
        Engine.ValuesChanged += Show;
        Show();
    }

    protected override void OnAttachedToVisualTree(VisualTreeAttachmentEventArgs e) {
        base.OnAttachedToVisualTree(e);
        Show();
    }

    /// One stock: a button the width of the column that picks it.
    Control Row(int stock, string name) {
        var button = new StateButton {
            Content = new TextBlock { Text = name, FontSize = Faces.Mark, TextTrimming = TextTrimming.CharacterEllipsis },
            Tag = stock, HorizontalAlignment = HorizontalAlignment.Stretch, HorizontalContentAlignment = HorizontalAlignment.Left,
            Padding = new Thickness(Space.Sm, 0), Height = 26,
        };
        button.Help(stock == 0 ? "No film" : $"Film: {name}");
        button.Click += (_, _) => Pick(stock);
        return button;
    }

    /// The stock and its grain in one write, one render and one undo step. Back
    /// to None takes the grain away too, unless it has been changed since.
    public static void Pick(int stock) {
        if (Engine.Handle == 0) return;
        int was = (int)Engine.Get("film_stock");
        if (stock == was) return;
        EditHistory.Label(stock == 0 ? "No film" : StockName(stock));
        Engine.Apply(s => {
            s.Set("film_stock", stock);
            if (stock != 0 && DevelopFacade.orion_film_stock_grain(stock, out float amount, out float size) == 0) {
                s.Set("grain_amount", amount);
                s.Set("grain_size", size);
            } else if (stock == 0 && DevelopFacade.orion_film_stock_grain(was, out float had, out _) == 0
                       && s.Get("grain_amount") == had) {
                s.Set("grain_amount", 0);
            }
        }, reread: true);
    }

    /// The chosen stock drawn on, read from the photo so undo and a reset answer it.
    void Show() {
        int stock = Engine.Handle == 0 ? 0 : (int)Engine.Get("film_stock");
        foreach (var b in _stocks.Children.OfType<StateButton>()) b.On = b.Tag is int i && i == stock;
        string about = stock == 0 ? "" : About.GetValueOrDefault(StockName(stock), "");
        _about.Text = about;
        _about.IsVisible = about.Length > 0;
        _look.IsVisible = stock != 0;
    }
}
