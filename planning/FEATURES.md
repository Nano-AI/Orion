# Orion — Feature Map

Status: **M0–M6** = target milestone · **cut** = explicitly out. **Scope locked 2026-07-27** — no `?` remain.
**M6 added 2026-08-10 (#212)**: the committed batch from the Lightroom audit, by developer instruction — stories and costs in `ROADMAP.md`. The audit's bigger items are recorded in §15 and are **not** committed; nothing there gets code before a decision row settles it.
Algorithm picks come from `RESEARCH.md`; stack from `ARCHITECTURE.md`.

## 1. Library & Browse
| Feature | Status | Notes |
|---|---|---|
| Folder-based browse (no catalog) | M1 | Matches how you already work |
| Grid + filmstrip, fast thumbnails | M1 | Async workers, LRU cache. The grid is the gallery view (#204): G toggles it, embedded-preview cells at 200-400 pt, rate/reject/trash without a decode |
| Star ratings, reject flags, color labels | M1 | Written to XMP sidecar. Pick flags too (P, X, U, the Picked filter): `orion:Pick`, since Lightroom keeps picks in its catalog, not in XMP |
| Filter/sort by rating, flag, label, date | M1 | SQLite index makes this instant |
| XMP sidecars as source of truth | M1 | Portable, no lock-in |
| Live folder watch (FSEvents) | M6 | S6.9 — a rating written by another app appears without reopening. Costed under *Library index* in `ROADMAP.md` |
| Import from card (copy + rename) | **cut** | Point Orion at a folder; card offload stays in Finder. Zero import code, no data-safety failure modes |
| Keywords / search | cut (v1) | Catalog territory |

## 2. RAW Decode
| Feature | Status | Notes |
|---|---|---|
| Sony ARW | M0 | Only priority format for v1 |
| Other Bayer cameras via LibRaw | M2 | Mostly free once ARW works |
| DNG | M2 | |
| Linear DNG (demosaiced) read | ✅ 2026-08-24 | The develop graph grows a one-node linear head; WB/matrix path identical from there on. Built for the HDR merge, works for any LinearRaw file |
| **HDR merge (2+ frames → linear DNG)** | ✅ 2026-08-24 | Handheld: ORB+RANSAC+ECC alignment (OpenCV, #192), SNR-weighted radiance merge, reference-consistency deghost. Output lands beside the sources and is a normal library photo. #189–#192, `research/hdr-merge.md` |
| **Photo stacking (noise, star, landscape → linear DNG)** | ✅ 2026-10-30 | N frames to one DNG beside the sources: noise (HDR-merge alignment), star (triangle matching + RANSAC homography; 0.029 px median star error, 0.010 px max on a 14 mm sky turn), landscape (sky on the stars, ground unaligned, painted split); per-pixel rejection by frame count, optional Darks… and Flats… on the mosaic, `--stack` headless; the Library suggests a stack for 5+ steady-cadence frames. CPU: 24 MP star mode 10 frames 15.6 s. ⚠ Tuned on synthetic frames; sky/ground split patent-unassessed. #391, `research/stacking.md` |
| **Non-RAW input: JPEG / TIFF / PNG** — digicams that shoot no RAW (Kodak PixPro FZ/AZ), phones, scans | planned (#314) | ImageIO decode into the existing linear head (`raw::LinearImage`). The work is the default look, not the decode: an unedited JPEG must render as itself, not under the +1.2 EV baseline, contrast 1.45 and AgX meant for scene-linear RAW — a GPU identity test. ⚠ `Sidecar.url(for:)` drops the extension, so `DSC1.ARW` and `DSC1.JPG` would share `DSC1.xmp`: fix before shipping. 8-bit, already-clipped input limits dramatic edits; RAW-calibrated denoise needs a rendered-input behaviour. Test pair: `_PIC8095.JPG` beside its ARW |
| iPhone HEIC | planned (#314) | ImageIO on macOS, under Apple's HEVC licence. ⚠ HEVC decode on Windows/Linux is a patent question for the developer (CLAUDE.md), not a library choice |
| iPhone ProRAW (DNG) | planned (#314) | A linear DNG, so the linear head should take it — untested, no iPhone file in `samples/`. JPEG-XL ProRAW (iPhone 16 Pro option, DNG 1.7) needs LibRaw built with the Adobe DNG SDK; Homebrew's is not |
| Kodak PixPro RAW (AZ901, S-1) | planned (#314) | LibRaw 0.22.2 lists both. Needs their extension in `Library.rawExtensions` and a sample file |
| X-Trans (Fuji) | M5 | ⚠ **Corrected 2026-08-02, #114.** Not "a Markesteijn port" — that algorithm has **no published description** and the accessible copies are GPL-3. LibRaw already ships it as `xtrans_interpolate` under **LGPL-2.1/CDDL-1.0**. The cost is decision #29's ordering (a CPU demosaic takes the temperature slider off the live path), not the licence. `research/demosaic-xtrans.md`; seven pieces in `ROADMAP.md`, two of which may say stop |
| Demosaic: RCD | M0 | MIT impl, ▲ quality, excellent GPU fit |
| Demosaic: bilinear for thumbs/zoomed-out | M0 | |
| Demosaic: dual (RCD+VNG4) quality option | M4 | |
| Highlight recon: clip + inpaint-opposed | M1 | Cheap, stable default |
| Highlight recon: region-scoped (Dirichlet fill) | M3 | ✅ **Built and wired 2026-08-01**, `research/highlight-reconstruction.md`, decisions #96, #102, #103. Rouf, Lau & Heidrich (PROCAMS 2012) §3.2 as Gortler et al.'s pull-push. ⚠ Renamed from "segmentation-based" — a Dirichlet solve is already region-scoped, so there is no component pass. Fills `Ω^∩`, the fully blown core `highlights.slang` cannot reach; runs on the existing Highlights slider and is off at zero. **+24 nodes, +215 MiB** — the pyramid is solved at a quarter resolution and costs 30 MiB of that, against ROADMAP's ~516 MB estimate at full. §3.3's detail transfer and §3.4's falloff remain |

## 3. Global Adjustments
| Feature | Status | Notes |
|---|---|---|
| Exposure, contrast, highlights/shadows, whites/blacks | M1 | All scene-linear. ⚠ The four tone bands are versioned per photograph since #276: `process` 1 is the bands as shipped, 2 adds an identity band at middle grey so a midtone face is off the Highlights flank; a fresh photograph gets 2, a sidecar keeps its own, and only `set process` moves it (no panel affordance yet) |
| White balance (temp/tint, eyedropper, presets) | M1 | ✅ **Built 2026-11-07** (S6.1): the selector (W, a click makes the patch neutral, solved through the DNG temperature/tint model and checked on a re-render) and Lightroom's menu (As shot, Auto as grey world, Daylight, Cloudy, Shade, Tungsten, Fluorescent, Flash) in the Light tab, `research/white-balance.md` |
| Film emulation | — | ✅ **Built 2026-12-18**: a Film tab with seven stocks from published datasheets (Portra 400, Ektar 100, Vision3 500T, the same without its backing, Velvia 50, a hypothetical tungsten slide, Tri-X 400), per-layer curves, interimage, halation and a slide's projection, with Strength and Halation sliders and each stock's grain (`film.slang`, `research/film-emulation.md`). Glow and Fog, a diffusion filter's spread and Koschmieder haze in linear light ahead of the film, with or without a stock (§6). Thirteen more on 2026-12-18 (Portra 800, Gold 200, UltraMax 400, Superia 400 and 1600, Pro 400H, Kodachrome 64, Ektachrome E100, Provia 100F, Vision3 250D, Ektachrome Infrared EIR with an estimated infrared layer, Double-X 5222, T-Max P3200); each stock's own datasheet contrast, halation from the base's optics, grain from published rms |
| B&W conversion + per-band gray mix | M6 | ✅ **Built 2026-11-07** (S6.2): Treatment (Color or Black & white) and eight band sliders in the Color tab, gray = Rec.2020 Y times a per-band gain in stops after every colour control and before the grade (`ops/bw_ops.slang`, `research/bw-mix.md`); the Monochrome preset turns it on |
| Vibrance / saturation | M1 | |
| Tone curve (parametric + point, per-channel) | M2 | |
| HSL / color mixer (8 hue bands) | M2 | |
| Color grading wheels (ASC CDL slope/offset/power) | M3 | |
| Split toning | **cut** | ❌ **Refused 2026-08-01, decision #97.** It is the grading wheels with fewer controls, and Adobe retired the panel it copies in Oct 2020 in favour of exactly what Orion already ships. Its one real remainder — **Balance**, a signed EV offset on the three zone centres — ✅ **shipped 2026-08-01, decision #104**, on the grading panel under the wheels it moves |

## 4. Color Science
| Feature | Status | Notes |
|---|---|---|
| Scene-referred linear Rec.2020 f16 pipeline | M0 | Foundational — no Lab anywhere |
| AgX-family sigmoid tone mapper (2–3 sliders) | M1 | The "great defaults" engine |
| Camera matrices from Adobe DNG data | M1 | Sony first |
| User-loadable DCP profiles | M4 | RawTherapee's model |
| Creative LUTs (.cube, tetrahedral interp) | M3 | Post-tone-map |

## 5. The "180°" Toolkit
| Feature | Status | Notes |
|---|---|---|
| Local Laplacian clarity / texture | M3 | Halo-free local contrast — big visual payoff. ✅ Clarity built. **Texture built 2026-10-18 as noise-aware gain on the fine starlet scales, not in the LLF** (`research/high-iso.md` §2); Clarity's noise guard now reads the frame's measured σ (§3) |
| Single-image exposure fusion (shadow lift) | M3 | The "phone photo pop" ingredient |
| Dehaze (dark channel prior) | M3 | |
| One-click auto-enhance | M3 | Combines the three above + percentile auto-levels |
| **Bilateral grid + Bilateral Guided Upsampling** | **M1** | Built early, before needed — general escape hatch for the 16 ms budget (`RESEARCH.md` §4) |
| Learned auto-enhance (HDRnet-class) | cut (v1) | v2 experiment |

## 6. Detail
| Feature | Status | Notes |
|---|---|---|
| Sharpening (amount/radius/masking) | M2 | |
| Denoise: profiled wavelet (à-trous) | M2 | Per-camera/ISO noise model |
| Denoise: coarse chroma Smoothness | M2+ | ✅ **Built 2026-10-18**, `research/high-iso.md` §1, decision #305: two more starlet scales on the chroma alone at quarter resolution, `denoiseSmoothness` × `denoiseColor`; for the 20-60 px colour blotches of a high-ISO frame |
| Denoise: NLM luma option | M4 | ✅ **Built and measured 2026-10-18**, `research/high-iso.md` §4: profiled non-local means on luma ahead of the wavelet chain, `denoiseNlm` 0..1. Ships with the 11×11 / 3×3 window (19 ms preview, 0.34 s at 42 MP); the published 21×21 / 5×5 measured 3 s and stays bench-only. US patent lapsed 2020, EP withdrawn; FTO still not assessed |
| Defringe (manual purple/green) | M6 | S6.7 (#212) — lensfun's CA correction ships (§7); manual fringe suppression does not, and needs its own `research/` citation |
| Denoise: ML (NAFNet-class, Core ML) | M5 | **On-demand pass — not a graph node, not a slider.** Researched and costed 2026-08-01, **not built**: `research/denoise-learned.md`, decision #111, six pieces in `ROADMAP.md`. ⚠ The blocker is the *domain*, not the framework — Orion's denoise runs post-demosaic in linear camera RGB, which is neither the sRGB nor the Bayer domain any published checkpoint is trained for. ⚠ The ~12s/24MP figure is DxO's, carried over and **not re-verifiable** (their page 403s); NAFNet's own 65 GMAC works out to 48.1 TFLOP a frame, ≥1.6 s on optimistic hardware |

## 7. Optics & Geometry
| Feature | Status | Notes |
|---|---|---|
| Crop / rotate / straighten | M1 | |
| Lens corrections (distortion, vignette, CA) | M2 | lensfun DB |
| Perspective / keystone | M4 | ✅ 2026-08-01, decision #100. Vertical, horizontal and aspect, folded into the geometry node's one sampling pass. `research/perspective.md` |

## 8. Local Edits
| Feature | Status | Notes |
|---|---|---|
| Linear + radial gradient masks | M4 | Cheapest — pure math, no painting infrastructure |
| Luminance range mask | M4 | ✅ **Built 2026-07-30**. A band in log2 luminance on the *reference* image, so adjusting through it cannot change what it selects. ⚠ The old note here said this was cheap because M1 built a bilateral grid — M1 did not, and a range mask is pointwise so it would not have helped. `research/masking.md` §4b |
| Color range mask | M4 | Needs a colour distance and so a colour space: CIE76 in CIELAB is the cheap answer, CIEDE2000 the accurate one. Its own story |
| Mask combine (add/subtract/intersect) | M4 | ✅ **Built 2026-07-29** (decision #62). One component kernel per node, folded left from zero; up to 4 components with a per-row op, in the panel, the sidecar and undo. Pre-group sidecars migrate to a single component |
| Guided feathering of a mask | M4 | ✅ **Built 2026-07-29**. He, Sun & Tang's own named application of the guided filter — the second input binding `research/masking.md` §4 predicted, and nothing else changed in the filter. Seven nodes on the folded group, off at strength 0. Radius and epsilon are Orion's own: `UNSOURCED.md` §20 |
| AI subject / sky selection (Core ML) | M4 | Requires the mask system first. The guided pass above is what refines and upsamples a coarse matte |
| Brush mask | M4 | ✅ **Built 2026-07-29.** Reinstated from the v1 cut (DECISIONS #54) — the cost estimate was wrong: storage is a list of centres, not a raster, and edge-aware snapping is the guided filter already built. Paint on the canvas, Size/Flow/Hardness, persists in the sidecar. ⚠ A stroke over 256 dabs truncates (warns on stderr); the nib's constants are in UNSOURCED §17 |
| Mask overlay (see the coverage) | M4 | ✅ **Built 2026-07-29.** Red over the picture, drawn in `develop:linear`. A viewing aid, not an edit: never in the sidecar, never in undo, forced off around an export. UNSOURCED §18 |

## 9. Repair
| Feature | Status | Notes |
|---|---|---|
| Spot removal (clone/heal) | M4 | ✅ **Built 2026-07-30**. `research/spot-removal.md`. The zeroth-order term of Farbman et al.'s mean-value interpolant — no solver. ⚠ Bounded failure across a hard edge, recorded in `UNSOURCED.md` §21 and stated in the panel |

## 10. Effects
| Feature | Status | Notes |
|---|---|---|
| Vignette (creative, post-crop) | M3 | ✅ **Built 2026-08-01**, `research/vignette.md`, decision #103. cos⁴ natural falloff *(Reiss 1945; Kingslake 1992)* as an exposure change in scene-linear light, centred on the crop. ⚠ Not the lens vignette **correction** in §6 — that removes a measured falloff, this adds one, and a photograph can carry both |
| Film grain | M4 | ✅ **Built 2026-07-31**, `research/film-grain.md` (Newson et al. 2017 statistics, AV1 plate). This row said M4 for eleven weeks after it shipped; corrected 2026-10-18 |

## 11. Presets & Batch
| Feature | Status | Notes |
|---|---|---|
| User presets | M4 | ✅ **Built 2026-07-30**. A **patch** over DevelopState, not a state: only the groups it carries are applied. Crop, dust spots and masks are excluded from every group — they belong to one photograph. Four built-in looks, not written to the user file so improving one reaches everybody |
| Built-in looks | M4 | Sells the "stunning" promise |
| Copy/paste settings, sync across selection | M4 | ✅ **Built 2026-07-30**. Sync patches sidecars at the JSON-key level without decoding them, so an unedited photo keeps its as-shot white balance. Confirmed, with the group names in the question. ⚠ Applies to every photo in view — no multi-selection yet. Selection scoping queued **M6, S6.10** (#212). Reached from the toolbar's Batch menu as well as the Presets tab, and as the commands `copy-settings` (⇧⌘C on macOS, Ctrl+Shift+C elsewhere), `paste-settings` (⇧⌘V, Ctrl+Shift+V) and `sync-settings` (no key) |
| Batch export | M4 | ✅ **Built 2026-07-30**. One reused engine, ~466 ms a photo with flat memory. ⚠ Each photo's sidecar is restored before export — without that the second frame exports with the first frame's grade, which looks plausible. Numbered suffixes rather than overwriting |

## 12. Edit Model
| Feature | Status | Notes |
|---|---|---|
| Non-destructive op stack → sidecar | M0 | Foundational |
| Undo/redo + history panel | M1 | Undo and redo built, one history per photo kept across switches (the last 20 left); no history panel yet |
| Snapshots / versions | M4 | ✅ **Built 2026-08-01**, decision #99. The whole `DevelopState` under a name, in a sibling `PHOTO.orion-snapshots.json` — not the sidecar, which autosave rewrites 900 ms after any slider moves. Restoring keeps the working edit first, as one automatic version, because undo dies with the process. ⚠ Mattes a version names are **pinned against the sweep**; one it can no longer find is named on the row before it is pressed |

## 13. Export
| Feature | Status | Notes |
|---|---|---|
| JPEG/TIFF/PNG, quality, resize, color space | M1 | |
| Full-res tiled render path | M1 | Separate from preview pipe |
| Output sharpening, metadata options | M4 | |
| Export presets + AVIF probe | M6 | S6.11 (#212) — named export settings; verify AVIF support before promising it. ✅ JPEG XL shipped through libjxl, decision #363 |
| Watermark | M5 | ✅ **Built 2026-09-27**, decision #284. One saved mark (text or an SVG's shape) in `~/Library/Application Support/Orion/watermark.json`, a switch in the Export panel, 3x3 anchor or diagonal, one neutral gray whose opacity is the only color control. Blended in the writer after the resize and sharpening, so it is crisp at every size; never on `get_proxy` or `--batch-export` |

## 14. Performance & UI
| Feature | Status | Notes |
|---|---|---|
| <16 ms slider feedback (preview ROI pipe) | M0 | **Benchmark, not a feature — validate first** |
| Per-node caching, degrade-then-refine on drag | M1 | |
| Before/after, split view | M2 | Split-with-divider ships (`CompareOverlay`); the Y-style side-by-side does not — queued **M6, S6.6** (#212) |
| Side-by-side compare | M6 | ✅ Two photos, select and candidate, zoom and pan linked, ratings on the active side: `compare-side-by-side` (C), branch `lh/compare` (#400). The before/after Y-split of S6.6 is still the divider (#212) |
| Busy state on photo open | M6 | S6.3 (#212) — #151: the canvas holds the *previous* photograph for the 210.9 ms of a cold open, and nothing anywhere marks it stale |
| Slider color scales | M6 | S6.4 (#212) — temp blue→yellow, tint green→magenta, mixer tracks tinted per band. `AnalogTrack` is flat + accent today |
| Zoom presets | M6 | ✅ Lightroom's 1:4, 1:2, 1:1, 2:1, 4:1 (`zoom-1-4` to `zoom-4-1`); Ctrl+= and Ctrl+- step through them about the pointer, else the centre. Out of section 16: asked for with the first-hour Lightroom parity items |
| Interactive histogram | M6 | ✅ S6.5 (#212): the clipping overlay on the canvas (`show-clipping`, J; the histogram's flags; Alt on a tone slider's drag), drawn over the picture, never rendered; a drag across one of the histogram's five regions moves its slider. The regions' widths are a choice: Lightroom documents none |
| Soft proofing | M6 | S6.8 (#212) — lcms2 + OCIO already in the stack; UI plus a proof transform |
| Keyboard-first workflow | M2 | Capture One's Speed Edit is the model |
| Neutral-gray dark theme | M1 | Neutral surround improves color judgment |
| Customizable tool panels / workspaces | M5 | Capture One's differentiator |

## 15. Agent Surface

| Feature | Status | Notes |
|---|---|---|
| Agent surface: `--agent` CLI + MCP server + in-app proposal view + assistant terminal | M5 candidate | ⚠ No RAW sent to model. Proxy images (~512-1024 px, 220-900 tokens) and numbers only; human approves every edit in-app (compare split, footer buttons, panels locked during preview) before any sidecar write (#248). A fifth command-line mode reuses `Engine()`, `Sidecar`, and `Autosave` — no engine change (#244). TypeScript MCP server is a thin shell over the binary, no XMP parsing (#245). Proposed edits live as `.proposed.json` files beside the RAW; only `commit` writes the sidecar, and only a human calls it (#246). `current.json` publishes the open photo so `get_stats` and `get_proxy` resolve paths from there — the model never learns which file is open (#249). Composite edits (layers, spots, masks) are whole-value replacements with strict validation (#250). Assistant terminal column: SwiftTerm (MIT, vendored) with `Color` renamed `TermColor` to avoid SwiftUI collision, ⌘⌥A toggle, claude/codex selector (#251). Gate: `tools/check-agent.py` runs 14/14 checks in ~8 s against real server and `samples/_PIC8095.ARW` |

## 16. Recorded, not committed — needs a decision before any code (2026-08-10, #212)

From the Lightroom audit. Each of these is real but either large, patent-gated
(#174: **a citation is not clearance**), or in tension with a settled design.
None gets code before the developer settles it on an issue.

| Feature | Why it waits |
|---|---|
| Local clarity / dehaze / sharpen / noise | `AdjustmentCatalogue` refuses multi-pass filters locally **by design** — the graph is static (#77's constraint). Undoing that is an engine decision, not a panel |
| Point Color (per-sampled-hue edit) | Finer than the 8-band mixer; patent check first |
| Content-aware / generative remove | ML + patents; spot heal's bounded failure is stated in the panel today |
| HDR editing + gain-map export | Modern LR headline; Metal EDR makes it plausible, but it touches the display transform end to end |
| Panorama / HDR merge | Multi-image — VISION says single-image toolkit |
| Super resolution / lens blur / reflection removal / adaptive presets | ML, v2 territory |
| Depth range mask, people-parts masks | Depth data / segmentation models; niche next to the six shipped kinds |
| **Auto-cull: rank, filter and rate a shoot** | Developer's, 2026-09-06 — *"rank and filter through photos and auto rate then and pick out the best ones"*. ⚠ **Three problems wearing one name, and they do not share a risk profile.** **(1) Defects** — focus (Laplacian variance, Pech-Pacheco et al. ICPR 2000), clipping (the histogram already computes it), blinks (`Vision` is linked (now `shell/native/matte.mm`) and already runs segmentation in `SubjectMatte.swift`). Measurement, not inference, right nearly every time, and most of the actual work: *"340 of these 500 are soft"* is the sentence that saves the afternoon. **(2) Burst grouping** — cluster near-duplicates, rank within each by (1). Where culling time really goes. Still no aesthetics model. **(3) Aesthetic scoring** — NIMA (Talebi & Milanfar, IEEE TIP 2018) is published so the sourcing rule is satisfiable; **provenance is not the problem, taste is.** It is trained on crowd consensus and will confidently rate the photographer's favourite a 4. ⚠ **Never auto-write `rating`.** `Library.swift:19` stores 0-5 in the XMP sidecar and `:101` filters on it, so a machine-written star silently changes what the photographer can see, on files that are irreplaceable — a new field plus a sort order and a confirmed action, never a silent write. ⚠ **A cached score is not reproducible**: `Engine+Document.swift` already warns that Vision's answer moves between OS releases, which is why a missing matte is *recorded* rather than guessed; store what produced a score or store none. ⚠ Run it on the embedded preview, not the raw — 42 MP x 500 frames through anything is not free, and focus and blinks do not need full resolution. **Build (1) alone first**; (3) probably never |
| Navigator panel | |
| Reference view (pin a second image) | |
| Second-monitor support | |
| ISO-adaptive presets | Preset system is a patch model — adaptivity is a new axis |

## 16. Automation and agents (added 2026-09-13, #272; the socket surface retired 2026-09-20, #280)
| Feature | Status | Notes |
|---|---|---|
| Headless session `Orion --serve`, the `orion` CLI, the Claude Code skill, `tools/check-serve.py`, transactions and `--if-rev` | ❌ **retired 2026-09-20, #280** | Lost the bake-off to the MCP surface (§15) on two real frames; removed. Proposals (`.proposed.json`, approved in compare) are the transaction model now |
| Process version - `DevelopState.process`, process 2 tone bands | ✅ 2026-09-14, #276 | Kept from the socket branch: an identity band at middle grey keeps a face off the Highlights flank; a sidecar records the generation it was finished under. ⚠ No Develop-panel affordance yet; `set process` and `describe_edits` reach it |
| Edit-state readback `state`, the editor's open `load`, `maskrow` | ✅ 2026-09-13, #272 | Kept as scenario verbs for the repro sweep (`repro/agent-verbs.txt`); `DevelopDiff` is the session log's one diff |
| Inspection mechanisms - `RegionStats` (luma, sat, hue, RGB, clipped fractions, shading), `faces`, `maskplace`, `toframe`/`todisplay`, `zones`, `histogram`, `look`, `zoom` | ✅ 2026-09-14, #278 | Kept; the MCP surface reaches them as `get_stats` with `state`/`region`, `get_proxy` with `region`, and `detect_faces` (#281) |
| Mask fixes - `select` adds a row, a kind change drops its matte | ✅ 2026-09-13, #275 | Kept; `repro/select-adds-a-row.txt` |
| Professional-standard `check` | M-A (S-A5) | Deterministic invariants, then deltas, on the MCP surface: `get_stats region` is the reading it builds on |
| Subject and sky mattes through MCP | M-A queued (#280) | The MCP agent approximated a person with an ellipse; the editor's `select subject|sky` matte has no tool yet |
| Aesthetic score, advisory | M-A (S-A9) | Vision on device; never an objective |
| Library verbs | M-A (S-A10) | Triage and batch, through `list_folder` and `set_flag` |
