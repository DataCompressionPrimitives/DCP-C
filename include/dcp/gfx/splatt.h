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

/**
 * @brief Opaque 2D splat attribute atlas.
 */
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
/**
 * @brief Creates a splat attribute atlas from channel planes.
 * @param width Atlas width.
 * @param height Atlas height.
 * @param channels Number of channel planes.
 * @param planes Array of plane pointers.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new atlas.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatAttributeAtlasCreate(dcpSize width, dcpSize height, dcpSize channels,
                                         const float *const *planes, const DCP_Allocator *allocator,
                                         DCP_SplatAttributeAtlas **out);
/**
 * @brief Creates a 10-channel attribute atlas from splats.
 * @param splats Array of splat pointers.
 * @param count Number of splats.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new atlas.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatAttributeAtlasFromSplats(const DCP_GaussianSplat *const *splats, dcpSize count,
                                             const DCP_Allocator *allocator,
                                             DCP_SplatAttributeAtlas **out);
/**
 * @brief Destroys a splat attribute atlas.
 * @param atlas Atlas to destroy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatAttributeAtlasDestroy(DCP_SplatAttributeAtlas *atlas);
/**
 * @brief Returns the atlas width.
 * @param atlas Atlas to inspect.
 */
dcpSize DCP_SplatAttributeAtlasWidth(const DCP_SplatAttributeAtlas *atlas);
/**
 * @brief Returns the atlas height.
 * @param atlas Atlas to inspect.
 */
dcpSize DCP_SplatAttributeAtlasHeight(const DCP_SplatAttributeAtlas *atlas);
/**
 * @brief Returns the number of channels in an atlas.
 * @param atlas Atlas to inspect.
 */
dcpSize DCP_SplatAttributeAtlasChannels(const DCP_SplatAttributeAtlas *atlas);
/**
 * @brief Copies one channel plane from an atlas.
 * @param atlas Atlas to inspect.
 * @param channel Channel index.
 * @param plane Receives the plane values.
 * @param capacity Capacity of the plane array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatAttributeAtlasGetPlane(const DCP_SplatAttributeAtlas *atlas, dcpSize channel,
                                           float *plane, dcpSize capacity);
/**
 * @brief Applies the forward 5/3 wavelet transform to atlas planes.
 * @param atlas Atlas to transform.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new transformed atlas.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatAttributeAtlasWaveletForward(const DCP_SplatAttributeAtlas *atlas,
                                                 const DCP_Allocator *allocator,
                                                 DCP_SplatAttributeAtlas **out);
/**
 * @brief Applies the inverse 5/3 wavelet transform to atlas planes.
 * @param atlas Atlas to transform.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new transformed atlas.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatAttributeAtlasWaveletInverse(const DCP_SplatAttributeAtlas *atlas,
                                                 const DCP_Allocator *allocator,
                                                 DCP_SplatAttributeAtlas **out);

DCP_END_EXTERN_C

#endif
