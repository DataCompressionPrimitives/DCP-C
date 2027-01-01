/*!
 * @file dcp/spec/loopfil.h
 * @brief Video loop filter.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_LOOPFIL_H
#define DCP_SPEC_LOOPFIL_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Applies a deblocking loop filter to a frame.
 * @param frame Frame samples modified in place.
 * @param width Frame width.
 * @param height Frame height.
 * @param blockSize Transform block side length.
 * @param threshold Deblocking threshold.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LoopFilterDeblock(dcpI32 *frame, dcpI32 width, dcpI32 height, dcpI32 blockSize,
                                 dcpI32 threshold);

DCP_END_EXTERN_C

#endif
