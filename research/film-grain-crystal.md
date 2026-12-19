# Crystal grain: film grain rendered grain by grain

**Status:** built 2026-12-19, an option, off by default. The Film tab's Grain: Standard (the stock's grain node, [film-grain.md](film-grain.md)) or Crystal (this page); `filmGrainMode` 0/1 in the sidecar.
Kernel `engine/shaders/film_crystal.slang` (`filmCrystal`), the density it reads from `film.slang`'s `filmDensity` (node `film:density`), the numbers from `engine/src/pipe/FilmGrain.{h,cpp}`, the tiles and the state in `DevelopCrystal.cpp`, the shell's steps in `shell/Shared/Engine/CrystalGrain.cs`.
Constants it does not source: [UNSOURCED.md §38](UNSOURCED.md).

> ⚠ **Freedom to operate.** US 12,705,810 B2, "Real time film grain rendering and parameter estimation" (Northwestern University; priority 2023-03-16, granted 2026-08-11, listed expiry 2044-08-08), claims identifying constant regions of an image, deriving the second-order statistics of film grain from them, and synthesising the grain as correlated, signal-dependent noise. The parked branch `film/physical-grain` (`07c454d`) did that in substance and is not merged.
> This page's method is a different one: it renders the grains themselves, as the Monte Carlo renderer of Newson, Delon and Galerne (2017) does, a paper published before the patent's priority date. Nothing is estimated from an image, and no noise is synthesised from statistics: every pixel is the share of its area the rendered grains leave clear. It was chosen at the developer's instruction (2026-12-19: "explicit crystal rendering but have an option for that").
> **This is not a legal clearance.** Freedom to operate has never been assessed in this project, and no patent search was made for explicit Boolean-model grain rendering. Two second-order numbers do enter, as calibration, not synthesis: the datasheets' RMS granularity, which sizes the grains (§2), and one constant of the disc model's own covariance, computed once to carry that size from the low-density limit to D = 1 (§2).

## 1. The model

Each emulsion layer (one for a black-and-white stock) is a **Boolean model**: opaque discs of random radius centred on the points of a Poisson process whose intensity follows the image (A. Newson, J. Delon, B. Galerne, "A Stochastic Film Grain Model for Resolution-Independent Rendering", *Computer Graphics Forum* 36(8), pp. 684–699, 2017, doi:10.1111/cgf.13159, §2–4; read from HAL hal-01520260). Implemented from the paper's description; no code of theirs was used.

- **Intensity from density.** Newson's eq. (2) sets λ = log(1/(1 − u))/E[a] so that the covered share is u. On film the covered share is 1 − T and T = 10^−D, so λ·E[a] = D·ln 10: **Nutting's law** (P. G. Nutting, "On the absorption of light in heterogeneous media", *Phil. Mag.* (6) 26(153), pp. 423–426, 1913, doi:10.1080/14786441308634988). D is the layer's **net** density over base and fog, read back from the film table (`FilmGrain.cpp`).
- **Radii** are log-normal, as Newson's model allows, σ of ln r = 0.2 (unsourced), clamped at 3σ.
- **Per layer, in density, before the scan.** `film:density` writes each layer's developed density (steps 1–4 of `film.slang`, the same function the film node runs); the kernel renders that layer's grains and returns each pixel's transmittance, the share of it the grains leave clear; the film node filters those through the scanner's Gaussian and scans the result, in place of its own smooth density. The scan's curve then decides how much shows, so a negative's dense highlights carry their grain into the print's whites, where Standard's display-space weight √(Y(1 − Y)) is near zero.
- **Independent layers**: each has its own hash words, so a colour stock's grain is colour grain.

## 2. Grain size: Selwyn and Nutting–Siedentopf

Datasheets give **RMS granularity**: σ_D × 1000 at net density 1.0 through a 48 µm aperture. **Selwyn's law** (E. W. H. Selwyn, "A theory of graininess", *Photographic Journal* 75, p. 571, 1935): G = σ_D·√A is constant for a film. In the low-density limit each grain adds log10(e)·a/A of density, independently, so G² = log10(e)·a·D (the Nutting–Siedentopf relation, as `07c454d` derived it):

    G      = (rms / 1000) · √(π · 24²)        density · µm
    a_NS   = G² / log10(e)                     µm², at D = 1
    E[a]   = a_NS / 2.117                      the disc model's mean grain area

**The 2.117.** Discs overlap: at D = 1 (90 % covered) a Boolean model is grainier than the low-density law by the ratio of ∫(exp(λ·E[K(h)]) − 1) dh to its first-order term, K(h) the overlap of two discs of one radius at distance h (the covariance of a Boolean model, G. Matheron, *Random Sets and Integral Geometry*, Wiley 1975). For σ = 0.2 log-normal radii that ratio is 2.117 (1.891 for one radius), computed once by quadrature; the GPU test then measures the rendered grain against every sheet (§4). Dividing the area by it is what makes the render read the sheet's number at D = 1.

