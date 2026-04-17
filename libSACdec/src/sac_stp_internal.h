#ifndef SAC_STP_INTERNAL_H
#define SAC_STP_INTERNAL_H

#include "sac_stp.h"
#include "sac_rom.h"

#define BP_GF_SIZE 25
#define STP_UPDATE_ENERGY_RATE 32
#define SF_SCALE 2

struct STP_DEC {
  FIXP_DBL runDryEner[MAX_INPUT_CHANNELS];
  FIXP_DBL runWetEner[MAX_OUTPUT_CHANNELS];
  FIXP_DBL oldDryEnerLD64[MAX_INPUT_CHANNELS];
  FIXP_DBL oldWetEnerLD64[MAX_OUTPUT_CHANNELS];
  FIXP_DBL prev_tp_scale[MAX_OUTPUT_CHANNELS];
  const FIXP_CFG *BP;
  const FIXP_CFG *BP_GF;
  int update_old_ener;
};

void combineSignalCplx(FIXP_DBL *hybOutputRealDry, FIXP_DBL *hybOutputImagDry,
                       FIXP_DBL *hybOutputRealWet, FIXP_DBL *hybOutputImagWet,
                       int bands);

void combineSignalCplxScale1(FIXP_DBL *hybOutputRealDry,
                             FIXP_DBL *hybOutputImagDry,
                             FIXP_DBL *hybOutputRealWet,
                             FIXP_DBL *hybOutputImagWet, const FIXP_CFG *pBP,
                             FIXP_DBL scaleX, int bands);

void combineSignalCplxScale2(FIXP_DBL *hybOutputRealDry,
                             FIXP_DBL *hybOutputImagDry,
                             FIXP_DBL *hybOutputRealWet,
                             FIXP_DBL *hybOutputImagWet, FIXP_DBL scaleX,
                             int bands);

#endif
