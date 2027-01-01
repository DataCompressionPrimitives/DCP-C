/*!
 * @file dcp/spec/intra.h
 * @brief Intra-frame prediction modes.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_INTRA_H
#define DCP_SPEC_INTRA_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

#define DCP_INTRA_MODE_DC 0
#define DCP_INTRA_MODE_PLANAR 1
#define DCP_INTRA_MODE_VERTICAL 2
#define DCP_INTRA_MODE_HORIZONTAL 3
#define DCP_INTRA_MODE_COUNT 4

DCP_Status DCP_IntraPredict(const dcpI32 *frame, dcpI32 width, dcpI32 height, dcpI32 x, dcpI32 y,
                            dcpI32 blockSize, dcpI32 mode, dcpI32 fallback, dcpI32 *prediction);

DCP_END_EXTERN_C

#endif
