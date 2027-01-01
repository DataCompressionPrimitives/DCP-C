/*!
 * @file dcp/succ/wave.h
 * @brief Wavelet tree over non-negative 32-bit integers.
 * @ingroup dcp_succ
 */

#ifndef DCP_SUCC_WAVE_H
#define DCP_SUCC_WAVE_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque wavelet tree over non-negative 32-bit integers.
 */
typedef struct DCP_WaveletTree DCP_WaveletTree;

/*!
 * Wavelet tree over non-negative 32-bit integers with access, rank,
 * range-count and quantile queries.  An empty input is valid (size 0,
 * maxValue 0, no root).
 *
 * Serialization format (MSB-first through DCP_BitOutput):
 *   8 bits  version = 1
 *   32 bits length
 *   32 bits maxValue
 *   if length > 0, one recursively encoded root node:
 *     32 bits low
 *     32 bits high
 *     if low < high:
 *       RankSelectBitVector (its length must equal values routed here)
 *       zero child node if the bit vector contains a zero
 *       one child node if the bit vector contains a one
 * Missing children and range boundaries are validated on read.
 */
/**
 * @brief Builds a wavelet tree from unsigned integers.
 * @param out Receives the new tree.
 * @param values Input unsigned values.
 * @param length Number of values.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_WaveletTreeCreate(DCP_WaveletTree **out, const dcpU32 *values, dcpSize length,
                                 const DCP_Allocator *allocator);
/**
 * @brief Destroys a wavelet tree.
 * @param tree Tree to destroy.
 */
void DCP_WaveletTreeDestroy(DCP_WaveletTree *tree);
/**
 * @brief Writes a wavelet tree to a bit output.
 * @param output Destination bit output.
 * @param tree Tree to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_WaveletTreeWrite(DCP_BitOutput *output, const DCP_WaveletTree *tree);
/**
 * @brief Reads a wavelet tree from a bit input.
 * @param out Receives the decoded tree.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_WaveletTreeRead(DCP_WaveletTree **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator);

/**
 * @brief Returns the number of values in a wavelet tree.
 * @param tree Tree to inspect.
 * @return Number of values in the tree.
 */
dcpSize DCP_WaveletTreeSize(const DCP_WaveletTree *tree);
/**
 * @brief Returns the largest value in a wavelet tree.
 * @param tree Tree to inspect.
 * @return Largest value in the tree.
 */
dcpU32 DCP_WaveletTreeMaxValue(const DCP_WaveletTree *tree);
/**
 * @brief Returns the value at an index.
 * @param tree Tree to query.
 * @param index Zero-based position.
 * @param value Receives the value at index.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_WaveletTreeAccess(const DCP_WaveletTree *tree, dcpSize index, dcpU32 *value);
/**
 * @brief Counts occurrences of a value before a position.
 * @param tree Tree to query.
 * @param value Value to count.
 * @param position End position (exclusive).
 * @param rank Receives the occurrence count before position.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_WaveletTreeRank(const DCP_WaveletTree *tree, dcpU32 value, dcpSize position,
                               dcpSize *rank);
/**
 * @brief Counts a value in a half-open position range.
 * @param tree Tree to query.
 * @param value Value to count.
 * @param left Start position of the range.
 * @param right End position of the range (exclusive).
 * @param count Receives the occurrence count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_WaveletTreeCountValue(const DCP_WaveletTree *tree, dcpU32 value, dcpSize left,
                                     dcpSize right, dcpSize *count);
/**
 * @brief Counts values in an inclusive value range within a position range.
 * @param tree Tree to query.
 * @param lowInclusive Lowest value in the range.
 * @param highInclusive Highest value in the range.
 * @param left Start position of the range.
 * @param right End position of the range (exclusive).
 * @param count Receives the number of matching values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_WaveletTreeRangeCount(const DCP_WaveletTree *tree, dcpU32 lowInclusive,
                                     dcpU32 highInclusive, dcpSize left, dcpSize right,
                                     dcpSize *count);
/**
 * @brief Returns the k-th smallest value in a position range.
 * @param tree Tree to query.
 * @param left Start position of the range.
 * @param right End position of the range (exclusive).
 * @param k Zero-based quantile rank.
 * @param value Receives the selected value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_WaveletTreeQuantile(const DCP_WaveletTree *tree, dcpSize left, dcpSize right,
                                   dcpSize k, dcpU32 *value);

DCP_END_EXTERN_C

#endif
