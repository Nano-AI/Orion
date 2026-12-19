# Orion: status

Where the project stands and what comes next.
Keep it to this page: history is `git log`, work is [GitHub issues](https://github.com/Nano-AI/Orion/issues).

**Updated:** 2026-11-28

## Where it stands

The Avalonia app is Orion on macOS and ships as alpha pre-releases on GitHub.
Windows and Linux build, test and package in CI on Dawn and run on real NVIDIA hardware on Linux; neither is a supported release yet.
Feedback: a toolbar Feedback button and an occasional toast (after 10 active minutes, at most twice in 3 days, quiet once given for a version) open the Tally form with the system, hardware, session counts and the open photo's camera and format, never a path or name (`Chrome/Feedback.cs`, `FeedbackFacts.cs`).
Windows also builds a Microsoft Store MSIX (`tools/package-msix.sh`), unsigned since the Store signs it, with Velopack's updates off inside it; the developer's Partner Center steps are in `shell/README.md`.
Shipped on `main`: export off macOS in sRGB, Display P3 and Adobe RGB with the camera's EXIF and XMP (Little CMS, LibRaw), JPEG XL export, foreign-XMP preservation, region-of-interest rendering, lens correction from DNG opcodes, stacking (noise and star modes, streamed), Velopack installers and updates, one palette and brand across app and site, black and white with Lightroom's eight-band gray mix (S6.2, `research/bw-mix.md`).
Film tab (2026-12-18, `research/film-emulation.md`): twenty stocks from published datasheets in five categories, picked from a menu with a preview of each, with each stock's datasheet contrast, halation from the base's optics, rms-ranked grain, and Glow and Fog modelled as a diffusion filter and veiling haze in linear light ahead of the film. Parked on `film/physical-grain`: grain from a stochastic model of the emulsion, held for the developer because US 12,705,810 (Northwestern, live to 2044) may read on it (`research/film-grain-physical.md` on that branch). Not yet built: the exotic batch (aerial and infrared, cinema print, Harman Phoenix) listed in the 2026-12-18 research, and per-stock colour casts (Golden 200 reads teal, not warm).
Crystal grain (2026-12-19, `research/film-grain-crystal.md`, branch `film/crystal-grain`): the Film tab's Grain option, off by default, renders each emulsion layer grain by grain (Newson et al. 2017, sized from each sheet's rms) in tiles after the photo comes to rest, 2 s (Mono 400) to 76 s (Portrait 400) at 24 MP, replacing Standard's grain once done; not a patent clearance.

White balance has Lightroom's selector (W, a click on a neutral) and menu (As shot, Auto as grey world, six presets on the CIE daylight locus and illuminant A), S6.1, `research/white-balance.md`.

