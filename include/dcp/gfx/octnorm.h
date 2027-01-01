/*!
 * @file dcp/gfx/octnorm.h
 * @brief Octahedral normal encoding.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_OCTNORM_H
#define DCP_GFX_OCTNORM_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

#define DCP_OCTAHEDRAL_NORMAL_MINIMUM_BITS 2
#define DCP_OCTAHEDRAL_NORMAL_MAXIMUM_BITS 15
#define DCP_OCTAHEDRAL_NORMAL_DEFAULT_BITS 10

/*!
 * Octahedral unit-normal mapping with per-component quantization.  Packed
 * values use the low 2 * bits bits: qx in bits 0..bits-1 and qy in bits
 * bits..2*bits-1.  Floating-point results follow the Java single-precision
 * operation order; round-trip direction error is within the quantization
 * step (about 2 / ((1 << bits) - 1) plus float rounding).
 */
DCP_Status DCP_OctahedralNormalPack(float x, float y, float z, dcpU32 bits, dcpU32 *packed);
DCP_Status DCP_OctahedralNormalUnpack(dcpU32 packed, dcpU32 bits, float normal[3]);

DCP_END_EXTERN_C

#endif
