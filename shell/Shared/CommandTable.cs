using Avalonia.Controls;
using OrionShell.CanvasSlice;
using OrionShell.Chrome;
using OrionShell.Develop;
using OrionShell.Library;
using OrionShell.Masks;
using OrionShell.Sheets;

namespace OrionShell;

/// Every toolbar button, menu command and key of the Swift app: PhotoCommands
/// and handleKey (OrionApp+Commands.swift) and the toolbar (OrionApp+Chrome.swift).
/// A built row runs the shell's own port; a stub row names the Swift file that
/// still owns the behaviour. CanRun is Swift's `.disabled(…)`, inverted, read
/// from the same stand-ins the toolbar reads (ChromeStubs).
///
/// Not here: the gallery's own key map (arrows in two dimensions, Return opens,
/// Escape and G leave) is GalleryMode.Handle, which the window asks first while the
/// gallery is up, as handleKey hands the gallery to handleGalleryKey; the
/// assistant terminal's ⌘= ⌘- ⌘0 belong to a terminal that is not ported.
static class CommandTable {
    static EngineModel E => EngineModel.Shared;
    static bool Loaded => E.Handle != 0;
    static bool Develop => !ChromeStubs.Culling;
    static bool Locked => ChromeStubs.DocumentEditsLocked;
    static bool Editable => Loaded && Develop && !Locked;
    static MainWindow? Shell => App.Window as MainWindow;
    static bool Cropping => Develop && Shell?.Tab == "Crop" && !Locked;
    static bool Masking => Develop && CanvasState.Tab == "Mask" && !Locked;
    static MaskGroup Mask => MaskGroup.Shared;
    /// What the culling keys act on: the gallery's focus while it is up, else the
    /// photo on the canvas (cullActions), so the grid and the keys never disagree.
    static LibraryModel.Photo? Focused => GalleryMode.On ? GalleryMode.Focus : SideBySide.On ? SideBySide.ActivePhoto : LibraryModel.Shared.Open;
    /// What a culling key marks: the side-by-side compare's active side alone (#400), else the cull scope.
    static List<LibraryModel.Photo> Scope => SideBySide.On ? [Focused!] : LibraryModel.Shared.CullScope(Focused!);
    static bool Comparing => SideBySide.On;
    /// Where the window draws its own buttons, Escape leaves full screen, after anything else it does.
    static bool FullScreen => WindowButtons.Custom && App.Window?.WindowState == WindowState.FullScreen;

