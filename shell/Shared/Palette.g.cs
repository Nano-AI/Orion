// GENERATED from design/tokens.json by design/build-tokens.py.
// Do not edit by hand — your changes will be overwritten.
// Palette: dusk.

using Avalonia.Media;
using Avalonia.Media.Immutable;

namespace OrionShell;

public static class Palette {
    /// App background, outermost shell
    public static readonly IBrush Ground = new ImmutableSolidColorBrush(Color.FromRgb(20, 20, 22));
    /// Tool panels, toolbar, filmstrip
    public static readonly IBrush Panel = new ImmutableSolidColorBrush(Color.FromRgb(27, 27, 29));
    /// A slider's engraved channel. Darker than ground so a horizontal track stands off the panel it lies on; ground alone was seven levels from the panel and the track vanished (2026-10-28)
    public static readonly IBrush Groove = new ImmutableSolidColorBrush(Color.FromRgb(12, 12, 14));
    /// Controls, cells, inset wells
    public static readonly IBrush Raised = new ImmutableSolidColorBrush(Color.FromRgb(35, 35, 38));
    /// A hovered or pressed control's fill
    public static readonly IBrush Hover = new ImmutableSolidColorBrush(Color.FromRgb(46, 46, 50));
    /// Canvas surround — what the photo is judged against
    public static readonly IBrush Surround = new ImmutableSolidColorBrush(Color.FromRgb(42, 42, 44));
    /// Hairlines, borders, dividers
    public static readonly IBrush Line = new ImmutableSolidColorBrush(Color.FromRgb(49, 49, 53));
    /// Scrollbar thumbs, and the lit lower lip of a slider's groove (AnalogTrack); tinted tracks draw their own label gradient (TrackTint)
    public static readonly IBrush Rail = new ImmutableSolidColorBrush(Color.FromRgb(58, 58, 62));
    /// Primary text, slider thumbs
    public static readonly IBrush Text = new ImmutableSolidColorBrush(Color.FromRgb(232, 232, 234));
    /// Labels, secondary text: at least 7:1 on panel and 4.5:1 on every surface words sit on (build-tokens.py holds both)
    public static readonly IBrush Dim = new ImmutableSolidColorBrush(Color.FromRgb(166, 166, 172));
    /// A control's name (slider and field labels): a step above dim notes and below text, 1.3:1 or more from each
    public static readonly IBrush Label = new ImmutableSolidColorBrush(Color.FromRgb(192, 192, 198));
    /// Inactive icons, detents, separators. Not for words a person must read: 2.5:1 on panel, under AA (dim is at least 7:1)
    public static readonly IBrush Faint = new ImmutableSolidColorBrush(Color.FromRgb(90, 90, 96));
    /// The Orion mark in the toolbar (brand/app/toolbar-mark.svg draws in currentColor), the brand's ink for it on the near-black toolbar (#407). The mark only: never words, never the accent
    public static readonly IBrush MarkInk = new ImmutableSolidColorBrush(Color.FromRgb(201, 202, 204));
    /// Interaction ONLY: an edited value, a slider's fill, the focus ring, the primary button, and the current selection (you are here). Never decorative, never status.
    public static readonly IBrush Accent = new ImmutableSolidColorBrush(Color.FromRgb(143, 155, 196));
    /// Reject flag
    public static readonly IBrush Reject = new ImmutableSolidColorBrush(Color.FromRgb(196, 87, 77));
    /// Star rating marks
    public static readonly IBrush Star = new ImmutableSolidColorBrush(Color.FromRgb(238, 187, 88));
    /// What a person must see: a failed render or write, clipped highlights, an unreadable file. Star's role today, its own name so either can move
    public static readonly IBrush Warn = new ImmutableSolidColorBrush(Color.FromRgb(238, 187, 88));
    /// A section's edited dot: a state, not an action
    public static readonly IBrush Status = new ImmutableSolidColorBrush(Color.FromRgb(238, 187, 88));
    /// Words and glyphs on an accent fill (the primary button)
    public static readonly IBrush OnAccent = new ImmutableSolidColorBrush(Color.FromRgb(17, 27, 38));
    /// Histogram red channel
    public static readonly IBrush ChanR = new ImmutableSolidColorBrush(Color.FromRgb(196, 67, 58));
    /// Histogram green channel
    public static readonly IBrush ChanG = new ImmutableSolidColorBrush(Color.FromRgb(58, 168, 79));
    /// Histogram blue channel
    public static readonly IBrush ChanB = new ImmutableSolidColorBrush(Color.FromRgb(58, 111, 196));
    /// The clipping overlay's blown highlights on the photo: saturated, so it reads as a mark, never as the picture
    public static readonly IBrush ClipHigh = new ImmutableSolidColorBrush(Color.FromRgb(255, 42, 31));
    /// The clipping overlay's crushed shadows on the photo
    public static readonly IBrush ClipLow = new ImmutableSolidColorBrush(Color.FromRgb(31, 91, 255));
    /// Film base — the darkest value in the interface, under the strip
    public static readonly IBrush FilmBase = new ImmutableSolidColorBrush(Color.FromRgb(9, 8, 7));
    /// Sprocket perforations and the rebate edge — a hole shows the light through
    public static readonly IBrush FilmHole = new ImmutableSolidColorBrush(Color.FromRgb(76, 74, 71));
    /// The close button the window draws off macOS (WindowButtons): macOS's red, so the toolbar reads as it does on a Mac. Never anywhere else
    public static readonly IBrush TrafficClose = new ImmutableSolidColorBrush(Color.FromRgb(255, 95, 87));
    /// The minimise button the window draws off macOS (WindowButtons): macOS's amber
    public static readonly IBrush TrafficMinimise = new ImmutableSolidColorBrush(Color.FromRgb(254, 188, 46));
    /// The full-screen button the window draws off macOS (WindowButtons): macOS's green
    public static readonly IBrush TrafficFullScreen = new ImmutableSolidColorBrush(Color.FromRgb(40, 200, 64));
}

public static class Space {
    public const double Xs = 2;
    public const double Gap = 4;
    public const double Sm = 6;
    public const double Md = 10;
    public const double Pad = 14;
    public const double Lg = 18;
    public const double Xl = 26;
}

public static class Radius {
    public const double Sm = 3;
    public const double Md = 5;
    public const double Lg = 7;
}

public static class TypeSize {
    public const double Xs = 10;
    public const double Sm = 11;
    public const double Base = 12;
    public const double Md = 13;
    public const double Title = 17;
    public const double Display = 28;
    public const string Numeral = "Barlow Semi Condensed";
}

public static class Layout {
    public const double Toolbar = 44;
    public const double Filmstrip = 98;
    public const double ToolCol = 322;
    public const double ThumbW = 96;
    public const double ThumbH = 66;
}

public static class Shadow {
    public const double Alpha = 0.7;
    public const double Y = 1;
    public const double Blur = 3;
}

public static class IconSize {
    public const double Stroke = 1.6;
    public const double Sm = 12;
    public const double Md = 16;
}
