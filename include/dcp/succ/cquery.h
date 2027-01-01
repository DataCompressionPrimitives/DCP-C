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
/**
 * @brief Counts values in a wavelet tree within an inclusive value range and position range.
 * @param tree Wavelet tree to query.
 * @param lowInclusive Lowest value in the range.
 * @param highInclusive Highest value in the range.
 * @param left Start position of the range.
 * @param right End position of the range (exclusive).
 * @param count Receives the number of matching values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryRangeCount(const DCP_WaveletTree *tree, dcpU32 lowInclusive,
                                         dcpU32 highInclusive, dcpSize left, dcpSize right,
                                         dcpSize *count);
/**
 * @brief Returns the k-th smallest value in a wavelet tree range.
 * @param tree Wavelet tree to query.
 * @param left Start position of the range.
 * @param right End position of the range (exclusive).
 * @param k Zero-based quantile rank.
 * @param value Receives the selected value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryQuantile(const DCP_WaveletTree *tree, dcpSize left, dcpSize right,
                                       dcpSize k, dcpU32 *value);
/**
 * @brief Counts occurrences of a value in a wavelet tree range.
 * @param tree Wavelet tree to query.
 * @param value Value to count.
 * @param left Start position of the range.
 * @param right End position of the range (exclusive).
 * @param count Receives the occurrence count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryEqualityCount(const DCP_WaveletTree *tree, dcpU32 value, dcpSize left,
                                            dcpSize right, dcpSize *count);
/**
 * @brief Collects positions where a wavelet tree range equals a value.
 * @param tree Wavelet tree to query.
 * @param value Value to match.
 * @param positions Receives matching positions.
 * @param capacity Capacity of the positions array.
 * @param count Receives the number of matches.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryEqualityFilter(const DCP_WaveletTree *tree, dcpU32 value,
                                             dcpSize *positions, dcpSize capacity, dcpSize *count);

/**
 * @brief Counts one bits in a rank/select bit vector range.
 * @param vector Bit vector to query.
 * @param left Start position of the range.
 * @param right End position of the range (exclusive).
 * @param count Receives the number of ones.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryRangeCountOnes(const DCP_RankSelectBitVector *vector, dcpSize left,
                                             dcpSize right, dcpSize *count);
/**
 * @brief Counts zero bits in a rank/select bit vector range.
 * @param vector Bit vector to query.
 * @param left Start position of the range.
 * @param right End position of the range (exclusive).
 * @param count Receives the number of zeros.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryRangeCountZeros(const DCP_RankSelectBitVector *vector, dcpSize left,
                                              dcpSize right, dcpSize *count);
/**
 * @brief Collects positions of bits equal to a value.
 * @param vector Bit vector to query.
 * @param bit Bit value to match.
 * @param positions Receives matching positions.
 * @param capacity Capacity of the positions array.
 * @param count Receives the number of matches.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryBitEqualityFilter(const DCP_RankSelectBitVector *vector, dcpBool bit,
                                                dcpSize *positions, dcpSize capacity,
                                                dcpSize *count);

/**
 * @brief Counts bitmap elements in an inclusive value range.
 * @param bitmap Bitmap to query.
 * @param lowInclusive Lowest value in the range.
 * @param highInclusive Highest value in the range.
 * @param count Receives the number of matching elements.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryRangeCountBitmap(const DCP_RoaringBitmap *bitmap, dcpU32 lowInclusive,
                                               dcpU32 highInclusive, dcpSize *count);
/**
 * @brief Returns the k-th smallest value in a roaring bitmap.
 * @param bitmap Bitmap to query.
 * @param k Zero-based quantile rank.
 * @param value Receives the selected value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryQuantileBitmap(const DCP_RoaringBitmap *bitmap, dcpSize k,
                                             dcpU32 *value);
/**
 * @brief Checks whether a roaring bitmap contains a value.
 * @param bitmap Bitmap to query.
 * @param value Value to test.
 * @param contains Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CompressedQueryContainsBitmap(const DCP_RoaringBitmap *bitmap, dcpU32 value,
                                             dcpBool *contains);

DCP_END_EXTERN_C

#endif