    public static IEnumerable<Command> All => [
        // View
        .. Panels.Tabs.Select((t, i) => Built($"tab-{t.ToLowerInvariant()}", t, $"Cmd+D{i + 1}", "OrionApp+Commands.swift",
                                              () => Editable, () => Shell?.Select(t))),
        Built("gallery", "Gallery", "G", "OrionApp+Commands.swift", () => E.Photos.Count > 0, GalleryMode.Toggle),
        Built("compare", "Compare original", "OemPipe", "Engine+Compare.swift", () => Loaded && Develop, CompareState.Toggle),
        // Lightroom's Compare view (#400): two photos side by side, zoom and pan linked.
        Built("compare-side-by-side", "Compare side by side", "C", "SideBySide.cs", () => Comparing || E.Photos.Count >= 2, SideBySide.Toggle),   // cheap: the toolbar reads every CanRun on each repaint
        Built("compare-link", "Link zoom and pan", "L", "SideBySide.cs", () => Comparing, SideBySide.ToggleLink),
        Built("compare-swap", "Swap compared photos", "Down", "SideBySide.cs", () => Comparing && SideBySide.Right.Index >= 0, SideBySide.Swap),
        Built("compare-make-select", "Make candidate the select", "Up", "SideBySide.cs", () => Comparing && SideBySide.Right.Index >= 0, SideBySide.MakeSelect),
        Built("swap-split", "Swap split", null, "OrionApp+Chrome.swift", () => CompareState.Comparing && Develop,
              () => { CompareState.Vertical = !CompareState.Vertical; CanvasState.Touch(); }),
        Built("fit", "Fit in window", "Cmd+D0, D0", "Viewport.swift", () => Loaded && Develop,
              () => { if (Comparing) SideBySide.Fit(); else CanvasState.Viewport.Reset(); }),
        Built("actual-size", "Actual size", "Cmd+D9, D9", "Viewport.swift", () => Loaded && Develop,
              () => { if (Comparing) SideBySide.ActualSize(); else CanvasState.Viewport.ToggleFitAndActual(); }),
        // Lightroom's clipping warning (ClippingOverlay.cs): J for both ends, the histogram's flags for one each.
        Built("show-clipping", "Show clipping", "J", "ClippingOverlay.cs", () => Loaded && Develop, Clipping.Toggle),
        Built("show-shadow-clipping", "Show shadow clipping", null, "ClippingOverlay.cs", () => Loaded && Develop, () => Clipping.Shadows ^= true),
        Built("show-highlight-clipping", "Show highlight clipping", null, "ClippingOverlay.cs", () => Loaded && Develop, () => Clipping.Highlights ^= true),
        // Lightroom's zoom presets, about the pointer when it is over the canvas, else the centre.
        .. Viewport.Ratios.Select(r => Built($"zoom-{Ratio(r).Replace(':', '-')}", $"Zoom {Ratio(r)}", null, "CanvasState.cs",
                                              () => Loaded && Develop && !Comparing, () => CanvasState.Viewport.ZoomTo(r, ZoomAnchor))),
        Built("zoom-in", "Zoom in", "Cmd+OemPlus", "CanvasState.cs", () => Loaded && Develop && !Comparing, () => CanvasState.Viewport.StepZoom(1, ZoomAnchor)),
        Built("zoom-out", "Zoom out", "Cmd+OemMinus", "CanvasState.cs", () => Loaded && Develop && !Comparing, () => CanvasState.Viewport.StepZoom(-1, ZoomAnchor)),

        // File
        Built("open-photo", "Open photo…", null, "OrionApp+Files.swift", () => true, LibraryFiles.OpenPhoto),
        Built("open-folder", "Open folder…", null, "OrionApp+Files.swift", () => true, LibraryFiles.OpenFolder),
        Built("export", "Export…", "Cmd+E", "OrionApp+Chrome.swift", () => Loaded && !Locked, () => Sheet("sheet-export", "Export")),
        Built("export-all", "Export all…", "Cmd+Shift+E", "OrionApp+Files.swift",
              () => Loaded && !Locked && ChromeStubs.BatchProgress == null && ExportRun.Targets().Count > 0,
              () => { Autosave.Shared.Flush(); ExportRun.ExportAll(); }),   // the batch reads sidecars: what is owed is written first
        // askHdrMerge, from the strip's menu over a group: the sheet reads the selection.
        Built("hdr-merge", "Merge to HDR…", null, "HdrMergePanel.swift", () => Loaded && LibraryModel.Shared.HasExplicitSelection,
              () => Sheet("sheet-hdr-merge", "Merge to HDR")),
        // #391: the selection, or the stack the open photo belongs to (StackGroups).
        Built("stack", "Stack photos…", null, "StackSheet.cs", () => Loaded && StackSheet.HasCandidates, () => Sheet("sheet-stack", "Stack", StackSheet.Opening)),
        Built("stop-batch", "Stop", null, "OrionApp+Files.swift", () => ChromeStubs.BatchProgress != null, ExportRun.Stop),
        // The shell writes no interaction log (InteractionLog.swift), so there is no file to reveal.
        Stub("reveal-session-log", OperatingSystem.IsMacOS() ? "Reveal session log in Finder" : "Show session log in its folder", null, "InteractionLog.swift", () => true),

        // Edit
        Built("undo", "Undo", "Cmd+Z", "EditHistory.swift", () => ChromeStubs.CanUndo && Develop && !Locked, EditHistory.Undo),
        Built("redo", "Redo", "Cmd+Shift+Z", "EditHistory.swift", () => ChromeStubs.CanRedo && Develop && !Locked, EditHistory.Redo),
        Built("reset-adjustments", "Reset adjustments", "Cmd+R", "Engine+Document.swift", () => Editable, EditHistory.ResetEdits),
        // Lightroom's keys. Copy and paste act on the open photo, which in the Library is not the gallery's focus: Develop only.
        Built("copy-settings", "Copy settings", "Cmd+Shift+C", "SyncSettings.cs", () => Develop && CopiedSettings.CanCopy, CopiedSettings.Copy),
        Built("paste-settings", "Paste settings", "Cmd+Shift+V", "SyncSettings.cs", () => Editable && CopiedSettings.CanPaste, CopiedSettings.Paste),
        Built("sync-settings", "Sync settings to every photo in view…", null, "SyncSettings.cs", () => CopiedSettings.CanSync, CopiedSettings.Sync),
        Built("rotate-left", "Rotate left", "OemOpenBrackets", "Engine+Geometry.swift", () => Editable, () => Bracket(-1)),
        Built("rotate-right", "Rotate right", "OemCloseBrackets", "Engine+Geometry.swift", () => Editable, () => Bracket(1)),
        // Lightroom's white balance selector (W) and menu, one command a row but Custom.
        Built("white-balance-selector", "White balance selector", "W", "WhiteBalance.cs", () => Editable, WhiteBalanceSelector),
        .. WhiteBalanceTools.Choices.SkipLast(1).Select((c, i) =>
            Built("white-balance-" + c.ToLowerInvariant().Replace(' ', '-'), $"{c} white balance", null, "WhiteBalance.cs",
                  () => Editable, () => WhiteBalanceTools.Choose(i))),

        // Photo
        // Over the selection when the focus is part of one (cullScope), so the keys and the strip's menu agree.
        Built("reject", "Reject", "R", "Library.swift", () => Focused != null,
              () => LibraryModel.Shared.SetRejected(Scope, !Focused!.Rejected)),
        // Lightroom's flags: P picks, X rejects, U clears either. R stays the reject toggle.
        Built("pick", "Pick", "P", "LibraryModel.cs", () => Focused != null, () => LibraryModel.Shared.SetFlag(Scope, LibraryModel.Flag.Picked)),
        Built("flag-reject", "Flag as rejected", "X", "LibraryModel.cs", () => Focused != null, () => LibraryModel.Shared.SetFlag(Scope, LibraryModel.Flag.Rejected)),
        Built("unflag", "Unflag", "U", "LibraryModel.cs", () => Focused != null, () => LibraryModel.Shared.SetFlag(Scope, LibraryModel.Flag.None)),
        .. Enumerable.Range(0, 6).Select(n => Built($"rate-{n}", n == 0 ? "No rating" : $"{n} star{(n == 1 ? "" : "s")}",
                                                    n == 0 ? "OemTilde" : $"D{n}", "Library.swift",
                                                    () => Focused != null, () => LibraryModel.Shared.SetRating(Scope, n))),
        Built("next-photo", "Next photo", "Cmd+Right, Right", "Library.swift", () => E.Photos.Count > 0, () => Step(1)),
        Built("previous-photo", "Previous photo", "Cmd+Left, Left", "Library.swift", () => E.Photos.Count > 0, () => Step(-1)),
        Built("select-all", "Select all photos", "Cmd+A", "PhotoSelection.swift", () => Focused != null, LibraryModel.Shared.SelectAll),
        Built("deselect", "Deselect", "Cmd+Shift+A", "PhotoSelection.swift", () => LibraryModel.Shared.HasExplicitSelection,
              LibraryModel.Shared.CollapseSelection),   // needs a selection of two
        // Both confirm before touching a file, and the confirmation moves to the Trash, never deletes.
        Built("trash", "Move to Trash…", "Cmd+Back", "OrionApp+Files.swift", () => Focused != null,
              () => Trash.Confirm(Scope)),
        Built("delete-rejected", "Delete rejected photos…", null, "OrionApp+Files.swift", () => LibraryModel.Shared.RejectedCount > 0,
              () => Trash.Confirm(LibraryModel.Shared.Photos.Where(p => p.Rejected).ToList())),
        // Enter also closes the path the pen is drawing (close-path): a key runs one command.
        Built("apply-crop", "Apply crop", "Enter", "OrionApp+Commands.swift", () => Cropping || Masking && Mask.CanClosePath,
              () => { if (Cropping) Shell?.Select("Light"); else Mask.ClosePath(); }),
        Built("cancel-crop", "Cancel crop", "Escape", "OrionApp+Commands.swift", () => E.Tool != CanvasTool.None || Cropping || Comparing || FullScreen, Escape),
        // The Mask tab's keys (u4); `[` `]` fold into the rotate rows, which own those keys, and Escape's armed-tool step disarms a draw.
        Built("mask-overlay", "Show mask overlay", "O", "DevelopPanels+Mask.swift", () => Masking, () => Mask.Overlay ^= true),
        Built("mask-feather-less", "Less mask feather", "Shift+OemOpenBrackets", "DevelopPanels+Mask.swift", () => Masking && Mask.Current != null, () => Feather(-0.1f)),
        Built("mask-feather-more", "More mask feather", "Shift+OemCloseBrackets", "DevelopPanels+Mask.swift", () => Masking && Mask.Current != null, () => Feather(0.1f)),
        Built("close-path", "Close path", null, "MaskGroup.cs", () => Masking && Mask.CanClosePath, () => Mask.ClosePath()),
        Built("remove-path-point", "Remove last path point", "Back", "MaskGroup.cs", () => Masking && Mask.PathDraft.Count > 0, Mask.RemovePathPoint),
        // While the pen is armed, Delete only takes back its last point (remove-path-point), as Backspace does.
        Built("delete-mask-shape", "Delete mask shape", "Delete", "DevelopPanels+Mask.swift",
              () => Masking && (Mask.Drawing == MaskGroup.PathTool ? Mask.PathDraft.Count > 0 : Mask.Current != null),
              () => { if (Mask.Drawing == MaskGroup.PathTool) Mask.RemovePathPoint(); else Mask.Remove(Mask.Selected); }),

        // Assistant (AssistantCommands): ⌘⌥A, since ⌘⇧A is Deselect.
        Built("toggle-assistant", "Show assistant", "Cmd+Alt+A", "AssistantPanel.swift", () => true, AssistantPanel.Toggle),
        Built("copy-mcp-setup", "Copy tools setup command", null, "AssistantPanel.swift", () => AssistantModel.BundledServer != null,
              () => Avalonia.Input.Platform.ClipboardExtensions.SetTextAsync(App.Window!.Clipboard!, AssistantModel.ClaudeAddCommand(AssistantModel.BundledServer!, AppContext.BaseDirectory))),
        // The proposal footer's two buttons (OrionApp+Chrome.swift), live only while one is up.
        Built("approve-proposal", "Approve the proposed edit", "Cmd+Enter", "ProposalWatcher.swift", () => ProposalWatcher.Shared.IsLive, ProposalWatcher.Shared.Approve),
        Built("reject-proposal", "Reject the proposed edit", "Cmd+Escape", "ProposalWatcher.swift", () => ProposalWatcher.Shared.IsLive, ProposalWatcher.Shared.Reject),

        // Updates (#389): no Swift owner, the Swift app never updated itself.
        Built("check-for-updates", "Check for updates", null, "Updates.cs", () => !Updates.Packaged, Updates.CheckNow),
        Built("restart-to-update", "Restart to update", null, "Updates.cs", () => Updates.Ready != null, Updates.Restart),
        Built("feedback", "Give feedback", null, "Feedback.cs", () => true, Feedback.Give),

        // Window: the buttons WindowButtons draws, and the keys Windows and Linux give a window (macOS's are its own).
        // Alt+F4 is the system's, but an extended Win32 window greys its menu's Close, which Alt+F4 goes through.
        Built("close-window", "Close window", WindowButtons.Custom ? "Alt+F4" : null, "WindowButtons.cs", () => App.Window != null, () => App.Window!.Close()),
        Built("minimise-window", "Minimise", null, "WindowButtons.cs", () => App.Window != null, () => App.Window!.WindowState = WindowState.Minimized),
        Built("maximise-window", "Maximise", null, "WindowButtons.cs", () => App.Window != null, () => WindowButtons.Toggle(App.Window!, WindowState.Maximized)),
        Built("full-screen", "Full screen", WindowButtons.Custom ? "F11" : null, "WindowButtons.cs", () => App.Window != null,
              () => WindowButtons.Toggle(App.Window!, WindowState.FullScreen)),
    ];

