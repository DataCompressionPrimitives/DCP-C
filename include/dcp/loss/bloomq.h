/*!
 * @file dcp/loss/bloomq.h
 * @brief Bloom filter sketch quantization helper.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_BLOOMQ_H
#define DCP_LOSS_BLOOMQ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque Bloom filter sketch.
 */
typedef struct DCP_BloomFilter DCP_BloomFilter;

/**
 * @brief Creates a Bloom filter with the given size and hash count.
 * @param out Receives the new filter.
 * @param bitCount Number of bits in the filter.
 * @param hashCount Number of hash functions.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BloomFilterCreate(DCP_BloomFilter **out, dcpSize bitCount, dcpSize hashCount,
                                 const DCP_Allocator *allocator);
/**
 * @brief Destroys a Bloom filter.
 * @param filter Filter to destroy.
 */
void DCP_BloomFilterDestroy(DCP_BloomFilter *filter);
/**
 * @brief Adds a value to a Bloom filter.
 * @param filter Filter to modify.
 * @param value Value to insert.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BloomFilterAdd(DCP_BloomFilter *filter, dcpI64 value);
/**
 * @brief Tests whether a value may be present in a Bloom filter.
 * @param filter Filter to query.
 * @param value Value to test.
 * @param result Receives DCP_TRUE when the value may be present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BloomFilterMightContain(const DCP_BloomFilter *filter, dcpI64 value,
                                       dcpBool *result);
/**
 * @brief Writes a Bloom filter to a bit output.
 * @param filter Filter to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BloomFilterWrite(const DCP_BloomFilter *filter, DCP_BitOutput *output);
/**
 * @brief Reads a Bloom filter from a bit input.
 * @param out Receives the decoded filter.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BloomFilterRead(DCP_BloomFilter **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator);
/**
 * @brief Returns the bit width of a Bloom filter.
 * @param filter Filter to inspect.
 * @param bitCount Receives the bit count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BloomFilterBitCount(const DCP_BloomFilter *filter, dcpSize *bitCount);
/**
 * @brief Returns the number of hash functions in a Bloom filter.
 * @param filter Filter to inspect.
 * @param hashCount Receives the hash count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BloomFilterHashCount(const DCP_BloomFilter *filter, dcpSize *hashCount);
/**
 * @brief Copies the raw bits of a Bloom filter.
 * @param filter Filter to inspect.
 * @param bits Receives the raw bits as bytes.
 * @param capacity Capacity of the bits buffer in bytes.
 * @param byteCount Receives the number of bytes written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BloomFilterBits(const DCP_BloomFilter *filter, dcpU8 *bits, dcpSize capacity,
                               dcpSize *byteCount);

DCP_END_EXTERN_C

#endif
