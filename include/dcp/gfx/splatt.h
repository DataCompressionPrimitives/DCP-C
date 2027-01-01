/*!
 * @file dcp/gfx/splatt.h
 * @brief Gaussian splat primitive representation.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_SPLATAT_H
#define DCP_GFX_SPLATAT_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "gslod.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_SplatAttributeAtlas DCP_SplatAttributeAtlas;

/*!
 * Immutable 2D splat attribute atlas with per-channel wavelet transforms.
 * width, height and channels must be positive; planes holds channels
 * pointers, each with width * height floats in row-major order.  Planes are
 * copied defensively.  fromSplats packs 10 channels: position xyz, scale
 * xyz, opacity and the first three spherical harmonics (zero when absent).
 * Width is the smallest power of two whose square reaches the splat count
 * (minimum 1) and height is ceil(count / width) (minimum 1); an empty
 * input yields a 1x1 zero atlas.  Wavelet transforms apply CDF 5/3 lifting
 * to each even-length flat plane and copy odd-length planes unchanged.
 */
DCP_Status DCP_SplatAttributeAtlasCreate(dcpSize width, dcpSize height, dcpSize channels,
                                         const float *const *planes, const DCP_Allocator *allocator,
                                         DCP_SplatAttributeAtlas **out);
DCP_Status DCP_SplatAttributeAtlasFromSplats(const DCP_GaussianSplat *const *splats, dcpSize count,
                                             const DCP_Allocator *allocator,
                                             DCP_SplatAttributeAtlas **out);
DCP_Status DCP_SplatAttributeAtlasDestroy(DCP_SplatAttributeAtlas *atlas);
dcpSize DCP_SplatAttributeAtlasWidth(const DCP_SplatAttributeAtlas *atlas);
dcpSize DCP_SplatAttributeAtlasHeight(const DCP_SplatAttributeAtlas *atlas);
dcpSize DCP_SplatAttributeAtlasChannels(const DCP_SplatAttributeAtlas *atlas);
DCP_Status DCP_SplatAttributeAtlasGetPlane(const DCP_SplatAttributeAtlas *atlas, dcpSize channel,
                                           float *plane, dcpSize capacity);
DCP_Status DCP_SplatAttributeAtlasWaveletForward(const DCP_SplatAttributeAtlas *atlas,
                                                 const DCP_Allocator *allocator,
                                                 DCP_SplatAttributeAtlas **out);
DCP_Status DCP_SplatAttributeAtlasWaveletInverse(const DCP_SplatAttributeAtlas *atlas,
                                                 const DCP_Allocator *allocator,
                                                 DCP_SplatAttributeAtlas **out);

DCP_END_EXTERN_C

#endif
