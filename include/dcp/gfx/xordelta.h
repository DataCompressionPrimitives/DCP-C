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
/**
 * @brief Computes the XOR delta between two byte snapshots.
 * @param base Base snapshot bytes.
 * @param current Current snapshot bytes.
 * @param length Number of bytes.
 * @param delta Receives the XOR delta.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorRollbackDeltaCompute(const dcpU8 *base, const dcpU8 *current, dcpSize length,
                                       dcpU8 *delta);
/**
 * @brief Applies an XOR delta to a base snapshot.
 * @param base Base snapshot bytes.
 * @param delta XOR delta bytes.
 * @param length Number of bytes.
 * @param output Receives the reconstructed snapshot.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorRollbackDeltaApply(const dcpU8 *base, const dcpU8 *delta, dcpSize length,
                                     dcpU8 *output);

DCP_END_EXTERN_C

#endif
