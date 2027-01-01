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

#define DCP_MORTON3D_BITS_PER_COORDINATE 21
#define DCP_MORTON3D_MAXIMUM_COORDINATE 2097151

/*!
 * 3D Morton (Z-order) encoding, decoding and stable index sorting for
 * non-negative 21-bit coordinates.  The code uses bits 0..62 and rejects
 * a set sign bit (bit 63), matching the Java reference.
 */
DCP_Status DCP_Morton3DEncode(dcpI32 x, dcpI32 y, dcpI32 z, dcpU64 *code);
DCP_Status DCP_Morton3DDecode(dcpU64 code, dcpI32 coordinates[3]);
DCP_Status DCP_Morton3DSortOrder(const dcpI32 *x, const dcpI32 *y, const dcpI32 *z, dcpSize count,
                                 dcpSize *order, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
