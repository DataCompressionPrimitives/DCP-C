/*!
 * @file dcp/succ/rsel.h
 * @brief Rank/select compressed bit vector.
 * @ingroup dcp_succ
 */

#ifndef DCP_SUCC_RSEL_H
#define DCP_SUCC_RSEL_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_RankSelectBitVector DCP_RankSelectBitVector;

/*!
 * Succinct bit vector with rank (number of 1s before a position) and
 * select (position of the k-th 1 or 0, k is 1-based).  bits entries are
 * 0 or 1.  All positions are in [0, length]; select occurrences must be
 * in [1, cardinality] (ones) or [1, length - cardinality] (zeros).
 *
 * Serialization format (MSB-first through DCP_BitOutput):
 *   8 bits  version = 1
 *   32 bits length
 *   length bits, one per vector bit in index order
 */
DCP_Status DCP_RankSelectBitVectorCreate(DCP_RankSelectBitVector **out, const dcpU8 *bits,
                                         dcpSize length, const DCP_Allocator *allocator);
void DCP_RankSelectBitVectorDestroy(DCP_RankSelectBitVector *vector);
DCP_Status DCP_RankSelectBitVectorWrite(DCP_BitOutput *output,
                                        const DCP_RankSelectBitVector *vector);
DCP_Status DCP_RankSelectBitVectorRead(DCP_RankSelectBitVector **out, DCP_BitInput *input,
                                       const DCP_Allocator *allocator);

dcpSize DCP_RankSelectBitVectorLength(const DCP_RankSelectBitVector *vector);
dcpSize DCP_RankSelectBitVectorCardinality(const DCP_RankSelectBitVector *vector);
DCP_Status DCP_RankSelectBitVectorGet(const DCP_RankSelectBitVector *vector, dcpSize index,
                                      dcpBool *value);
DCP_Status DCP_RankSelectBitVectorRank1(const DCP_RankSelectBitVector *vector, dcpSize position,
                                        dcpSize *rank);
DCP_Status DCP_RankSelectBitVectorRank0(const DCP_RankSelectBitVector *vector, dcpSize position,
                                        dcpSize *rank);
DCP_Status DCP_RankSelectBitVectorSelect1(const DCP_RankSelectBitVector *vector, dcpSize occurrence,
                                          dcpSize *index);
DCP_Status DCP_RankSelectBitVectorSelect0(const DCP_RankSelectBitVector *vector, dcpSize occurrence,
                                          dcpSize *index);

DCP_END_EXTERN_C

#endif