    static Command Built(string name, string title, string? keys, string owner, Func<bool> canRun, Action run) =>
        new(name, title, keys, owner, canRun, run);

    // stub(#315): <the row's Owner> owns this until the logic moves below the facade
    static Command Stub(string name, string title, string? keys, string owner, Func<bool> canRun) =>
        new(name, title, keys, owner, canRun, null);

    static Avalonia.Point ZoomAnchor => CanvasState.Pointer ?? new Avalonia.Point(0.5, 0.5);

    /// A preset as Lightroom names it: 1:4 under 1, 2:1 over.
    static string Ratio(double r) => r < 1 ? $"1:{Math.Round(1 / r)}" : $"{Math.Round(r)}:1";

    /// In the gallery a step moves the focus ring, never the canvas: two hundred
    /// frames must not be two hundred decodes (cullActions.step).
    static void Step(int direction) {
        if (GalleryMode.On) GalleryMode.Move(direction > 0 ? GalleryMode.Direction.Right : GalleryMode.Direction.Left);
        else if (Comparing) SideBySide.Step(direction);
        else if (LibraryModel.Shared.Neighbour(E.Current, direction) is { } to) E.Step(to.Index);
    }

    /// handleKey's Escape: an armed tool first, from any tab; then, off the Crop
    /// tab, full screen; then the crop, reset to the whole frame, and back to Light.
    static void Escape() {
        if (Comparing) { SideBySide.Exit(); return; }
        if (E.Tool != CanvasTool.None) { E.Tool = CanvasTool.None; return; }
        if (!Cropping && FullScreen) { WindowButtons.Toggle(App.Window!, WindowState.FullScreen); return; }
        CropEdit.Reset();
        Shell?.Select("Light");
    }

