/*!
 * @file dcp/loss/kvdelta.h
 * @brief Key-value delta coding.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_KVDELTA_H
#define DCP_LOSS_KVDELTA_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_KvCacheHint
{
    dcpSize channels;
    dcpSize outlierLimit;
} DCP_KvCacheHint;

typedef struct DCP_KvCacheResult DCP_KvCacheResult;

DCP_Status DCP_KvCacheHintInit(DCP_KvCacheHint *hint, dcpSize channels, dcpSize outlierLimit);
DCP_Status DCP_KvCacheEncode(DCP_KvCacheResult **out, const float *values, dcpSize count,
                             const DCP_KvCacheHint *hint, const DCP_Allocator *allocator);
void DCP_KvCacheResultDestroy(DCP_KvCacheResult *result);
DCP_Status DCP_KvCacheDecode(const DCP_KvCacheResult *result, float *values, dcpSize capacity);
DCP_Status DCP_KvCacheSequenceLength(const DCP_KvCacheResult *result, dcpSize *sequenceLength);
DCP_Status DCP_KvCacheChannels(const DCP_KvCacheResult *result, dcpSize *channels);
DCP_Status DCP_KvCacheOutlierLimit(const DCP_KvCacheResult *result, dcpSize *outlierLimit);
DCP_Status DCP_KvCacheChannelScales(const DCP_KvCacheResult *result, float *scales,
                                    dcpSize capacity);
DCP_Status DCP_KvCacheCodes(const DCP_KvCacheResult *result, dcpI8 *codes, dcpSize capacity);
DCP_Status DCP_KvCacheOutlierCounts(const DCP_KvCacheResult *result, dcpSize *counts,
                                    dcpSize capacity);
DCP_Status DCP_KvCacheOutlierIndices(const DCP_KvCacheResult *result, dcpSize *indices,
                                     dcpSize capacity);
DCP_Status DCP_KvCacheOutlierValues(const DCP_KvCacheResult *result, float *values,
                                    dcpSize capacity);

DCP_END_EXTERN_C

#endif
