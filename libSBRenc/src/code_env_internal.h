#ifndef CODE_ENV_INTERNAL_H
#define CODE_ENV_INTERNAL_H

#include "code_env.h"

INT indexLow2High(INT offset, INT index, FREQ_RES res);

void mapLowResEnergyVal(SCHAR currVal, SCHAR *prevData, INT offset, INT index,
                        FREQ_RES res);

INT computeBits(SCHAR *delta, INT codeBookScfLavLevel,
                INT codeBookScfLavBalance, const UCHAR *hufftableLevel,
                const UCHAR *hufftableBalance, INT coupling, INT channel);

#endif
