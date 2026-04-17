#ifndef HFGEN_PREFLAT_INTERNAL_H
#define HFGEN_PREFLAT_INTERNAL_H

#include "HFgen_preFlat.h"

#define HFGEN_PREFLAT_POLY_ORDER 3

void polyfit(int numBands, const FIXP_DBL *y, int y_sf, FIXP_DBL *p, int *p_sf);

FIXP_DBL polyval(const FIXP_DBL *p, const int *p_sf, int x_int, int *out_sf);

#endif
