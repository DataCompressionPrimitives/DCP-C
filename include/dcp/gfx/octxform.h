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
DCP_Status DCP_OctahedralNormalTransformForward(DCP_BitOutput *output, DCP_BitInput *input,
                                                dcpU64 count, dcpU32 bitsPerComponent);
DCP_Status DCP_OctahedralNormalTransformInverse(DCP_BitOutput *output, DCP_BitInput *input,
                                                dcpU64 count, dcpU32 bitsPerComponent);

DCP_END_EXTERN_C

#endif
