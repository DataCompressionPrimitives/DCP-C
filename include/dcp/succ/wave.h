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
DCP_Status DCP_WaveletTreeCreate(DCP_WaveletTree **out, const dcpU32 *values, dcpSize length,
                                 const DCP_Allocator *allocator);
void DCP_WaveletTreeDestroy(DCP_WaveletTree *tree);
DCP_Status DCP_WaveletTreeWrite(DCP_BitOutput *output, const DCP_WaveletTree *tree);
DCP_Status DCP_WaveletTreeRead(DCP_WaveletTree **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator);

dcpSize DCP_WaveletTreeSize(const DCP_WaveletTree *tree);
dcpU32 DCP_WaveletTreeMaxValue(const DCP_WaveletTree *tree);
DCP_Status DCP_WaveletTreeAccess(const DCP_WaveletTree *tree, dcpSize index, dcpU32 *value);
DCP_Status DCP_WaveletTreeRank(const DCP_WaveletTree *tree, dcpU32 value, dcpSize position,
                               dcpSize *rank);
DCP_Status DCP_WaveletTreeCountValue(const DCP_WaveletTree *tree, dcpU32 value, dcpSize left,
                                     dcpSize right, dcpSize *count);
DCP_Status DCP_WaveletTreeRangeCount(const DCP_WaveletTree *tree, dcpU32 lowInclusive,
                                     dcpU32 highInclusive, dcpSize left, dcpSize right,
                                     dcpSize *count);
DCP_Status DCP_WaveletTreeQuantile(const DCP_WaveletTree *tree, dcpSize left, dcpSize right,
                                   dcpSize k, dcpU32 *value);

DCP_END_EXTERN_C

#endif
