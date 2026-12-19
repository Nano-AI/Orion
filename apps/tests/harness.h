/*  orion-tests — the shared harness.
 *
 *  No framework: a counter and three helpers. `report` is the only thing a test
 *  needs, and `CHECK` is sugar over it for a bare condition.
 *
 *  ⚠ This exists because `main.cpp` reached **7,656 lines** — seven times over
 *  the limit `CLAUDE.md` calls a hard constraint, and growing every session. The
 *  tests are split by subject across `tests_*.cpp`; each one includes this and
 *  nothing else of the harness. Every file is under a thousand lines.
 *
 *  The includes are gathered here rather than trimmed per file on purpose. This
 *  is a test binary, not a library: one place to add a header beats twelve
 *  places to hunt for a missing one, and the build cost is a second.
 */

#pragma once

#include "pipe/ToneCurve.h"
#include "pipe/WhiteBalance.h"
#include "raw/NoiseProfile.h"
#include "raw/RawImage.h"
#include "gpu/Device.h"
#include "gpu/Resources.h"
#include "pipe/ShaderParams.h"
#include "pipe/DevelopPipeline.h"
#include "pipe/HueSatMap.h"
#include "pipe/LensDatabase.h"
#include "pipe/LensGeometry.h"
#include "pipe/AutoEnhance.h"
#include "pipe/CubeLut.h"
#include "pipe/ExposureFusion.h"
#include "pipe/Dehaze.h"
#include "pipe/LocalLaplacian.h"
#include "pipe/HighlightFill.h"
#include <set>

#include "pipe/MaskGeometry.h"
#include "pipe/Perspective.h"
#include "util/ImageWriter.h"

#ifdef __APPLE__   // the export tests' second reader; elsewhere tests_export_portable.cpp
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#endif

#include <vector>

// libstdc++ (Linux) and MSVC's library pull in less transitively than libc++ (#376).
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <stdexcept>

#include <algorithm>
#include <utility>
#include <array>
#include <cmath>
#include <random>
#include <cstdio>
#include <cstring>
#include <string>

// The counters. Defined in harness.cpp, so every translation unit adds to the
// same tally and `main` prints one number.
extern int failures;
extern int checks;
extern int skipped;   // only under ORION_TESTS_GPU_OPTIONAL; see report()

/// Why Device::create() fails here, empty when it does not.
std::string gpuProblem();

void report(bool ok, const std::string& what, const std::string& detail = "");
void checkNear(double got, double want, double tol, const std::string& what);
void section(const char* name);

#define CHECK(cond) report((cond), #cond)

/// A written image read back whole, as 16-bit sRGB RGBA. In `tests_io.cpp`.
bool decode16(const std::string& path, std::vector<std::uint16_t>& out,
              std::size_t& width, std::size_t& height);

/// A stand-in camera file with GPS, an EXIF FNumber and IPTC place names, and
/// the reader for the first two. In `tests_io.cpp`; JPEG XL reuses them.
bool writeJpegWithGps(const std::string& path, const std::uint16_t* rgba,
                      std::uint32_t width, std::uint32_t height, std::size_t bytesPerRow);
bool metadataBlocks(const std::string& path, bool& gps, bool& exif);

/// A scratch brush accumulator, for the tests that dispatch `maskComponent`
/// directly. Decision #108 gave that kernel a seventh binding — the persistent
/// coverage it continues a stroke from — and an unbound slot in Metal is nil
/// rather than an error, so every one of these dispatches has to hand it
/// something real even when `accumUse` is zero and the kernel never touches it.
///
/// Cached per size, because several of the call sites are inside loops.
orion::gpu::Texture& scratchAccum(orion::gpu::Device&, std::uint32_t w,
                                  std::uint32_t h);

/// A flat grey mosaic `estimateNoise` measures: RGGB, Gaussian noise of
/// variance `a·signal + b` in normalized units. The defaults are the denoise
/// tests' card (`testNoiseEstimator`'s night frame, brighter and noisier so it
/// survives to eight bits); Clarity's floor test asks for a far noisier one.
/// In `harness.cpp`.
orion::raw::BayerImage noisyGrey(std::uint32_t w, std::uint32_t h,
                                 double signal = 0.25, double a = 4.0e-4,
                                 double b = 4.0e-5, unsigned seed = 31337);

/// The develop graph's output, downloaded whole in its own format.
std::vector<std::uint8_t> pixels(const orion::pipe::DevelopPipeline&);

