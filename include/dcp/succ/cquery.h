/*!
 * @file dcp/succ/cquery.h
 * @brief Compressed range and point query helpers.
 * @ingroup dcp_succ
 */

#ifndef DCP_SUCC_CQUERY_H
#define DCP_SUCC_CQUERY_H

#include "../types.h"
#include "../status.h"
#include "../codes/roaring.h"
#include "rsel.h"
#include "wave.h"

DCP_BEGIN_EXTERN_C

/*!
 * Stateless query helpers over wavelet trees, rank/select bit vectors
 * and roaring bitmaps.  Output arrays are caller-provided; capacities
 * are element counts and the actual element count is always reported
 * through *count (also when DCP_ERROR_BUFFER_TOO_SMALL is returned).
 */
DCP_Status DCP_CompressedQueryRangeCount(const DCP_WaveletTree *tree, dcpU32 lowInclusive,
                                         dcpU32 highInclusive, dcpSize left, dcpSize right,
                                         dcpSize *count);
DCP_Status DCP_CompressedQueryQuantile(const DCP_WaveletTree *tree, dcpSize left, dcpSize right,
                                       dcpSize k, dcpU32 *value);
DCP_Status DCP_CompressedQueryEqualityCount(const DCP_WaveletTree *tree, dcpU32 value, dcpSize left,
                                            dcpSize right, dcpSize *count);
DCP_Status DCP_CompressedQueryEqualityFilter(const DCP_WaveletTree *tree, dcpU32 value,
                                             dcpSize *positions, dcpSize capacity, dcpSize *count);

DCP_Status DCP_CompressedQueryRangeCountOnes(const DCP_RankSelectBitVector *vector, dcpSize left,
                                             dcpSize right, dcpSize *count);
DCP_Status DCP_CompressedQueryRangeCountZeros(const DCP_RankSelectBitVector *vector, dcpSize left,
                                              dcpSize right, dcpSize *count);
DCP_Status DCP_CompressedQueryBitEqualityFilter(const DCP_RankSelectBitVector *vector, dcpBool bit,
                                                dcpSize *positions, dcpSize capacity,
                                                dcpSize *count);

DCP_Status DCP_CompressedQueryRangeCountBitmap(const DCP_RoaringBitmap *bitmap, dcpU32 lowInclusive,
                                               dcpU32 highInclusive, dcpSize *count);
DCP_Status DCP_CompressedQueryQuantileBitmap(const DCP_RoaringBitmap *bitmap, dcpSize k,
                                             dcpU32 *value);
DCP_Status DCP_CompressedQueryContainsBitmap(const DCP_RoaringBitmap *bitmap, dcpU32 value,
                                             dcpBool *contains);

DCP_END_EXTERN_C

#endif
