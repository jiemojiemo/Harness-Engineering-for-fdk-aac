#ifndef NF_EST_INTERNAL_H
#define NF_EST_INTERNAL_H

#include "nf_est.h"

#define NOISE_FLOOR_OFFSET_SCALING 4

extern const FIXP_DBL smoothFilter[NF_SMOOTHING_LENGTH];

void smoothingOfNoiseLevels(
    FIXP_DBL *NoiseLevels, INT nEnvelopes, INT noNoiseBands,
    FIXP_DBL prevNoiseLevels[NF_SMOOTHING_LENGTH][MAX_NUM_NOISE_VALUES],
    const FIXP_DBL *pSmoothFilter, INT transientFlag);

void qmfBasedNoiseFloorDetection(
    FIXP_DBL *noiseLevel, FIXP_DBL **quotaMatrixOrig, SCHAR *indexVector,
    INT startIndex, INT stopIndex, INT startChannel, INT stopChannel,
    FIXP_DBL ana_max_level, FIXP_DBL noiseFloorOffset, INT missingHarmonicFlag,
    FIXP_DBL weightFac, INVF_MODE diffThres,
    INVF_MODE inverseFilteringLevel);

INT downSampleLoRes(INT *v_result, INT num_result,
                    const UCHAR *freqBandTableRef, INT num_Ref);

#endif
