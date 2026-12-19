# Film emulation: the Film tab's stocks

**Status:** built 2026-12-18. `engine/shaders/film.slang` (`filmEmulate`) and `film_halo_down.slang`, nodes `film` and `film:halo …` between `develop:linear` and `grade + vignette`; the tables in `engine/src/pipe/FilmStocks.h`, the host half and its CPU reference in `FilmModel.cpp`, the wiring in `DevelopFilm.cpp`; the Film tab (`shell/Slices/Develop/FilmPanel.cs`); `filmStock`, `filmAmount`, `filmHalation`, `filmGlow` and `filmFog` in the sidecar; Glow and Fog's node `film:glow + fog` (`film_glow_fog.slang`) and its chain, §6.
The constants this page does not source are registered in [UNSOURCED.md §35, §36 and §37](UNSOURCED.md). Sixteen stocks, film's own colour balance (§7) and the derived looks (§8) were added 2026-12-19; their curves are in `FilmCurvesExotic.h`.

## 1. What is modelled, and what is not

A film look is mostly four things, and each has a published source of its own:

1. **What each layer sees.** A colour film has three emulsion layers with their own spectral sensitivities, which are not a camera's. Sensitivities are printed on every datasheet.
2. **How each layer develops.** The characteristic (H&D) curve, density against log exposure, per layer: its toe, slope and shoulder are the stock's tone curve. Also on every datasheet.
3. **How the layers act on each other.** Development inhibitor (DIR) couplers make a layer that develops heavily hold back its neighbours, which raises colour saturation beyond what the sensitivities alone give: the interimage effect (Hunt, *The Reproduction of Colour*, 6th ed., Wiley 2004, on interlayer effects in colour films; Giorgianni and Madden, *Digital Color Management: Encoding Solutions*, 2nd ed., Wiley 2008, on photographic negatives).
4. **How the film is looked at.** A negative is scanned and inverted; a slide is projected, and a slide is made with more contrast than a print because it is viewed in a dark surround, which lowers apparent contrast (Hunt 2004, on tone reproduction and viewing conditions). How much more is registered as unsourced.

Halation (light that crosses the film, reflects off the base and comes back as a red glow round highlights) and the film's softness (its MTF) are added on top, and grain is the existing `grain` node ([film-grain.md](film-grain.md)) with a per-stock setting.

**Not modelled:** dye spectral absorption and a print stock (the scan reads densities directly, as a scanner calibrated to the film does, Giorgianni and Madden 2008); reciprocity failure; push and pull processing; the colour of the orange mask (the scan removes it, as every scanner does). A stock is never more than its published curves allow: where a datasheet stops, the curve is extended and the extension is registered as unsourced.

## 2. The data

Every curve was read by eye from the manufacturer's printed graphs on 2026-12-18, at about ±0.02 density and ±0.05 log exposure: that is the honest precision of the tables.

