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

typedef struct DCP_BloomFilter DCP_BloomFilter;

DCP_Status DCP_BloomFilterCreate(DCP_BloomFilter **out, dcpSize bitCount, dcpSize hashCount,
                                 const DCP_Allocator *allocator);
void DCP_BloomFilterDestroy(DCP_BloomFilter *filter);
DCP_Status DCP_BloomFilterAdd(DCP_BloomFilter *filter, dcpI64 value);
DCP_Status DCP_BloomFilterMightContain(const DCP_BloomFilter *filter, dcpI64 value,
                                       dcpBool *result);
DCP_Status DCP_BloomFilterWrite(const DCP_BloomFilter *filter, DCP_BitOutput *output);
DCP_Status DCP_BloomFilterRead(DCP_BloomFilter **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator);
DCP_Status DCP_BloomFilterBitCount(const DCP_BloomFilter *filter, dcpSize *bitCount);
DCP_Status DCP_BloomFilterHashCount(const DCP_BloomFilter *filter, dcpSize *hashCount);
DCP_Status DCP_BloomFilterBits(const DCP_BloomFilter *filter, dcpU8 *bits, dcpSize capacity,
                               dcpSize *byteCount);

DCP_END_EXTERN_C

#endif
