/*!
 * @file dcp/gfx/octxform.h
 * @brief Octahedral transform helpers.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_OCTXFORM_H
#define DCP_GFX_OCTXFORM_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/*!
 * Streaming transform from 32-bit float unit normals to packed octahedral
 * coordinates.  Each input normal is three big-endian IEEE-754 floats
 * (12 bytes); each packed normal is a big-endian 32-bit integer (4 bytes).
 * count is the number of normals; bitsPerComponent must be 2..15.
 */
/**
 * @brief Streams float normals into packed octahedral normals.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param count Number of normals to transform.
 * @param bitsPerComponent Bits per quantized component.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OctahedralNormalTransformForward(DCP_BitOutput *output, DCP_BitInput *input,
                                                dcpU64 count, dcpU32 bitsPerComponent);
/**
 * @brief Streams packed octahedral normals into float normals.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param count Number of normals to transform.
 * @param bitsPerComponent Bits per quantized component.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OctahedralNormalTransformInverse(DCP_BitOutput *output, DCP_BitInput *input,
                                                dcpU64 count, dcpU32 bitsPerComponent);

DCP_END_EXTERN_C

#endif
