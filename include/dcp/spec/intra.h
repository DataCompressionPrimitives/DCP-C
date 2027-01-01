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

/**
 * @brief Intra prediction mode using the average of neighboring samples.
 */
#define DCP_INTRA_MODE_DC 0
/**
 * @brief Intra prediction mode using planar interpolation.
 */
#define DCP_INTRA_MODE_PLANAR 1
/**
 * @brief Intra prediction mode copying from above.
 */
#define DCP_INTRA_MODE_VERTICAL 2
/**
 * @brief Intra prediction mode copying from the left.
 */
#define DCP_INTRA_MODE_HORIZONTAL 3
/**
 * @brief Number of intra prediction modes.
 */
#define DCP_INTRA_MODE_COUNT 4

/**
 * @brief Generates an intra-frame prediction block for a mode.
 * @param frame Input frame samples.
 * @param width Frame width.
 * @param height Frame height.
 * @param x Block x origin.
 * @param y Block y origin.
 * @param blockSize Prediction block side length.
 * @param mode Intra prediction mode.
 * @param fallback Fallback sample for unavailable neighbors.
 * @param prediction Receives the predicted block.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IntraPredict(const dcpI32 *frame, dcpI32 width, dcpI32 height, dcpI32 x, dcpI32 y,
                            dcpI32 blockSize, dcpI32 mode, dcpI32 fallback, dcpI32 *prediction);

DCP_END_EXTERN_C

#endif
