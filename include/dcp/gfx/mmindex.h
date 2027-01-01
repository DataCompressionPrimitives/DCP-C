/*!
 * @file dcp/gfx/mmindex.h
 * @brief Meshlet and multiresolution index helpers.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_MMINDEX_H
#define DCP_GFX_MMINDEX_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_MotionMatchingIndex DCP_MotionMatchingIndex;

/*!
 * Immutable feature index for nearest-neighbour motion-matching queries.
 * Feature rows are copied into one contiguous block; rowCount must be
 * positive, dimensions must be positive, and every value must be finite.
 * FindNearest computes Euclidean distance in double precision and keeps
 * the earliest row on ties, matching the Java reference.  Query length
 * must equal the index dimension.
 */
DCP_Status DCP_MotionMatchingIndexCreate(const float *const *features, dcpSize rowCount,
                                         dcpSize dimensions, const DCP_Allocator *allocator,
                                         DCP_MotionMatchingIndex **out);
DCP_Status DCP_MotionMatchingIndexDestroy(DCP_MotionMatchingIndex *index);
dcpSize DCP_MotionMatchingIndexSize(const DCP_MotionMatchingIndex *index);
dcpSize DCP_MotionMatchingIndexDimensions(const DCP_MotionMatchingIndex *index);
DCP_Status DCP_MotionMatchingIndexFindNearest(const DCP_MotionMatchingIndex *index,
                                              const float *query, dcpSize queryLength,
                                              dcpSize *bestIndex, double *bestDistance);

DCP_END_EXTERN_C

#endif