`main` passes every gate on a real Mac, on a Linux machine with an RTX 3070 (`tools/open-pr.sh` runs there too) and in CI on all three systems (issues 37 and 41 closed, #47, #48).

Orion is Apache-2.0 again since 2026-11-27, every revision; `NOTICE` credits the creator and goes with every redistributed copy.

**v0.6.0-alpha.3 is out** (2026-11-20, tag on `1a3c944`): seven changes from alpha 2 testers, PRs 75 to 81, and the licence map PR 82.
Tool tabs show their names; secondary text is 7:1 on the panel and the selftest holds an 11 floor; a first-run hint and an Open-a-folder button on the welcome; a Batch menu (copy, paste, sync, select all, export all) and a toolbar that fits from 1100 wide; Windows keeps the system title bar; four causes of the strip's dead wheel fixed; a Path mask, filled by Skia into the kind 4 matte (`research/masking.md`).
Not tried on real Windows or Linux hardware: the title bar and strip fixes above all.
The release carries Velopack's feed, so alpha 2 installs are offered it, and GLib's and gettext's source for the two LGPL libraries the Mac bundle now ships.

This session (PRs 57 to 60), measured with `tools/bench.py --ab` on the RTX 3070 at 42 MP:

| Change | Before | After |
|---|---|---|
| Pan past fit, the rest render (UI thread), PR 58 | 171 ms stall | 0 ms; region renders submit without waiting, the hand renders under it |
| Slider drag, a preview frame on the CPU canvas, PR 59 | 108 ms | 25 ms (bilinear under 2x; histogram and flat frame read on settle) |
| GPU held by the engine after a render / a swap, PR 60 | 1934 / 2040 MiB | 1094 / 1094 MiB (kept photos keep nothing on the card, one grain plate, lazy mattes, idle trim) |
| Swap peak | 2584 MiB | 2220 MiB |
| Lens profile, PR 57 | only the editor's session | every session, compare's candidate and batch export included |
| CI, `ci: lean runs` | Windows vcpkg never cached (11 min a run); Linux rebuilt opencv every run (2.5 to 5.5 min); main runs cancelled each other (3 of the last 5); no Windows selftest on a PR; MCP tests and greps never ran | vcpkg caches save whenever a run builds a package; every main commit gets a run; the Windows selftest on every PR; a `gates` job; a timeout on every job |
| Clipping and the histogram (Lightroom parity) | flags a reading only, histogram inert | J, the flags or Alt on a tone slider paint clipped pixels on the canvas; a drag across the histogram moves Blacks, Shadows, Exposure, Highlights or Whites, one undo step |
| Undo across photos (Lightroom parity) | history reset on every open | each photo keeps its own, the last 20 left, 50 steps each |
| Denoise threshold per starlet scale, ISO 8000 frame, PR 66 (research/high-iso.md §7) | luma 0.82-1.63x off its noise, chroma at luma's deviation (0.61-3.8x under) | a measured per-scale, per-class table after RCD, luma and chroma apart, within 5% |
| Zoom presets and pick flags (Lightroom parity) | fit and 1:1 only; rating and reject only | 1:4 to 4:1 by command and Ctrl+= / Ctrl+-; P, X, U flags in `orion:Pick`, a Picked filter |
| Launch to first picture, a published build (ReadyToRun) | 1348 ms, the window 1039 (built 519, laid out 510) | 870 ms, the window 452 (299, 153); one more pass over 50 ms after it (frozen 102 to 156 ms) |

On a GPU slower than 160 ms a render, a burst of typed values or held keys read the histogram and flat frame once per render; `Settled` now times the gap between renders, so it reads once, after the last.
The clipping overlay's pixel checks wait for the canvas to hold the newest render's copy: on WARP that settle read had been landing it for them, and a copy stand-in that lands 200 ms late now shows it on any GPU; the histogram drag check also waits for the photo it reopens.
A rest render that fails past fit (a lost device, shaders older than the engine) is asked once per view: the failure redrew the canvas, which asked for the landing view again, and that Render-priority chain froze the UI thread under a gliding spring (the Linux selftest spun 2 h 47 min on a tree with stale shaders beside the app).

A binary and a kernel that disagree on a parameter block's size now fail the render by name on Metal too ("kernel 'geometry' (node 'geometry') takes a 112-byte parameter block but was given 128"), from Metal's reflected `bufferDataSize`; it had rendered one flat black frame when a stale binary loaded today's metallibs.
A Metal command buffer dropped before its commit now ends its encoder, where Metal had aborted the process.

## Next, in order

1. Zero-copy present off macOS: Windows (D3D11 keyed mutex into ANGLE, opt-in) and Linux (the one Vulkan allocator, not yet built). Issue 24.
2. A Linux CI runner with a GPU; AMD, Intel, native Wayland and a non-NixOS desktop are untested. Issue 24.
3. A hand render still costs the UI thread 15 to 25 ms (window upload and encode) plus ~12 ms for the copy's take: a worker-thread engine, or a GPU-side window crop from the full graph's source, and the copy off the UI thread.
4. Adobe `.lcp` lens profiles wait on the developer: the reader is on branch `lcp-adobe-profiles`, and its only source for four field meanings is a patent. Issue 5.
5. Owed checks: one real DJI `FC8482` DNG through the opcode path; stacking thresholds tuned on real star, flat and dark frames; band streaming for stacks over the memory available.
6. Camera profiles. Issue 4.
7. Smaller follow-ups: the lens switch reaches sessions already open; the selftest closes the canvases it leaves subscribed; an exact-size copy for the fit picture; highlight pins are unmeasured; a kept session's 5 MB decimated preview copy; frugal renders still wait inside `giveBack`.
8. CI flake: macOS packaging failed once with `hdiutil: create failed - Resource busy` on a green selftest (PR 57); `tools/package-app.sh` should retry the image.

## Hazards worth knowing

- Homebrew's OpenCV 5.1 brought 27 more dylibs into the Mac bundle (PR 82, `planning/LICENSE-AUDIT.md`): GLib and libintl are LGPL-2.1+, so every release that ships them carries their source; the same duty is unmet for libquadmath; `opencv@4` or a GLib-free HarfBuzz would drop them.
- A path-masked photo opened in alpha 2 shows the mask as empty, and an edit there drops the path.
- Two wall-clock checks each failed once on GitHub's macOS runners on release day and passed on a re-run: the selftest's "four renders each 200 ms long" (`SelfTest.Layout.cs`) and orion-tests' "node times sum to within a factor of 3" on Dawn.
- `ParityChecks`' photo half (31 checks) runs in the gates since `FilteredSteps` waits for the photo it reopens; before that, `SelfTest.Parity.cs:27` returned while that photo was still decoding.
  Two of its checks fail on Windows and are skipped there, issue 88.
- `shell/bin-native/present_test` cannot open a RAW by a relative path, which is what `open-pr.sh` passes by default: set `ORION_SAMPLES` to an absolute folder.
- `samples/_PIC8095.ARW` has people in the plaza at its base: fine as a test frame, never for a published render.
- Most mask selftest checks need a lit sample: the radial, brush, path bulge and path feather checks want +10 of 255 at fixed points, which a dark subject never gives though the masks work (the bulge reads 9.6 on `underexposedsubject.ARW`).
  The path's inside and corner-drag checks compare with the same +1.5 EV unmasked, so they hold on any photo that is not black or blown at their points.
- On the Linux machine another process holds 2 GB of the 8 GB card for good; two Orion GPU runs at once run each other out of memory, so every gate and bench there goes under one lock (`flock`).
- On Linux the shim builds only when CMake is configured with `-DORION_SHELL_DIR=shell`, and `dotnet build` does not copy it next to the app (`open-pr.sh` does).
- 42 MP with clarity, denoise and texture on: a Luminance tick of the full graph is 155 ms in the engine and 161 ms in the app, against 69 ms of GPU work; the slowest node is `denoise:blur 0` at 5.1 ms (RTX 3070, `tools/bench.py --scenarios drag-heavy,engine-heavy`, GPU timestamps).
  The batch is 80 ms of the 155: the other half is CPU before the submit, unprofiled.
- Snapshots and mattes share a stem across `photo.ARW` and `photo.dng`.
