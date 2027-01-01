/*!
 * @file dcp/gfx/morton3d.h
 * @brief 3D Morton code conversion.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_MORTON3D_H
#define DCP_GFX_MORTON3D_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Number of bits per Morton coordinate.
 */
#define DCP_MORTON3D_BITS_PER_COORDINATE 21
/**
 * @brief Largest 21-bit Morton coordinate value.
 */
#define DCP_MORTON3D_MAXIMUM_COORDINATE 2097151

/*!
 * 3D Morton (Z-order) encoding, decoding and stable index sorting for
 * non-negative 21-bit coordinates.  The code uses bits 0..62 and rejects
 * a set sign bit (bit 63), matching the Java reference.
 */
/**
 * @brief Encodes 3D coordinates into a Morton code.
 * @param x X coordinate.
 * @param y Y coordinate.
 * @param z Z coordinate.
 * @param code Receives the Morton code.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Morton3DEncode(dcpI32 x, dcpI32 y, dcpI32 z, dcpU64 *code);
/**
 * @brief Decodes a Morton code into 3D coordinates.
 * @param code Morton code to decode.
 * @param coordinates Receives the three coordinates.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Morton3DDecode(dcpU64 code, dcpI32 coordinates[3]);
/**
 * @brief Computes the Morton sort order of coordinate arrays.
 * @param x Array of x coordinates.
 * @param y Array of y coordinates.
 * @param z Array of z coordinates.
 * @param count Number of points.
 * @param order Receives the sorted indices.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Morton3DSortOrder(const dcpI32 *x, const dcpI32 *y, const dcpI32 *z, dcpSize count,
                                 dcpSize *order, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
