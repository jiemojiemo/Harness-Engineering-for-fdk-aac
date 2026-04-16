#include <gtest/gtest.h>

#include "noisedet.h"

namespace {

void SetBand(FIXP_DBL *spectrum, int offset, FIXP_DBL a, FIXP_DBL b,
             FIXP_DBL c, FIXP_DBL d) {
  spectrum[offset] = a;
  spectrum[offset + 1] = b;
  spectrum[offset + 2] = c;
  spectrum[offset + 3] = d;
}

}  // namespace

TEST(FDKaacEncNoiseDetectTest, ResetsLowerAndNarrowBands) {
  FIXP_DBL spectrum[10] = {};
  INT maxScale[MAX_GROUPED_SFB] = {};
  INT offsets[4] = {0, 4, 6, 10};
  FIXP_SGL fuzzy[MAX_GROUPED_SFB] = {};
  FIXP_SGL tonality[MAX_GROUPED_SFB] = {};
  NOISEPARAMS params = {};
  params.startSfb = 1;
  params.minSfbWidth = 4;

  FDKaacEnc_noiseDetect(spectrum, maxScale, 3, offsets, fuzzy, &params,
                        tonality);

  EXPECT_EQ(fuzzy[0], (FIXP_SGL)0);
  EXPECT_EQ(fuzzy[1], (FIXP_SGL)0);
  EXPECT_EQ(fuzzy[2], (FIXP_SGL)MAXVAL_SGL);
}

TEST(FDKaacEncNoiseDetectTest, PsychTonalityCanRejectUniformPowerBand) {
  FIXP_DBL spectrum[4] = {};
  INT maxScale[MAX_GROUPED_SFB] = {};
  INT offsets[2] = {0, 4};
  FIXP_SGL fuzzy[MAX_GROUPED_SFB] = {};
  FIXP_SGL tonality[MAX_GROUPED_SFB] = {(FIXP_SGL)MAXVAL_SGL};
  NOISEPARAMS params = {};
  params.startSfb = 0;
  params.minSfbWidth = 4;
  params.detectionAlgorithmFlags = USE_POWER_DISTRIBUTION | USE_PSYCH_TONALITY;
  params.powDistPSDcurve[0] = FL2FXCONST_SGL(0.0f);
  params.refTonality = FL2FXCONST_DBL(0.0f);
  SetBand(spectrum, 0, FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.25f),
          FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.25f));

  FDKaacEnc_noiseDetect(spectrum, maxScale, 1, offsets, fuzzy, &params,
                        tonality);

  EXPECT_EQ(fuzzy[0], (FIXP_SGL)0);
}

TEST(FDKaacEncNoiseDetectTest, PowerDistributionCanRejectUnevenBandBeforePsychTonality) {
  FIXP_DBL spectrum[4] = {};
  INT maxScale[MAX_GROUPED_SFB] = {};
  INT offsets[2] = {0, 4};
  FIXP_SGL fuzzy[MAX_GROUPED_SFB] = {};
  FIXP_SGL tonality[MAX_GROUPED_SFB] = {(FIXP_SGL)MAXVAL_SGL};
  NOISEPARAMS params = {};
  params.startSfb = 0;
  params.minSfbWidth = 4;
  params.detectionAlgorithmFlags = USE_POWER_DISTRIBUTION | USE_PSYCH_TONALITY;
  params.powDistPSDcurve[0] = (FIXP_SGL)MAXVAL_SGL;
  params.refTonality = FL2FXCONST_DBL(0.5f);
  SetBand(spectrum, 0, FL2FXCONST_DBL(0.5f), FL2FXCONST_DBL(0.25f),
          FL2FXCONST_DBL(0.25f), FL2FXCONST_DBL(0.25f));

  FDKaacEnc_noiseDetect(spectrum, maxScale, 1, offsets, fuzzy, &params,
                        tonality);

  EXPECT_EQ(fuzzy[0], (FIXP_SGL)0);
}
