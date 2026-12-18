using Avalonia;
using Avalonia.Automation;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.Threading;
using OrionShell.Chrome;
using OrionShell.Masks;

namespace OrionShell.Develop;

/// The Film tab's stock in one row: the photo through it, its name and its
/// category. A click opens every stock grouped by look, each row the photo
/// through that stock (FilmPreviews); ↑ and ↓ on the row, or the arrows beside
/// it, step through them in the menu's order. Resting on a stock in the menu
/// shows it on the canvas, with no undo step and no sidecar write, until the
/// menu closes or the pointer leaves the row (Try).
public sealed class FilmPicker : DockPanel {
    /// The engine's categories in their first stock's order, each with its stocks in the engine's.
    public static readonly IReadOnlyList<(string Name, int[] Stocks)> Groups =
        Enumerable.Range(1, DevelopFacade.orion_film_stock_count()).GroupBy(FilmPanel.Category)
            .Select(g => (g.Key, g.ToArray())).ToList();
    /// No film, then every stock as the menu lists them.
    public static readonly int[] Order = [0, .. Groups.SelectMany(g => g.Stocks)];

    public StateButton Button { get; }
    public MenuFlyout Menu { get; } = new() { Placement = PlacementMode.BottomEdgeAlignedLeft };
    /// The menu's stock rows by stock, and the thumbnail each shows.
    public IReadOnlyDictionary<int, (MenuItem Item, Image Thumb)> Rows => _rows;
    public Image Thumb { get; }

    readonly Dictionary<int, (MenuItem Item, Image Thumb)> _rows = new();
    readonly TextBlock _name = new() { FontSize = Faces.Body, TextTrimming = TextTrimming.CharacterEllipsis };
    readonly TextBlock _category = new() { FontSize = Faces.Mark, Foreground = Palette.Dim, TextTrimming = TextTrimming.CharacterEllipsis };
    readonly DispatcherTimer _edited = new(DispatcherPriority.Background) { Interval = TimeSpan.FromMilliseconds(250) };
    readonly DispatcherTimer _left = new(DispatcherPriority.Background) { Interval = TimeSpan.FromMilliseconds(150) };
    int _stock;
    /// What the stamped fields held before a stock was tried on the canvas; null when none is.
    float[]? _held;
    bool _saving;

    static EngineModel Engine => EngineModel.Shared;

    public FilmPicker() {
        (var frame, Thumb) = Frame(54, 36);
        frame.Margin = new Thickness(0, 0, Space.Md, 0);
        var chevron = Icons.Create("chevron.up.chevron.down", IconSize.Sm, Palette.Dim);
        chevron.VerticalAlignment = VerticalAlignment.Center;
        chevron.Margin = new Thickness(Space.Sm, 0, 0, 0);
        SetDock(frame, Dock.Left);
        SetDock(chevron, Dock.Right);
        Button = new StateButton {
            Kind = ButtonKind.Standard, Flyout = Menu, Height = 48, Padding = new Thickness(Space.Sm, 0, Space.Md, 0),
            HorizontalAlignment = HorizontalAlignment.Stretch, HorizontalContentAlignment = HorizontalAlignment.Stretch,
            Content = new DockPanel { Children = { frame, chevron, new StackPanel {
                VerticalAlignment = VerticalAlignment.Center, Spacing = 1, Children = { _name, _category } } } },
        };
        ToolTip.SetTip(Button, "Choose a film stock. ↑ and ↓ step through them.");
        Button.AddHandler(KeyDownEvent, (_, e) => {
            if (e.Key is not (Key.Up or Key.Down) || e.KeyModifiers != KeyModifiers.None) return;
            Step(e.Key == Key.Up ? -1 : 1);
            e.Handled = true;
        }, RoutingStrategies.Tunnel);

        var next = Arrow("chevron.down", "Next stock", 1);
        Grid.SetRow(next, 2);
        var stepper = new Grid { RowDefinitions = new("*,1,*"), Children = {
            Arrow("chevron.up", "Previous stock", -1), new Border { Height = 1, Background = Palette.Line, [Grid.RowProperty] = 1 }, next,
        } };
        var well = new Border {
            Width = 28, Height = 48, Margin = new Thickness(Space.Sm, 0, 0, 0), Background = Palette.Raised, BorderBrush = Palette.Line,
            BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(Radius.Md), ClipToBounds = true, Child = stepper,
        };
        SetDock(well, Dock.Right);
        Children.Add(well);
        Children.Add(Button);

        Menu.Items.Add(Row(0));
        Menu.Items.Add(new Separator());
        foreach (var (name, stocks) in Groups) {
            var count = Faces.Figure(stocks.Length.ToString(), Faces.Mark, Palette.Dim);
            count.Margin = new Thickness(Space.Lg, 0, 0, 0);
            SetDock(count, Dock.Right);
            var group = new MenuItem { Header = new DockPanel { Children = { count, new TextBlock { Text = name } } }, Tag = name };
            AutomationProperties.SetName(group, $"{name}, {stocks.Length}");
            foreach (int i in stocks) group.Items.Add(Row(i));
            group.SubmenuOpened += (_, e) => { if (e.Source == group) FilmPreviews.Want(stocks); };
            Menu.Items.Add(group);
        }
        Menu.Opening += (_, _) => {
            FilmPreviews.Want(Order);
            foreach (var (i, row) in _rows) {
                row.Item.IsChecked = i == _stock;
                row.Thumb.Source = FilmPreviews.Kept(i);
            }
        };
        Menu.Closed += (_, _) => Untry();
        _left.Tick += (_, _) => Untry();

        FilmPreviews.Landed += stock => {
            if (_rows.TryGetValue(stock, out var row)) row.Thumb.Source = FilmPreviews.Kept(stock);
            if (stock == _stock) Thumb.Source = FilmPreviews.Kept(stock);
        };
        FilmPreviews.Cleared += () => {
            foreach (var row in _rows.Values) row.Thumb.Source = null;
            Thumb.Source = null;
        };
        // An edit elsewhere changes what every stock looks like: the row's own thumbnail follows once it settles.
        _edited.Tick += (_, _) => { _edited.Stop(); Refresh(); };
        Engine.Rendered += () => {
            if (Engine.Interacting || _held != null) return;
            _edited.Stop();
            _edited.Start();
        };
    }

