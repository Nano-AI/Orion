# Film emulation: the Film tab's seven stocks

**Status:** built 2026-12-18. `engine/shaders/film.slang` (`filmEmulate`) and `film_halo_down.slang`, nodes `film` and `film:halo …` between `develop:linear` and `grade + vignette`; the tables in `engine/src/pipe/FilmStocks.h`, the host half and its CPU reference in `FilmModel.cpp`, the wiring in `DevelopFilm.cpp`; the Film tab (`shell/Slices/Develop/FilmPanel.cs`); `filmStock`, `filmAmount` and `filmHalation` in the sidecar.
The constants this page does not source are registered in [UNSOURCED.md §35](UNSOURCED.md).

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

AaronFilm (Aaron Rasmussen, reviewed by PetaPixel on 2026-12-15) ships three looks: Liminal 640T, a tungsten cine stock with strong halation; Impossible 640T, a hypothetical reversal of it; and Technoir, a black and white. Cine 800T Glow, Tungsten Slide and Mono 400 are the nearest stocks with published data. Nothing of AaronFilm's own is used. Kodachrome was considered and left out: it was discontinued in 2009 and no datasheet was read.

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

- **M, the exposure matrix**, comes from `tools/film-matrices.py`: each Rec.2020 primary is turned into the smoothest reflectance whose colour it is (Burns, "Numerical methods for smoothest reflectance reconstruction", *Color Research & Application* 45(1), pp. 8–21, 2020: LLSS, which is linear, so three primaries span every colour), lit by D65 and weighted by the layer's datasheet sensitivity. Rows are scaled so white exposes every layer equally: the Temperature slider stays the photographer's, and a tungsten stock does not turn daylight blue behind its back. That is the one place a tungsten stock departs from a camera loaded with it, which would need an 80A filter in daylight.
- **The curve.** The datasheet points are joined by a monotone cubic (Fritsch and Carlson, "Monotone piecewise cubic interpolation", *SIAM J. Numer. Anal.* 17(2), pp. 238–246, 1980), so the curve never wiggles between the read points. It is tabulated at 256 points over mid-grey −4 to +3 log10 units and read linearly. Below the first printed point the film is at base plus fog; above the last a negative rolls off with a soft exponential shoulder and a slide stays clear (both registered).
- **Normalised by the layer's own gradient** γ_k at mid-grey, so a layer's contrast is relative to its neighbours' and the three meet at mid-grey: grey stays grey at every exposure the datasheet covers, and the stock's colour comes from where the curves part, as it does on film. Mid-grey in is 0.18 out for every stock, so Exposure means the same with film on.
- **The scan** of a negative is the transmittance a calibrated scanner reads, inverted, with the base removed (`scan_k` is the layer's density range from base to mid-grey over its γ). Its output is scene-linear: the display transform, Color grading and everything after the film node behave as they do without film.
- **Halation** is linear in exposure: the light coming back off the base is a blurred copy of the light that went through, mostly in the red layer, which sits deepest. The blur is four box passes at a quarter of the frame or less (the central-limit approximation to a Gaussian, Wells, "Efficient synthesis of Gaussian filters by cascaded uniform filters", *IEEE PAMI* 8(2), 1986), σ in millimetres on a 36 mm frame. Dividing by 1 + a keeps a flat field unchanged: halation moves light, it does not add it.
- **Softness** is a 3×3 Gaussian of σ = 0.1874 / MTF50 mm, the σ whose Gaussian MTF falls to 50 % at the datasheet's MTF50 (MTF(f) = exp(−2π²σ²f²)), capped at one pixel. It sits on top of the camera's own blur, so it is an upper bound, and on most frames it is under a pixel.

## 4. Where it sits, and why

Between `develop:linear` and the grade: after white balance, exposure, the tone sliders, the mixer and black and white, before Color grading, the display transform and grain. Film responds to the light the scene sends it, so it goes after the controls that stand in for the camera (exposure, white balance) and before the ones that stand in for the print (grading, the display's tone, grain, which [film-grain.md](film-grain.md) puts after the display on purpose). The film node is one small shader; the halation chain is five more nodes at reduced size, built disabled and switched on only when a stock with halation is chosen, so a photograph without film costs nothing and renders the same bytes.

Region renders (the zoomed view's fast path) refuse a frame with film, because halation reads the whole frame (`regionSupports`).

## 5. What is tested (`apps/tests/tests_film.cpp`)

- Each ISO table entry matches log10(0.8/S) + 1.26; every matrix row sums to 1; mid-grey lands on every curve; every table is monotone.
- Mid-grey in is neutral 0.18 out for every stock; a grey ramp stays monotone; amount 0 is the input exactly; halation on a flat field changes nothing.
- Cine 800T Glow puts red round a point light, more than twice its blue and more than the backed Cine 500T; Slide 50's clear film is 2.88 (+4 stops) and its shadows are deeper than a negative's; Mono 400 turns every colour grey.
- The kernel on a GPU matches the CPU reference to 0.5 %, with and without halation.
- The graph: no stock runs no film node and gives the same bytes; a stock without halation runs no halo node; with halation the ring round a light warms; back to no stock is byte-identical.
- The shell selftest (`SelfTest.Film.cs`): picking a stock renders through it and sets its grain in one undo step, Strength 0 brings the colour back, None takes the stock's grain away, Reset clears it.