    /// Lightroom's W: on the Light tab, where the white balance is, armed or disarmed.
    static void WhiteBalanceSelector() {
        bool armed = E.Tool == CanvasTool.WhiteBalance;
        Shell?.Select("Light");
        E.Tool = armed ? CanvasTool.None : CanvasTool.WhiteBalance;
    }

    /// `[` and `]` size the brush being painted on the Mask tab, as Lightroom's do; elsewhere they turn the photo.
    static void Bracket(int step) {
        if (Masking && Mask.Current is { Kind: 3 } brush) {
            brush.BrushRadius = Math.Clamp(brush.BrushRadius * (step > 0 ? 1.2f : 1 / 1.2f), 0.01f, 0.4f);
            Mask.BrushPreview = true;
            Mask.Push("Mask size");
        } else CropEdit.Rotate(step);
    }

    /// A brush softens by losing hardness; every other shape by its feather.
    static void Feather(float step) {
        if (Mask.Current is not { } m) return;
        if (m.Kind == 3) m.BrushHardness = Math.Clamp(m.BrushHardness - step, 0, 1);
        else m.Feather = Math.Clamp(m.Feather + step, 0, 1);
        Mask.Push("Mask feather");
    }

    /// `showingExport = true`: a registered sheet panel as a dialog over the window.
    /// `opening`: a sheet that resizes (the Stack sheet, #411) opens at that size, no larger than most of
    /// the owner's screen, and the person can resize it down to the content's MinWidth × MinHeight. Without
    /// it a sheet sizes to its content, as every sheet did before.
    internal static void Sheet(string panel, string title, Avalonia.Size? opening = null) {
        if (Panels.Find(panel) is not { } sheet || App.Window is not { } owner) return;
        var content = Panels.Create(sheet.Type);
        var window = SheetWindow(content, title, opening);
        if (opening != null && owner.Screens.ScreenFromWindow(owner) is { } screen) {
            var room = screen.WorkingArea.Size.ToSize(screen.Scaling) * 0.9;
            (window.Width, window.Height) = (Math.Max(window.MinWidth, Math.Min(window.Width, room.Width)),
                                             Math.Max(window.MinHeight, Math.Min(window.Height, room.Height)));
        }
        // A sheet's Cancel and Done call its Dismiss, which only the opener can fill.
        content.GetType().GetProperty("Dismiss")?.SetValue(content, (Action)window.Close);
        window.ShowDialog(owner);
    }

    internal static Window SheetWindow(Control content, string title, Avalonia.Size? opening) {
        var window = new Window { Content = content, Background = Palette.Panel, SizeToContent = SizeToContent.WidthAndHeight, Title = title };
        if (opening is { } size)
            (window.SizeToContent, window.Width, window.Height, window.MinWidth, window.MinHeight, window.WindowStartupLocation) =
                (SizeToContent.Manual, size.Width, size.Height, content.MinWidth, content.MinHeight, WindowStartupLocation.CenterOwner);
        return window;
    }
}
