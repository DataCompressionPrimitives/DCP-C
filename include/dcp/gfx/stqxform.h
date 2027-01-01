/*!
 * @file dcp/gfx/stqxform.h
 * @brief Quantized transform packing.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_STQXFORM_H
#define DCP_GFX_STQXFORM_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/*!
 * Streaming transform from 32-bit float quaternions to smallest-three
 * packed 32-bit values.  Each input quaternion is four big-endian
 * IEEE-754 floats (16 bytes, order x, y, z, w); each packed quaternion is
 * one big-endian 32-bit integer (4 bytes).  count is the quaternion count.
 */
DCP_Status DCP_SmallestThreeQuaternionTransformForward(DCP_BitOutput *output, DCP_BitInput *input,
                                                       dcpU64 count);
DCP_Status DCP_SmallestThreeQuaternionTransformInverse(DCP_BitOutput *output, DCP_BitInput *input,
                                                       dcpU64 count);

DCP_END_EXTERN_C

#endif