## 3. The table

`kGranularity` in `FilmGrain.h`, keyed by stock index, one row per stock in `FilmStocks.h`'s order (row 0 is no film). A stock without a row renders Standard, and `testFilmCrystalGpu` fails until it has one.

| Stock | RMS (R, G, B) | Source |
|---|---|---|
| Cine 500T, Cine 800T Glow, Tungsten Slide | 6.4, 7, 19 | Kodak VISION3 500T, H-1-5219t (July 2015) p. 4, the per-layer diffuse rms curves read at net D 1.0 (`07c454d`) |
| Slide 50 | 9 | Fujifilm Velvia 50, AF3-0221E2 item 17 |
| Mono 400 | 17 | Kodak Tri-X 400, F-4017 (2021) p. 6 |
| Portrait 400, Vivid 100, Portrait 800, Golden 200, Everyday 400 | 4.0, 2.7, 5.19, 4.76, 4.97 | Print Grain Index 37, 25, 48, 44, 46, bridged rms = 4·PGI/37 ([film-emulation.md](film-emulation.md) §3; the bridge is UNSOURCED §35) |
| Street 400, Night 1600, Pastel 400 | 4, 7, 4 | Fujifilm AF3-151E, AF3-145E, AF3-176E |
| Heritage 64, Clean Slide 100, Pro Slide 100 | 10, 8, 8 | Kodak E-55, E-4000; Fujifilm AF3-036E |
| Cine 250D | 6.5 | Kodak H-1-5207t, green at mid-scale |
| Infrared (estimated), Newsreel 250, Mono 3200 | 17, 14, 18 | Kodak TI-2323, H-1-5222, F-4001 |

Single values apply to all three layers. Adding a stock: one row, its rms per layer and the sheet it came from.

## 4. The renderer

Newson's §4 renders each pixel as a Monte Carlo average, over N points drawn from the scan's filter, of whether a point lies in any grain, with each cell's grains drawn from a hash of the cell so nothing is stored. Here:

- **Cells** are at least the largest grain wide and a whole number to a pixel, so a grain reaches only the cells next to its own and each cell takes its pixel's density. A cell's count is Poisson (inversion by sequential search, L. Devroye, *Non-Uniform Random Variate Generation*, Springer 1986, the Poisson sections), its grains' centres and radii from `pcg4d` (M. Jarzynski, M. Olano, "Hash Functions for GPU Rendering", *JCGT* 9(3), 2020) of the cell, the layer, the grain's index and a constant seed; the log-normal deviate is an Irwin–Hall sum of four bytes (J. O. Irwin; P. Hall, *Biometrika* 19, 1927), unit variance, clamped at 3σ.
- **The scan's filter** is Newson's Gaussian, σ 0.8 pixels (§4.4), applied in two steps: the kernel integrates each pixel's square (a scanner's photosite) over its points, and the film node takes a 5 × 5 Gaussian of those transmittances (`crystalDensity` in `film.slang`). The filter is the square convolved with the Gaussian, a little wider than Newson's alone.
- **Two departures from §4, both toward lower error for the cost:** the N points are a regular s × s grid in the pixel (stratified), not Gaussian draws; and the grains are rasterised, a 32 × 32 block of points at a time, into a bit mask in threadgroup memory (each grain sets a run of bits per row), rather than each point testing the grains near it. A point is covered or not exactly as in §4; the estimator is the same integral.
- **s**, the points per pixel per axis, is 2/r (r the median radius in pixels), rounded up to 32 or 64: the grid's own error is under a tenth of the grain's variance when the median grain is two points in radius. The finest stocks are capped at 64 and read grainier than their sheets (below).
- Transmittance never reads 0: half a point is the grid's limit.
- **Deterministic and tile-free:** everything is a hash of absolute frame coordinates, so any band of rows renders the same bits (tested), the same edit renders the same grains, and nothing per grain or per point is stored.

**Against the sheets** (`testFilmCrystalGpu`, the kernel's square apertures, before the Gaussian, which barely moves a 48 µm reading; 576 × 576 pixels at a 24 MP frame's 6 µm, 1,024 apertures a stock): every stock within +0 to +10 % of its datasheet rms where the median grain is at least one grid point in radius, except Vivid 100 (rms 2.7, 0.69 points): +24 %. The test allows 10 % where the radius is 1.5 points or more and 30 % below. The mean transmittance of a flat patch is the density's to 0.005: grain moves no tone.

## 5. The option, and where the time goes