    /// The stock on the photo, from FilmPanel.Show.
    public void Show(int stock) {
        _stock = stock;
        _name.Text = FilmPanel.StockName(stock);
        _category.Text = stock == 0 ? "Choose a stock" : FilmPanel.Category(stock);
        AutomationProperties.SetName(Button, $"Film stock: {_name.Text}");
        Thumb.Source = FilmPreviews.Kept(stock);
        Refresh();
    }

    /// The row's thumbnail for the edit now, while the tab is on screen.
    void Refresh() {
        if (Engine.Session == null || TopLevel.GetTopLevel(this) == null || !IsEffectivelyVisible) return;
        FilmPreviews.Want([_stock]);
        Thumb.Source = FilmPreviews.Kept(_stock);
    }

    /// The previous or next stock in the menu's order, round the ends.
    public void Step(int by) {
        if (Engine.Handle == 0) return;
        int at = Array.IndexOf(Order, _stock);
        FilmPanel.Pick(Order[((at + by) % Order.Length + Order.Length) % Order.Length]);
    }

    StateButton Arrow(string icon, string help, int by) {
        var b = StateButton.Glyph(icon, help, () => Step(by), ButtonKind.Bare, IconSize.Sm);
        b.Width = double.NaN;
        b.MinHeight = 0;
        b.HorizontalAlignment = HorizontalAlignment.Stretch;
        b.VerticalAlignment = VerticalAlignment.Stretch;
        b.CornerRadius = new CornerRadius(0);
        return b;
    }

    /// One stock in the menu: the photo through it, its name, and what it is.
    MenuItem Row(int stock) {
        var (frame, image) = Frame(64, 42);
        frame.Margin = new Thickness(0, 0, Space.Md, 0);
        SetDock(frame, Dock.Left);
        var about = new TextBlock {
            Text = FilmPanel.Describe(stock), FontSize = Faces.Mark, Foreground = Palette.Dim, MaxWidth = 290,
            TextWrapping = TextWrapping.Wrap, MaxLines = 2, TextTrimming = TextTrimming.CharacterEllipsis,
        };
        var item = new MenuItem {
            Tag = stock, ToggleType = MenuItemToggleType.CheckBox,
            Header = new DockPanel { Children = { frame, new StackPanel { VerticalAlignment = VerticalAlignment.Center, Spacing = Space.Xs,
                Children = { new TextBlock { Text = FilmPanel.StockName(stock), FontSize = Faces.Body }, about } } } },
        };
        AutomationProperties.SetName(item, FilmPanel.StockName(stock));
        item.Click += (_, _) => Untry(pick: stock);
        // Selected under the pointer and under the arrow keys alike.
        item.PropertyChanged += (_, e) => {
            if (e.Property.Name != nameof(MenuItem.IsSelected)) return;
            _left.Stop();
            if (item.IsSelected) Try(stock);
            else _left.Start();
        };
        _rows[stock] = (item, image);
        return item;
    }

    /// A thumbnail's place: the groove until its picture lands.
    static (Border Frame, Image Image) Frame(double w, double h) {
        var image = new Image { Stretch = Stretch.UniformToFill, Width = w, Height = h };
        RenderOptions.SetBitmapInterpolationMode(image, BitmapInterpolationMode.HighQuality);
        return (new Border { Width = w, Height = h, CornerRadius = new CornerRadius(Radius.Sm), ClipToBounds = true,
                             Background = Palette.Groove, Child = image }, image);
    }

    /// `stock` on the canvas as a drag shows a value: the preview graph, with
    /// history and autosave both standing aside (EditHistory.Settle skips an
    /// interaction; Autosave is stopped and begun again on the same edit).
    void Try(int stock) {
        if (Engine.Session is not { } s || ChromeStubs.DocumentEditsLocked) return;
        if (_held == null) {
            _held = FilmPanel.Stamped.Select(k => s.Get(Session.Snake(k))).ToArray();
            _saving = Autosave.Shared.Active;
            Autosave.Shared.Stop();
            Engine.BeginInteraction();
        }
        var held = _held;
        Engine.Apply(x => { Put(x, held); FilmPanel.Stamp(x, stock, (int)held[0]); });
    }

    /// The tried stock taken off, then `pick` picked as a click picks it: one
    /// full render, which records the pick and nothing else.
    void Untry(int pick = -1) {
        _left.Stop();
        if (_held is { } held && Engine.Session is { } s) {
            _held = null;
            Put(s, held);
            if (_saving && s.Unreadable == null) Autosave.Shared.Begin(s.Path, s.Capture(MaskGroup.Shared.Shapes));
            if (pick >= 0) FilmPanel.Pick(pick);
            Engine.EndInteraction();
            return;
        }
        _held = null;
        if (pick >= 0) FilmPanel.Pick(pick);
    }

    static void Put(Session s, float[] values) {
        for (int i = 0; i < values.Length; i++) s.Set(Session.Snake(FilmPanel.Stamped[i]), values[i]);
    }
}
