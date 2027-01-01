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

/**
 * @brief Opaque succinct bit vector with rank and select queries.
 */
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
/**
 * @brief Creates a rank/select bit vector from bits.
 * @param out Receives the new bit vector.
 * @param bits Array of 0/1 bit values.
 * @param length Number of bits.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RankSelectBitVectorCreate(DCP_RankSelectBitVector **out, const dcpU8 *bits,
                                         dcpSize length, const DCP_Allocator *allocator);
/**
 * @brief Destroys a rank/select bit vector.
 * @param vector Bit vector to destroy.
 */
void DCP_RankSelectBitVectorDestroy(DCP_RankSelectBitVector *vector);
/**
 * @brief Writes a rank/select bit vector to a bit output.
 * @param output Destination bit output.
 * @param vector Bit vector to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RankSelectBitVectorWrite(DCP_BitOutput *output,
                                        const DCP_RankSelectBitVector *vector);
/**
 * @brief Reads a rank/select bit vector from a bit input.
 * @param out Receives the decoded vector.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RankSelectBitVectorRead(DCP_RankSelectBitVector **out, DCP_BitInput *input,
                                       const DCP_Allocator *allocator);

/**
 * @brief Returns the number of bits in a bit vector.
 * @param vector Bit vector to inspect.
 * @return Number of bits in the vector.
 */
dcpSize DCP_RankSelectBitVectorLength(const DCP_RankSelectBitVector *vector);
/**
 * @brief Returns the number of one bits in a bit vector.
 * @param vector Bit vector to inspect.
 * @return Number of one bits in the vector.
 */
dcpSize DCP_RankSelectBitVectorCardinality(const DCP_RankSelectBitVector *vector);
/**
 * @brief Returns the bit at an index.
 * @param vector Bit vector to query.
 * @param index Zero-based bit index.
 * @param value Receives the bit value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RankSelectBitVectorGet(const DCP_RankSelectBitVector *vector, dcpSize index,
                                      dcpBool *value);
/**
 * @brief Counts one bits before a position.
 * @param vector Bit vector to query.
 * @param position Position in [0, length].
 * @param rank Receives the number of ones before position.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RankSelectBitVectorRank1(const DCP_RankSelectBitVector *vector, dcpSize position,
                                        dcpSize *rank);
/**
 * @brief Counts zero bits before a position.
 * @param vector Bit vector to query.
 * @param position Position in [0, length].
 * @param rank Receives the number of zeros before position.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RankSelectBitVectorRank0(const DCP_RankSelectBitVector *vector, dcpSize position,
                                        dcpSize *rank);
/**
 * @brief Returns the position of the occurrence-th one bit.
 * @param vector Bit vector to query.
 * @param occurrence One-based occurrence of a one bit.
 * @param index Receives the bit position.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RankSelectBitVectorSelect1(const DCP_RankSelectBitVector *vector, dcpSize occurrence,
                                          dcpSize *index);
/**
 * @brief Returns the position of the occurrence-th zero bit.
 * @param vector Bit vector to query.
 * @param occurrence One-based occurrence of a zero bit.
 * @param index Receives the bit position.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RankSelectBitVectorSelect0(const DCP_RankSelectBitVector *vector, dcpSize occurrence,
                                          dcpSize *index);

DCP_END_EXTERN_C

#endif
