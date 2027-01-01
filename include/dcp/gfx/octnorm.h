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

/**
 * @brief Minimum bits per octahedral normal component.
 */
#define DCP_OCTAHEDRAL_NORMAL_MINIMUM_BITS 2
/**
 * @brief Maximum bits per octahedral normal component.
 */
#define DCP_OCTAHEDRAL_NORMAL_MAXIMUM_BITS 15
/**
 * @brief Default bits per octahedral normal component.
 */
#define DCP_OCTAHEDRAL_NORMAL_DEFAULT_BITS 10

/*!
 * Octahedral unit-normal mapping with per-component quantization.  Packed
 * values use the low 2 * bits bits: qx in bits 0..bits-1 and qy in bits
 * bits..2*bits-1.  Floating-point results follow the Java single-precision
 * operation order; round-trip direction error is within the quantization
 * step (about 2 / ((1 << bits) - 1) plus float rounding).
 */
/**
 * @brief Packs a unit normal into octahedral coordinates.
 * @param x Normal x component.
 * @param y Normal y component.
 * @param z Normal z component.
 * @param bits Bits per component (2 to 15).
 * @param packed Receives the packed normal.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OctahedralNormalPack(float x, float y, float z, dcpU32 bits, dcpU32 *packed);
/**
 * @brief Unpacks octahedral coordinates into a unit normal.
 * @param packed Packed octahedral normal.
 * @param bits Bits per component (2 to 15).
 * @param normal Receives three normal components.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_OctahedralNormalUnpack(dcpU32 packed, dcpU32 bits, float normal[3]);

DCP_END_EXTERN_C

#endif