| | Standard | Crystal |
|---|---|---|
| Graph | as before; `film:density` off, the plate never read | `film:density` on (full graph only, pinned) |
| While a slider moves (the preview graph) | the grain node | the grain node: Standard's grain |
| At rest | the grain node | Standard's grain until the tiles finish, then the plate, with the grain node's amount at 0: never both |
| Export | the grain node | the tiles run whole first (`Engine::exportImage`) |

`stepCrystal` renders tiles 16 rows (a threadgroup) tall, each its own command buffer, each as wide as the last one's time says takes about 30 ms of GPU (never more than twice the last), until the step's budget (16 ms from the shell, so one tile) has passed. 30 ms is a trade: smaller tiles leave the GPU's cores idle (12 ms tiles took Portrait 400 from 76 s to 127 s), larger ones hold the UI longer. The shell posts each step at Background priority (`CrystalGrain.cs`), so input and drawing run between steps and the status line counts up. Any render starting, an edit or another photo stops it; an edit that moves the density puts Standard back (`crystalStale`), and the next rest render starts again. Standard and no stock render the same bytes as before the option existed: hashed on `_PIC8095` at full size for six stocks, with and without grain, against `main` (`0d8a82a`).

Cost, Apple M4, 24 MP (`_PIC8095`, 6024 × 4024), under the heavy-run wrapper (low priority, other jobs on the machine):

| Stock | Total | Tiles | Mean tile | Worst tile |
|---|---|---|---|---|
| Mono 400 | 2.4 s | 272 | 8.6 ms | 10.6 ms |
| Cine 800T Glow | 23.0 s | 896 | 25.7 ms | 39.2 ms |
| Portrait 400 | 75.7 s | 2,674 | 28.3 ms | 70.0 ms |

The cost is the number of grains: about 2,600 a pixel a layer at D = 1 for an rms-4 stock, ten times Tri-X's, and it doubles in a negative's dense highlights.
Memory: two half-float planes, `film:density` and the plate (194 MB each at 24 MP); the kernel allocates nothing, and the plate goes back to 1 × 1 when Crystal is off (`testFilmCrystalGraphGpu`). The process footprint peaked 468 MB over the Crystal-mode render while the tiles ran, for every stock, the plate and the final re-render included.

## 6. What is not modelled

- **Dye clouds.** Colour grain is dye formed round each developed crystal, translucent and larger; here every layer is opaque discs sized to its measured granularity.
- **Clumping, and grains in depth.** Positions are independent (Poisson); a thick emulsion seen through is a 2D Boolean model, so depth adds nothing here.
- **Granularity against density** is the disc model's, not each sheet's own curve (Vision3 prints them; they peak in the toe and flatten).
- **The finest stocks** (rms under 5) are sampled at 64 points a pixel, under two points per grain radius, and read up to 24 % grainier than their sheets (§4).
- **Frames under about 3,300 pixels** on the long side hold so many grains a pixel that none shows; `crystalParams` refuses them and they stay Standard. The preview graph and region renders always do.
- Determinism is per device: the hash is integer and exact, `log10` and `exp` are the GPU's.

## 7. Against a real scan (test data, not in the repository)

One RAW/film pair: Mackenzie et al., "SillyStill" (arXiv 2411.15967, 2024), a Sony RAW and the same café on CineStill 800T, scanned at 3637 × 2433 (≈ 9.9 µm a pixel), JPEG. Ours is Cine 800T Glow at 6024 × 4024, box-reduced to the scan's pitch; each picture's grey high-passed (minus a σ 3 px Gaussian) in flat 48-pixel tiles, binned by level.

| | sd, shadows / mid / highlights (8-bit) | lag-1 autocorrelation |
|---|---|---|
| Film scan | 6.5 / 9.3 / 5.9 | 0.42 / 0.38 / 0.42 |
| Crystal | 1.5 / 3.2 / 1.9 | 0.45 / 0.40 / 0.41 |
| Standard | 1.0 / 1.4 / 0.7 | 0.73 / 0.69 / 0.71 |

- **Size:** Crystal's grain is the scan's size (lag-1 0.40 against 0.38–0.42); Standard's is larger (0.70). The size here is the scan's Gaussian: the grains are under a pixel, so the scanner's filter sets the correlation, as `07c454d` found.
- **Shadows to highlights:** all three peak in the midtones. Crystal keeps 60 % of its midtone grain in the highlights and 46 % in the shadows, the scan 63 % and 70 %; Standard keeps half of a far smaller amount in the highlights.
- **Amplitude:** Crystal is about a third of the scan's. The datasheet's 48 µm number is what Crystal is held to; the scan is one lab's, sharpened (its lag-2 is negative, `07c454d` §7) and JPEG-compressed, and its rms at 48 µm is not known. One pair is not grounds to change the model; it is recorded for the next.
- The picture's tone and colour differ (our white balance was left at 5500 K); the comparison is of the grain alone.