| Stock in the tab | Built from | Source |
|---|---|---|
| Portrait 400 | Kodak Professional Portra 400 | Kodak Alaris, technical data E-4050, January 2025: characteristic curves (daylight, C-41, Status M), spectral sensitivity |
| Vivid 100 | Kodak Professional Ektar 100 | Kodak Alaris, technical data E-4046, January 2025: the same two graphs |
| Cine 500T | Kodak VISION3 500T 5219/7219 | Eastman Kodak, technical data H-1-5219t, July 2015: characteristic curves (3200 K, ECN-2, Status M), spectral sensitivity, MTF |
| Cine 800T Glow | the same emulsion without its rem-jet backing | the VISION3 data; the halation is §3's, its strength unsourced |
| Slide 50 | Fujifilm Fujichrome Velvia 50 | Fujifilm, product information bulletin 163AR0128B: characteristic curves (daylight, E-6, Status A), spectral sensitivity, MTF |
| Tungsten Slide | ⚠ no real stock | VISION3's sensitivities developed on Velvia's curve; a guess at what AaronFilm's "Impossible" imitates |
| Mono 400 | Kodak Professional Tri-X 400 | Kodak Alaris, technical data F-4017, October 2021: characteristic curve (T-MAX developer, 6 min), spectral sensitivity |
| Portrait 800 | Kodak Professional Portra 800 | Kodak Alaris, E-4040, February 2016: characteristic curves (daylight, C-41, Status M, EI 800), spectral sensitivity, MTF; Print Grain Index 48 |
| Golden 200 | Kodak Gold 200 | Kodak Alaris, E-7022, February 2016: the same two graphs; PGI 44 |
| Everyday 400 | Kodak UltraMax 400 | Kodak Alaris, E-7023, February 2016: the same two graphs; PGI 46 |
| Street 400 | Fujicolor Superia X-TRA 400 [CH] | Fujifilm, AF3-151E (printed code EIGI-03.2): characteristic curves (daylight, CN-16, Status M), spectral sensitivity (relative axis), MTF; rms 4 |
| Night 1600 | Fujicolor Superia 1600 [CU] | Fujifilm, AF3-145E (EIGI-03.2): as above; rms 7 |
| Pastel 400 | Fujicolor Pro 400H | Fujifilm, AF3-176E (EIGI-05.1): as above, C-41; rms 4 |
| Heritage 64 | Kodachrome 64 Professional | Eastman Kodak, E-55, June 2009: characteristic curves (daylight, K-14, Status A), spectral sensitivity (E.N.D. 1.0), MTF; rms 10 |
| Clean Slide 100 | Kodak Professional Ektachrome E100 | Kodak Alaris, E-4000, August 2018: the same three graphs (E-6); rms 8 |
| Pro Slide 100 | Fujichrome Provia 100F [RDP III] | Fujifilm, AF3-036E (EIGI-00.10): characteristic curves (E-6, Status A), spectral sensitivity, MTF; rms 8 |
| Cine 250D | Kodak VISION3 250D 5207 | Eastman Kodak, H-1-5207t, April 2009: sensitometric curves (5500 K, ECN-2, Status M), spectral sensitivity, MTF, rms granularity curve (about 6.5 at mid-scale, green) |
| Infrared (estimated) | Kodak Ektachrome Professional Infrared EIR | Eastman Kodak, TI-2323, September 2005: characteristic curves (AR-5, Status A), spectral sensitivity to 900 nm, MTF; rms 17. ⚠ Its infrared exposure is estimated, §3 |
| Newsreel 250 | Eastman Double-X 5222/7222 | Eastman Kodak, H-1-5222, March 2022: sensitometric curve (D-96 6½ min, gamma 0.66), spectral sensitivity, MTF; rms 14; grey base, density 0.20 (the 2003 edition) |
| Mono 3200 | Kodak Professional T-Max P3200 | Kodak Alaris, F-4001, April 2019: characteristic curve (T-MAX Developer 12 min, the EI 3200 time), spectral sensitivity, MTF; rms 18 |
| Aerial Slide | Kodak Aerochrome III MS 2427 | Eastman Kodak, AS-2569, November 2005: characteristic curves (daylight, AR-5, Status A), spectral sensitivity (E.N.D. 1.0), MTF; rms 13; EAFS 32 |
| Aerial Negative | Kodak Aerocolor III 2444 | Eastman Kodak, AS-116, November 2005: characteristic curves (daylight, C-41 5'15", maximum contrast, Status M), spectral sensitivity, MTF; rms 16; unmasked |
| Aerial Negative IV | Kodak Aerocolor IV 2460 | Eastman Kodak, AS-2652, October 2009: as 2444; rms 15.5 |
| Vivid Cine 160T | Fujifilm Eterna Vivid 160 | Fujifilm, KB-0701E, 2007: characteristic curves (3200 K, ECN-2, Status M, camera stops), relative spectral sensitivity, contrast transfer function; rms 3.5 |
| Cine Slide 100 | Kodak Ektachrome 100D 5285 | Eastman Kodak, H-1-5285, January 2000 (the February 2010 edition agrees to 0.003 D): characteristic curves (daylight, E-6, Status A, camera stops), spectral sensitivity, MTF; rms about 12 off its granularity graph |
| Classic Cine 500T | Eastman EXR 500T 5298 | Eastman Kodak, TI2082, October 1993: characteristic curves (3200 K, ECN-2, Status M), spectral sensitivity, MTF; raster; rms about 16 off its granularity graph |
| Cinema Print, Premier Print | Kodak Vision3 250D printed on Vision 2383 / Vision Premier 2393 | Eastman Kodak, H-1-2383t, July 2015 and H-1-2393t, September 1998: characteristic curves (printer tungsten, ECP-2, Status A), LAD Status A 1.09, 1.06, 1.03; §8 |
| Wild Colour 200 | Harman Phoenix 200 | Harman technology, technical information, September 2024: characteristic curve (C-41, relative log exposure), wedge spectrogram to 2856 K; raster; no MTF, no granularity |
| Mono Slide 200 | Agfa Scala 200x | Agfa-Gevaert, *The Black & White Manual*, 5EJKT 0094 (about 2001–04), p. 11: density curve (Scala process), spectral sensitivity, MTF; rms 11 |
| Infrared Mono 400 | Rollei Infrared 400, from Agfa Aviphot Pan 400S | Agfa-Gevaert, Aviphot Pan 400S data sheet, January 2006: characteristic curve (G 74 c, 42 s), absolute spectral sensitivity to 818 nm, MTF; rms 14 (50 µm). Rollei's own sheet (R210701, July 2021) has no graphs |
| Purple Swap, Turquoise Swap, Cross-Processed, Redscale, Two-Strip Colour | a published stock with one documented change | §8 |

The thirteen added on 2026-12-18 were not read by eye: every graph but two was vector artwork in its PDF, sampled from the paths and calibrated on the gridlines (about ±0.01 density); Double-X's and T-Max P3200's were read from 600 dpi renders (±0.02). Fujifilm's sheets carry only a print code, not a date.

**Asked for 2026-12-19 and left out.** WOLFEN NC500: its sheet prints the characteristic curves (C-41, relative axis) but no spectral sensitivity, so it would have no matrix. Harman Phoenix II: spectral sensitivity only, no characteristic curve. Ilford SFX 200: a wedge spectrogram and no characteristic curve. Kodak Aerochrome III Infrared 1443: only its row in AS-57 (April 2006: ISO A 40 behind a No. 12, rms 23), no curves. Rollei Infrared's own sheet has no graphs, so the stock is built from Aviphot Pan 400S, the emulsion it is reputed to be (matching 160 lp/mm, ~750 nm, clear polyester). LomoChrome Metropolis (a desaturated look with no documented mechanism) and expired film (no published ageing data) would be invention. Kodak's EIR was already in as Infrared (estimated). The digitising notes for every sheet were made in a scratch folder and are not kept; the tables in the headers are their result.

**Asked for and left out.** Kodak Aerochrome III Infrared 1443: no datasheet could be obtained; Kodak's EIR, its 35 mm false-colour Ektachrome sibling, stands in, with its own sheet. Kodak ColorPlus 200: no datasheet found. Fujifilm Eterna 250D: the Motion Picture Film Manual (KB-0707E) prints its curves on a relative axis and no spectral sensitivity or granularity, so it has no matrix and no grain. Ilford HP5 Plus and Delta 3200: Harman's sheets print relative exposure axes and no granularity at all. Vision3 50D: 250D was read instead. CineStill 800T is the existing Cine 800T Glow.

**Mid-grey on the 2026-12-19 stocks.** Aerial speeds (EAFS, ISO A) are not ISO speeds and Vivid 160 and Phoenix 200 print relative axes, so mid-grey sits at ISO 5800's speed point (green at Dmin + 0.15) plus the 1.26 below; slides at D 1.02 on green; Ektachrome 100D's camera stops are placed with N at log H −1.00, the ISO 2240 speed point for EI 100.

**Fujifilm's mid-grey.** Each Fuji sheet's §13 gives the red density an 18 % grey card should read; mid-grey is placed there on the red curve (−1.63 for Superia 400, −2.06 for Superia 1600). Pro 400H gives none and uses the ISO formula. The slides use D = 1.02 on green, as Slide 50 does; the infrared film, where the three densities average 1.0.

**Test data, not shipped.** Two sets were used to check the model and are not in the repository: about 400 Kodak Aerochrome III scans from the *digitalfilm* collection (scraped from the web, unpaired, scanned every which way), for the infrared stock's hue statistics; and one paired frame from Mackenzie et al., "SillyStill" (arXiv 2411.15967, 2024), the same café shot on a Sony A7 RAW and on CineStill 800T, for Cine 800T Glow's halation.

AaronFilm (Aaron Rasmussen, reviewed by PetaPixel on 2026-12-15) ships three looks: Liminal 640T, a tungsten cine stock with strong halation; Impossible 640T, a hypothetical reversal of it; and Technoir, a black and white. Cine 800T Glow, Tungsten Slide and Mono 400 are the nearest stocks with published data. Nothing of AaronFilm's own is used. Kodachrome, left out of the first seven, is Heritage 64 since 2026-12-18, from its 2009 sheet.

**Where mid-grey lands.** ISO 6:1993 and ISO 5800:1987 define a negative's speed from the exposure H_m at its speed point, S = 0.8 / H_m. Mid-grey (0.18) is placed at log10(0.8 / S) + 1.26, which lands on each Kodak curve's marked "normal exposure" to within 0.02 log H (`isoMid` in `FilmStocks.h`). The constant 1.26 is the fit, not a standard. A slide's mid-grey is placed where its curve gives D ≈ 1.0, the density a correctly exposed slide's mid-tone projects at; the ISO formula is defined for negatives.

## 3. What the shader computes

For a scene-linear Rec.2020 pixel c (white balance already applied):

    E_k   = M_k · c                                           k = red-, green-, blue-sensitive layer
    E'_k  = (E_k + a_k · M_k · blur(c)) / (1 + a_k)           halation, a = halation · (1, haloGreen, 0)
    x_k   = log10(max(E'_k, 1e-6) / 0.18) + midLogH
    d_k   = LUT_k(x_k)                                         (D(x) − D(mid)) / γ_k, sign-flipped for a slide
    d_k  += k_ii · (d_k − mean(d))                             interimage
    out_k = 0.18 · (10^(scan_k + d_k) − 1) / (10^scan_k − 1)   negative and mono: base removed, mid-grey kept
    out_k = 0.18 · 10^(1.3 · d_k + q · max(d_k, 0)²)           slide: projected, clear film at +4 stops
    out   = c + (film − c) · amount

- **M, the exposure matrix**, comes from `tools/film-matrices.py`: each Rec.2020 primary is turned into the smoothest reflectance whose colour it is (Burns, "Numerical methods for smoothest reflectance reconstruction", *Color Research & Application* 45(1), pp. 8–21, 2020: LLSS, which is linear, so three primaries span every colour), lit by D65 and weighted by the layer's datasheet sensitivity. Rows are scaled so white exposes every layer equally: the Temperature slider stays the photographer's, and a tungsten stock does not turn daylight blue behind its back. That is the one place a tungsten stock departs from a camera loaded with it, which would need an 80A filter in daylight, unless film's own colour balance is on (§7).
- **The curve.** The datasheet points are joined by a monotone cubic (Fritsch and Carlson, "Monotone piecewise cubic interpolation", *SIAM J. Numer. Anal.* 17(2), pp. 238–246, 1980), so the curve never wiggles between the read points. It is tabulated at 256 points over mid-grey −4 to +3 log10 units and read linearly. Below the first printed point the film is at base plus fog; above the last a negative rolls off with a soft exponential shoulder and a slide stays clear (both registered).
- **Normalised by the layer's own gradient** γ_k at mid-grey, so a layer's contrast is relative to its neighbours' and the three meet at mid-grey: grey stays grey at every exposure the datasheet covers, and the stock's colour comes from where the curves part, as it does on film. Mid-grey in is 0.18 out for every stock, so Exposure means the same with film on. Mid-grey sits exactly on a table entry, so a kink in the printed curve near it cannot pull it off neutral.
- **The stock's own contrast.** Each layer's table is divided by that layer's gradient at mid-grey, as a scanner calibrated to the film sets each channel's gain, and multiplied by the stock's green gradient over its reference's: Portra 400 for a negative and black and white, Velvia 50 for a slide. A scan or print of fixed contrast passes the film's contrast through, since a system's gamma is the product of its stages' (Hunt 2004, on tone reproduction). Before 2026-12-18 every stock had unit contrast at mid-grey, so a negative's look was little more than its matrix; now Superia 1600 is 1.31 and Eterna-like soft stocks would be below one. The references are unchanged.
- **The scan** of a negative is the transmittance a calibrated scanner reads, inverted, with the base removed (`scan_k` is the layer's density range from base to mid-grey over its γ). Its output is scene-linear: the display transform, Color grading and everything after the film node behave as they do without film.
- **Halation** is linear in exposure: the light coming back off the base is a blurred copy of the light that went through, mostly in the red layer, which sits deepest. The blur is four box passes at a quarter of the frame or less (the central-limit approximation to a Gaussian, Wells, "Efficient synthesis of Gaussian filters by cascaded uniform filters", *IEEE PAMI* 8(2), 1986), σ in millimetres on a 36 mm frame. Dividing by 1 + a keeps a flat field unchanged: halation moves light, it does not add it.
- **Halation, from the base's optics.** Light that crosses the emulsion reaches the base's back surface mostly diffuse, because a silver-halide layer scatters strongly (James, *The Theory of the Photographic Process*, 4th ed., Macmillan 1977, on halation and irradiation). Of diffuse light inside a base of index n, the share beyond the critical angle, 1 − 1/n², is totally reflected, and Fresnel's equations give the rest inside the escape cone; for cellulose triacetate, n = 1.48, the hemispherical internal reflectance is R = 0.584 (computed in the test). The returning light exposes the red layer, nearest the base, as the outgoing light did, so the halation fraction is T · R, T the share of red light the unexposed emulsion passes to the base. No sheet prints T. It was measured on the SillyStill CineStill 800T frame: at T = 0.5 (0.29) a sunlit diffuse tabletop got a thick red rim that the real frame does not show; at T = 0.02 (0.012) the rim is gone, a sunlit wall stripe keeps the faint warm edge the real frame has, and a light source several stops brighter than its surround still glows. An undeveloped emulsion is turbid and its red layer is made to absorb red, so a few percent getting through is the expected order. Rem-jet and antihalation layers absorb at the base, leaving only the gelatin/base index step, ((1.53 − 1.48)/3.01)² ≈ 3 × 10⁻⁴: zero. Double-X's grey base (density 0.20) is crossed twice at the steep angles that are totally reflected, which keeps 16 % of it: 0.0019. The halo's radius is the ring that total reflection draws, 2 · t · tan θc for a base t = 0.125 mm thick, matched by its mean radius to a Gaussian of σ = 0.18 mm. Since 2026-12-18 only Cine 800T Glow, Tungsten Slide (the same emulsion) and Newsreel 250 have halation. Applied to exposure before the curve, it shows round light sources and speculars and not round a diffuse white.
- **Grain** is each sheet's diffuse rms granularity (48 µm aperture) over the stock's green gradient at mid-grey, times one constant, 0.0012: rms is a density fluctuation, and dividing by the gradient turns it into the exposure fluctuation the scan shows. A slide's three-times-steeper curve is why its rms 8 is finer than a negative's 4. Kodak's C-41 sheets publish a Print Grain Index instead, which Kodak says cannot be compared with rms; it is bridged as rms = 4 · PGI / 37 (Portra 400, PGI 37, taken as Pro 400H's rms 4). Vision3's rms is read off its granularity curve at mid-scale. One grain size, 2 px, for every stock. Mono 3200 and Mono 400 come out grainiest; colour negatives are fine-grained, as their sheets say.
- **The infrared film's false colour.** Rows are its IR-, red- and green-sensitive layers, since those form the cyan, magenta and yellow dyes, and so the red, green and blue of the slide. The No. 12 the sheet requires is cut at 500 nm, the pass band the sheet's own MTF caption gives. Below 730 nm each row is computed from the sheet's curve as for every other stock. A RAW has no infrared, so the 36.6 % of the IR layer's daylight response that lies past 730 nm is given an estimate made from visible light: the row through three typical surfaces, neutral, foliage (strongly reflecting near-infrared while absorbing red) and blue sky (dark in the infrared, by Rayleigh scattering). Leaves come out red and rose, a red surface pastel green and the sky blue-green, as the sheet describes. The estimate is registered as unsourced. A first fit that also held a red surface's infrared to its red put foliage at violet (hue near 280°); 400 real Aerochrome scans, below, put it at rose to red (300–360°), and the sheet's own red barn renders pastel green, so that anchor was dropped.
- **Softness** is a 3×3 Gaussian of σ = 0.1874 / MTF50 mm, the σ whose Gaussian MTF falls to 50 % at the datasheet's MTF50 (MTF(f) = exp(−2π²σ²f²)), capped at one pixel. It sits on top of the camera's own blur, so it is an upper bound, and on most frames it is under a pixel.

## 4. Where it sits, and why

Between `develop:linear` and the grade: after white balance, exposure, the tone sliders, the mixer and black and white, before Color grading, the display transform and grain. Film responds to the light the scene sends it, so it goes after the controls that stand in for the camera (exposure, white balance) and before the ones that stand in for the print (grading, the display's tone, grain, which [film-grain.md](film-grain.md) puts after the display on purpose). The film node is one small shader; the halation chain is five more nodes at reduced size, built disabled and switched on only when a stock with halation is chosen, so a photograph without film costs nothing and renders the same bytes.

Region renders (the zoomed view's fast path) refuse a frame with film, because halation reads the whole frame (`regionSupports`).

## 5. What is tested (`apps/tests/tests_film.cpp`)

- Each ISO table entry matches log10(0.8/S) + 1.26; every matrix row sums to 1; mid-grey ±0.5 log H lies on every printed curve; every table is monotone.
- Every stock's table rises across mid-grey by its datasheet gradient over its reference's; every grain amount is 0.0012 · rms / gradient; the unbacked stocks' halation is the T · R computed from Fresnel's equations, every backed stock's is zero and Double-X's is a fraction; the infrared film turns a leaf red and leaves a blue sky blue.
- Mid-grey in is neutral 0.18 out for every stock; a grey ramp stays monotone; amount 0 is the input exactly; halation on a flat field changes nothing.
- Cine 800T Glow puts red round a point light, more than twice its blue and more than the backed Cine 500T; Slide 50's clear film is 2.88 (+4 stops) and its shadows are deeper than a negative's; Mono 400 turns every colour grey.
- The kernel on a GPU matches the CPU reference to 0.5 %, with and without halation.
- The graph: no stock runs no film node and gives the same bytes; a stock without halation runs no halo node; with halation the ring round a light warms; back to no stock is byte-identical.
- Own colour balance (§7): every stock under its own design light is the stock with the switch off; Golden 200 at 3200 K and Cine 500T at 5500 K are tinted within 15 % of the spectral integral; on a GPU the switch changes a tungsten stock's render and off is the stock to the byte; the facade reads any non-zero as on. Redscale's grey is red-orange; every other stock's is neutral.
- The shell selftest (`SelfTest.Film.cs`): picking a stock renders through it and sets its grain in one undo step, Strength 0 brings the colour back, None takes the stock's grain away, Reset clears it.

## 6. Glow and Fog: the optics in front of the film

Two sliders under the stock list, 0 to 1, that act with or without a stock. Both are optics, not film: a diffusion filter on the lens, and haze in the air. So both work on scene-linear light **before** the exposure matrix and the curves, in their own node `film:glow + fog` between `develop:linear` and `film`, and the stock's toe and shoulder decide how they look, as they would on a negative. The halation chain reads their output too: light the filter spread is light that reaches the base. At 0 the node and its chain are disabled and the graph is the graph it was without them.

| | Model | Source |
|---|---|---|
| Glow | out = (1 − k)·c + k·(G ∗ c): a share k of every ray is scattered into a spread function G | ISO 9358:1994, *Optics and optical instruments — Veiling glare of image forming systems — Definitions and methods of measurement*: adopts the glare spread function (GSF) and the veiling glare index (VGI) as the measures of a system's veiling glare (from ISO's published abstract; the full text was not read). Here G plays the GSF's part: the kernel the scattered share is spread by. Spencer, Shirley, Zimmerman and Greenberg, "Physically-Based Glare Effects for Digital Images", *Proc. SIGGRAPH 95*, pp. 325–334, ACM 1995: glare added to a digital image by convolving its linear light with a point-spread function (the eye's: a narrow core and wide, slowly falling tails), from the paper's abstract and the Cornell listing; its equations were not re-read for this |
| Fog | out = t·g + (1 − t)·A, g the light after Glow | Koschmieder, "Theorie der horizontalen Sichtweite", *Beiträge zur Physik der freien Atmosphäre* 12, 1924; Eq. (1) of He, Sun and Tang, CVPR 2009 ([dehaze.md](dehaze.md)), which this is run backwards |

- **No threshold, no key, no mask.** Glow is linear in the light: every pixel scatters the same share. What makes a lamp bloom and a shadow not is the scene's dynamic range — a lamp is hundreds of times its surround in linear light, so its share is visible far away — and then the film's shoulder. A daylight frame gets a soft veil from the sky; a night frame gets a halo round every light.
- **G** is two Gaussians on a reduced grid (`film:glow …`, eight box passes after Wells 1986, as halation's): a narrow core and a wide skirt, standing in for the heavy-tailed spread functions Spencer et al. describe. Their widths and weights are not fitted to any filter (UNSOURCED §36). Spencer's PSF is the human eye's; it is cited for the method — convolve linear light with a PSF — not for its numbers.
- **No tint.** A mist filter's particles are much larger than a wavelength, so its scatter is close to neutral; the "warm Pro-Mist" look is a mist filter with a warming filter stacked in it, which is the Temperature slider's job here. A warm glow comes from warm light: tungsten lamps bloom amber because the light they spread is amber. An earlier draft tinted the spread light and weighted it by luminance; both were dropped as filters with no physical source.
- **A, the airlight,** is the scene's own light blurred about a quarter of the frame wide (four more passes on the same chain, `film:fog …`), not a grey constant: a night street fogs amber round its lamps, a blue sky fogs blue. Koschmieder's A is the horizon sky; ISO 9358's veiling glare is the light of the whole field; a wide local mean sits between them. t would fall with depth; a photograph has none, so t is uniform (UNSOURCED §36).
- **Energy.** Both are weighted means of light that was there: a flat field is unchanged, and the frame's mean is unchanged up to the blur's edge clamp. The air is in front of the filter, but the haze is applied to the filtered light: the two orders give the same result when A is far wider than G (G ∗ A ≈ A), and this one keeps the direct image's weight at (1 − k)·t — 0.5 at Glow 1, 0.275 with Fog 1 too. An earlier draft added both to the unfiltered light, so at both sliders' ends the direct image's weight reached zero and the photograph became a blur.
- **Per stock.** `Stock::glow` and `Stock::fog` are what the tab sets with the stock, like its grain: Cine 800T Glow and Tungsten Slide come with some, the rest with none. They are a look the stock is known for, not its datasheet.
- **Tested** (`testFilmGlowFogGpu`): at 0 with no stock the nodes do not run and the bytes are the same; Glow and Fog leave a flat field to two display codes (the chain is half floats); Glow brightens a lamp's surround without brightening the lamp; a grey ramp stays in order under both, its black lifted and its range narrowed; region renders refuse both; and Strength 0 → another stock → Strength 1 renders the same bytes as that stock applied fresh (the table used to be skipped at Strength 0, so the new stock's matrix read the old stock's curves).

**Halation, checked against this section's rule:** `film.slang` adds halation to each layer's exposure, (E + a·M·blur(c)) / (1 + a), before the log and the curve, as §3 says. It is a fraction of exposure, spread by a Gaussian and normalised so a flat field is unchanged, and it only reaches the red and green layers. A white sign in daylight on Cine 800T Glow therefore gets a red rim from the same arithmetic that makes a lamp's halo; how strong that rim is depends on `halation` = 0.35, which is unsourced (§35).

## 7. Film's own colour balance, and why Golden 200 read teal

**The teal, measured** on `_PIC8095.ARW` (a sunlit sky and trees, camera WB Daylight), by switching parts of the model off in a scratch build and taking mean display RGB of the sky, the whole frame and a shadowed patch of foliage:

| Golden 200 | sky hue | frame hue | shadow foliage hue |
|---|---|---|---|
| No film | 216° | 208° | 128° |
| curves only (identity matrix, no interimage, no Glow/Fog) | 211° | 201° | 112° |
| + the exposure matrix | 199° | 189° | 131° |
| + interimage | 199° | 189° | 131° (saturation 0.09 → 0.10) |
| + the stock's Glow 0.35 and Fog 0.15 | 199° | 190° | 169° |

- **The matrix** turns the sky from blue to cyan. That is the sheet: Gold 200's green-sensitive layer has a secondary blue response (log 0.9–1.25 from 400 to 480 nm against a 2.24 peak), re-read from E-7022 (June 2023) on 2026-12-19 and unchanged. Integrating the sheet's sensitivities against the ColorChecker's measured "blue sky" spectrum under D65 gives the green layer 10 % more exposure and the red 12 % less than the patch's Rec.2020 values: the film's own sky is cyan. Not a reading error.
- **Fog** lit by a blue sky lifts the shadows with sky light, which is what made the whole frame read teal. Golden 200's Fog is now 0.
- **Interimage** barely matters (a 0.01 saturation change). The curves alone lean yellow off mid-grey (blue 13 % low at ±1 stop), which is Gold's warmth.
- **What the matrix cannot carry.** For real reflectances the LLSS matrix under-predicts the red layer: skin by 9 %, the ColorChecker red by 34 % (its reflectance climbs past 600 nm, where the red layer still sees and a smooth reflectance does not). A white-preserving least-squares fit on the 24 patches (Finlayson and Drew, "White-point preserving color correction", CIC 1997), tested on a second set, improved the mean error only from 0.031 to 0.025 log and left skin 13 % short. That is metamerism a RAW cannot resolve; the matrix stays.
- **Row normalisation** (white exposes each layer alike) is the other reason every stock looked neutral: it white-balances the film to the photographer's white, which film does not do.

**Film's own colour balance** (`filmBalance`, the Film tab's switch). Film does not white-balance: a daylight stock under tungsten goes orange and a tungsten stock in daylight blue, unless a filter corrects it. With the switch on, each exposure row k becomes

    M'_kj = M_kj · s_j · (Σ_j M_kj) / (M_k · d)

where s is the Rec.2020 white of the photograph's **as-shot** white balance (the camera's estimate of the light; Orion's `asShot_`, on its white-balance locus) and d the white of the stock's design light (`designK`: 5500 K on the daylight locus, 3200 K on the Planckian for the tungsten stocks). Under its own design light a stock is exactly the stock with the switch off. The as-shot light, not the Temperature slider, is the scene's: with the slider the film's cast would cancel against the photographer's correction and the slider would do nothing. The slider still works on top, as a filter on the lens would. This is von Kries scaling (each channel scaled by the light's white) done in Rec.2020 rather than in the film's own sensitivities; against the spectral integral of the sheets' curves under CIE illuminants (`tools/film-matrices.py`, `balance_check`) it is within 10 % (Golden 200 at 3200 K: red over blue 2.89 against 3.19); the test allows 15 %.

- **Default.** A stock picked onto a photograph without one turns the switch on; switching between stocks keeps it. On is how film behaves, and it is what makes Cine 500T and Vivid Cine 160T differ from the daylight stocks: in daylight they go blue, as CineStill users see without an 85 filter, and under the night sample's tungsten light the daylight stocks go orange. A daylight stock in daylight barely moves, so the common case is unchanged.
- **Old sidecars.** `filmBalance` is absent from every sidecar written before it, and absent reads 0: they render exactly as before (the graph test holds off to the byte).
- **Golden 200 on the daylight sample** moves little with the switch (its design light is close to the as-shot light), so the switch is not what fixes its teal; Fog 0 and nothing else is.

## 8. The derived looks

Each is a published stock with one documented change to which layer sees what, built by `tools/film-matrices.py` (rows) and `tools/film-curves.py` (curves). None has a datasheet of its own, and each is registered in UNSOURCED §37.

| Look | Built as | What is published |
|---|---|---|
| Cinema Print, Premier Print | scene → Vision3 250D → printed onto 2383 / 2393 → projected. Print log exposure = c − D_neg per layer, c set so mid-grey prints at the sheet's LAD; read as a slide, since a print is projected in a dark surround as a slide is | both curves, the LAD (H-1-2383t p. 3); Status M as an approximation to printing density (ISO 5-3) |
| Cross-Processed | E-6 slide in C-41: dye forms where the first developer would have made silver, so D = D_max − D_slide on a clear base; scanned as a negative | E100's curves (James, *The Theory of the Photographic Process*, 1977, on the reversal process) |
| Purple Swap | Portra 400 with the green- and blue-sensitive layers' dyes exchanged: greens go purple, blues green, yellows pink, reds stay | LomoChrome Purple's colour swaps as Lomography describes them (2013, 2019 relaunch) |
| Turquoise Swap | red and blue exchanged: blue skies go gold, warm tones turquoise | LomoChrome Turquoise as Lomography describes it (2014, 2021 relaunch) |
| Redscale | Gold 200 exposed through its base: red layer first, green behind it, blue last behind the yellow filter layer | the layer order; the losses are guesses |
| Two-Strip Colour | a red and a green record on a black-and-white negative, the green record printing both green and blue (the blue-green dye) | Kalmus, "Technicolor Adventures in Cinemaland", *J. SMPE* 31, December 1938 |

**Compared with the infrared stock the developer disliked.** None of the new stocks is a false-colour infrared film (Aerochrome 1443 has no curves), so none replaces Infrared (estimated). Infrared Mono 400 uses the same near-infrared estimate at full weight: leaves white, deep blue sky dark, as in the ~530 real Rollei Infrared scans of the *digitalfilm* set (test data, not shipped); a pale hazy sky stays mid-grey and saturated reds go black, which real infrared film does not do.