// Every test, in one list. ⚠ A test defined and not declared here is a test that
// does not link; a test declared and not called is one that never runs, which is
// why `main.cpp` is now short enough to read its call list at a glance.
void testBindingCount();
void testParamBlockSizeGpu();
void testDisabledCacheReleaseGpu();
void testDawnParityGpu();
void testEveryKernelCompilesOnDawnGpu();
void testReleaseEveryRenderGpu();
void testProfileGpuClockGpu();
void testGpuBudget42MpGpu();
void testWarmGraphMatchesFreshGpu();
void testMemoryRuleGpu();
void testKeptPhotoHoldsNothingGpu();
void testIdleTrimGpu();
void testRegionGoesAfterFullRenderGpu();
void testGrainPlateSharedGpu();
void testPlanckianLocus();
void testWhiteBalance();
void testToneCurve();
void testCfa();
void testOrientation();
void testLensDatabase();
void testBlackLevels();
void testExportFormats();
void testExportWatermark();
void testExportJxl();
void testExportSharpening();
#ifndef __APPLE__   // tests_export_tags.cpp
void testExportColourTags();
void testExportMetadataTags();
void testExportTiffDeflate();
#endif
void testFloatToHalf();
void testDngRoundTrip();
void testLinearDngOpens();
void testDngEmbeddedPreview();
void testDngEmbeddedXmp();
void testLinearDngBaselineExposure();
void testLinearDngEngineOpen();
void testFacadeSessionSeams();
void testDisplayCopyGpu();
void testMergeExposureMaths();
void testMergeReconstruction();
void testMergeDeghostAndCoverage();
void testMergeRenderDemosaic();
void testAlignRecoversHomography();
void testAlignRefusesFeatureless();
void testHdrMergeFacade();
void testHdrMergeCancelIsAtomic();
void testStackRejection();
void testStarDetect();
void testStarAlignRecovers();
void testStarAlignRefuses();
void testStarAlignWideField();
void testStarAlignRefusesFolds();
void testStackNoiseFallsSqrtN();
void testStackRejectsStreak();
void testStackRemovesHotPixel();
void testStackNormalizesAndWeights();
void testStackSkyGroundBlend();
void testStackBandsEqualWhole();
void testStackFacadeNoise();
void testStackFacadeStars();
void testStackFacadeLandscape();
void testStackFacadeRefuses();
void testStackCancelIsAtomic();
void testStackBandsThroughStacker();
void testStackMemory();
void testStackMasterDark();
void testStackFlatGain();
void testStackBayerRoundTrip();
void testStackFacadeCalibrated();
void testStackCalibratedRaws();
void testStackBench();
void testSkySplitOrientation();
void testOrientGpu();
void testDisplayNeutrality();
void testCropGpu();
void testStraightenPivot();
void testPerspectiveMath();
void testPerspectiveShaderMatchesHost();
void testPerspectiveIdentity();
void testPerspectiveConvergingLines();
void testPerspectiveOneResample();
void testPerspectiveAutoScaleFillsTheFrame();
void testPerspectiveMaskGeometry();
void testPerspectiveMaskExtent();
void testDisplayMatrixMatchesFromFrame();
void testPlaceToFrame();
void testTexturePool();
void testPerspectiveWiring();
void testNoiseEstimator();
void testDenoiseGpu();
void testDenoiseColorOnlyGpu();
void testDenoiseDetailGpu();
void testDenoiseDetailZeroIsShippedGpu();
void testDenoiseMaskedGpu();
void testNlmGpu();
void testDenoiseOrderGpu();
void testTextureGpu();
void testDenoiseSmoothnessGpu();
void testStarletNoiseGpu();
void testDenoiseResidualGpu();
void testHighlightRecoveryGpu();
void testLinearizeClipsToWhite();
void testGradeOffsets();
void testLensGpu();
void testDngLensOpcodes();
void testLensInverseMap();
void testDngLensOpcodesThroughLibRaw();
void testLensSourceOnRealSony();
void testRegionMatchesCropGpu();
void testRegionAtFrameEdgesGpu();
void testRegionWithoutWaitGpu();
void testRegionDngLensGpu();
void testHueSatMapGpu();
void testColorGradeGpu();
void testToneBandsWithoutGuide();
void testLocalAdjustments();
void testBlackWhiteMixGpu();
void testFilmModel();
void testFilmKernelGpu();
void testFilmGraphGpu();
void testFilmGlowFogGpu();
void testFilmCrystalGpu();
void testFilmCrystalGraphGpu();
void testWhiteBalanceNeutral();
void testWhiteBalanceAtGpu();
void testLensAutoScale();
void testOutputDepth();
void testAgxLatitudeIsAnAnchoredRescale();
void testDisplayRollOffIsInjective();
void testHighlightHaloGpu();
void testHighlightFillGpu();
void testHighlightFillWiring();
void testLocalLaplacianGpu();
void testClarityNoiseFloorGpu();
void testDehazeGpu();
void testCreativeLut();
void testExposureFusionMath();
void testExposureFusionGpu();
void testFusionInvalidationGpu();
void testAutoEnhanceStats();
void testMaskGpu();
void testMaskBrushGpu();
void testMaskCompositeGpu();
void testLayerBreakRefreshesTheLayerTable();
void testMaskEightSlotsGpu();
void testMaskRefineLayerEndsGpu();
void testOverlayPaintsTheSelectedLayer();
void testBrushDabsFollowTheFrame();
void testMaskGeometry();
void testMaskGeometryInverse();
void testBayerDecimation();
void testPreviewShadowsMatchGpu();
void testSpotRemovalGpu();
void testDabBlockRejection();
void testLongBrushStroke();
void testBrushErase();
void testBrushPrefixPredicate();
void testBrushPrefixWiring();
void testBrushAccumulator();
void testBrushSpacingRipple();
void testDabHardnessAcrossNibSizes();
void testGuideEpsilonInStops();
void testMaskRangeGpu();
void testMaskColorGpu();
void testMaskMatteGpu();
void testMaskRefineGpu();
void testGrainPlate();
void testGrainGpu();
void testGrainWiring();
void testCompositionCircle();
void testCreativeVignetteGpu();
void testVignetteFollowsTheCrop();
