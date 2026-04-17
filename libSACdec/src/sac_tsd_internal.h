#ifndef SAC_TSD_INTERNAL_H
#define SAC_TSD_INTERNAL_H

#include "sac_tsd.h"

#define TSD_START_BAND 7

void longmult1(USHORT a[], USHORT b, USHORT d[], int len);
void longdiv(USHORT b[], USHORT a, USHORT d[], USHORT *pr, int len);
void longsub(USHORT a[], USHORT b[], int lena, int lenb);
int longcompare(USHORT a[], USHORT b[], int len);

#endif
