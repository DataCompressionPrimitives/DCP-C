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

DCP_Status DCP_LoopFilterDeblock(dcpI32 *frame, dcpI32 width, dcpI32 height, dcpI32 blockSize,
                                 dcpI32 threshold);

DCP_END_EXTERN_C

#endif
