#ifndef DCP_MEDIA_MATHUTIL_H
#define DCP_MEDIA_MATHUTIL_H

#include "dcp/types.h"

#define DCP_MEDIA_MIX_GAMMA (((dcpU64)0x9E3779B9UL << 32) | (dcpU64)0x7F4A7C15UL)
#define DCP_MEDIA_MIX_M1 (((dcpU64)0xBF58476DUL << 32) | (dcpU64)0x1CE4E5B9UL)
#define DCP_MEDIA_MIX_M2 (((dcpU64)0x94D049BBUL << 32) | (dcpU64)0x133111EBUL)

dcpBool dcpMediaDoubleFinite(double value);
dcpBool dcpMediaFloatFinite(float value);
double dcpMediaExp(double value);
double dcpMediaAtan(double value);
double dcpMediaAtan2(double y, double x);
double dcpMediaFloorDouble(double value);
dcpI64 dcpMediaRoundToI64(double value);
dcpU64 dcpMediaMix64(dcpU64 value);

#endif
