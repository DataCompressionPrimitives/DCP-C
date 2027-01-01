/*!
 * @file dcp/gfx/stquat.h
 * @brief Small-format quaternion packing.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_STQUAT_H
#define DCP_GFX_STQUAT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Number of bits per stored smallest-three quaternion component.
 */
#define DCP_SMALLEST_THREE_COMPONENT_BITS 10

/*!
 * Smallest-three quaternion packing: 2 bits for the largest component
 * index plus three 10-bit quantized components (low 32 bits used).
 * Inputs are normalized and sign-canonicalized so the largest component
 * is non-negative; the omitted component is reconstructed as
 * sqrt(max(0, 1 - sum of squares)).  This mirrors the Java reference.
 */
/**
 * @brief Packs a quaternion using the smallest-three encoding.
 * @param x Quaternion x component.
 * @param y Quaternion y component.
 * @param z Quaternion z component.
 * @param w Quaternion w component.
 * @param packed Receives the packed value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SmallestThreeQuaternionPack(float x, float y, float z, float w, dcpU32 *packed);
/**
 * @brief Unpacks a smallest-three encoded quaternion.
 * @param packed Packed smallest-three value.
 * @param quaternion Receives the four components in x, y, z, w order.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SmallestThreeQuaternionUnpack(dcpU32 packed, float quaternion[4]);

DCP_END_EXTERN_C

#endif
