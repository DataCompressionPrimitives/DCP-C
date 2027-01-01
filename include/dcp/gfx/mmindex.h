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

/**
 * @brief Opaque motion-matching feature index.
 */
typedef struct DCP_MotionMatchingIndex DCP_MotionMatchingIndex;

/*!
 * Immutable feature index for nearest-neighbour motion-matching queries.
 * Feature rows are copied into one contiguous block; rowCount must be
 * positive, dimensions must be positive, and every value must be finite.
 * FindNearest computes Euclidean distance in double precision and keeps
 * the earliest row on ties, matching the Java reference.  Query length
 * must equal the index dimension.
 */
/**
 * @brief Creates a motion-matching feature index.
 * @param features Array of feature row pointers.
 * @param rowCount Number of feature rows.
 * @param dimensions Number of features per row.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new index.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MotionMatchingIndexCreate(const float *const *features, dcpSize rowCount,
                                         dcpSize dimensions, const DCP_Allocator *allocator,
                                         DCP_MotionMatchingIndex **out);
/**
 * @brief Destroys a motion-matching index.
 * @param index Index to destroy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MotionMatchingIndexDestroy(DCP_MotionMatchingIndex *index);
/**
 * @brief Returns the number of feature rows in an index.
 * @param index Index to inspect.
 */
dcpSize DCP_MotionMatchingIndexSize(const DCP_MotionMatchingIndex *index);
/**
 * @brief Returns the feature dimension of an index.
 * @param index Index to inspect.
 */
dcpSize DCP_MotionMatchingIndexDimensions(const DCP_MotionMatchingIndex *index);
/**
 * @brief Finds the nearest feature row to a query.
 * @param index Index to query.
 * @param query Query feature vector.
 * @param queryLength Number of query components.
 * @param bestIndex Receives the nearest row index.
 * @param bestDistance Receives the Euclidean distance.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MotionMatchingIndexFindNearest(const DCP_MotionMatchingIndex *index,
                                              const float *query, dcpSize queryLength,
                                              dcpSize *bestIndex, double *bestDistance);

DCP_END_EXTERN_C

#endif
