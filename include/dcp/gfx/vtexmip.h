/*!
 * @file dcp/gfx/vtexmip.h
 * @brief Virtual texture mip handling.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_VTEXMIP_H
#define DCP_GFX_VTEXMIP_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * XOR mip-level deltas for virtual-texture pages.  Matching the Java
 * reference, null arrays are rejected even when the length is zero.
 * The output/apply destination may alias either input byte-for-byte.
 */
/**
 * @brief Computes the XOR delta between two mip levels.
 * @param parentMip Parent mip bytes.
 * @param childMip Child mip bytes.
 * @param length Number of bytes.
 * @param delta Receives the XOR delta.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VirtualTextureMipDeltaCompute(const dcpU8 *parentMip, const dcpU8 *childMip,
                                             dcpSize length, dcpU8 *delta);
/**
 * @brief Applies an XOR mip delta to a parent mip.
 * @param parentMip Parent mip bytes.
 * @param delta XOR delta bytes.
 * @param length Number of bytes.
 * @param output Receives the reconstructed child mip.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VirtualTextureMipDeltaApply(const dcpU8 *parentMip, const dcpU8 *delta,
                                           dcpSize length, dcpU8 *output);

DCP_END_EXTERN_C

#endif
