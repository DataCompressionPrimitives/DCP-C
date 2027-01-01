/*!
 * @file dcp/gfx/xordelta.h
 * @brief XOR delta coding.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_XORDELTA_H
#define DCP_GFX_XORDELTA_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * XOR rollback-state deltas for fixed-size byte snapshots.  Matching the
 * Java reference, null arrays are rejected even when the length is zero.
 * The output/apply destination may alias either input byte-for-byte.
 */
DCP_Status DCP_XorRollbackDeltaCompute(const dcpU8 *base, const dcpU8 *current, dcpSize length,
                                       dcpU8 *delta);
DCP_Status DCP_XorRollbackDeltaApply(const dcpU8 *base, const dcpU8 *delta, dcpSize length,
                                     dcpU8 *output);

DCP_END_EXTERN_C

#endif
