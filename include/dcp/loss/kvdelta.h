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

/**
 * @brief Parameters for key-value cache quantization.
 */
typedef struct DCP_KvCacheHint
{
    dcpSize channels;
    dcpSize outlierLimit;
} DCP_KvCacheHint;

/**
 * @brief Opaque key-value cache quantization result.
 */
typedef struct DCP_KvCacheResult DCP_KvCacheResult;

/**
 * @brief Initializes a key-value cache hint.
 * @param hint Hint to initialize.
 * @param channels Number of value channels.
 * @param outlierLimit Maximum number of outliers per channel.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheHintInit(DCP_KvCacheHint *hint, dcpSize channels, dcpSize outlierLimit);
/**
 * @brief Encodes values with per-channel key-value cache quantization.
 * @param out Receives the encoded result.
 * @param values Input float values.
 * @param count Number of values.
 * @param hint Quantization hint.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheEncode(DCP_KvCacheResult **out, const float *values, dcpSize count,
                             const DCP_KvCacheHint *hint, const DCP_Allocator *allocator);
/**
 * @brief Destroys a key-value cache result.
 * @param result Result to destroy.
 */
void DCP_KvCacheResultDestroy(DCP_KvCacheResult *result);
/**
 * @brief Decodes values from a key-value cache result.
 * @param result Encoded result to decode.
 * @param values Receives decoded values.
 * @param capacity Capacity of the values array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheDecode(const DCP_KvCacheResult *result, float *values, dcpSize capacity);
/**
 * @brief Returns the encoded sequence length.
 * @param result Result to inspect.
 * @param sequenceLength Receives the sequence length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheSequenceLength(const DCP_KvCacheResult *result, dcpSize *sequenceLength);
/**
 * @brief Returns the number of channels in a cache result.
 * @param result Result to inspect.
 * @param channels Receives the channel count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheChannels(const DCP_KvCacheResult *result, dcpSize *channels);
/**
 * @brief Returns the outlier limit of a cache result.
 * @param result Result to inspect.
 * @param outlierLimit Receives the outlier limit.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheOutlierLimit(const DCP_KvCacheResult *result, dcpSize *outlierLimit);
/**
 * @brief Copies the per-channel scales.
 * @param result Result to inspect.
 * @param scales Receives per-channel scales.
 * @param capacity Capacity of the scales array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheChannelScales(const DCP_KvCacheResult *result, float *scales,
                                    dcpSize capacity);
/**
 * @brief Copies the encoded codes.
 * @param result Result to inspect.
 * @param codes Receives the codes.
 * @param capacity Capacity of the codes array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheCodes(const DCP_KvCacheResult *result, dcpI8 *codes, dcpSize capacity);
/**
 * @brief Copies the per-channel outlier counts.
 * @param result Result to inspect.
 * @param counts Receives the outlier counts.
 * @param capacity Capacity of the counts array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheOutlierCounts(const DCP_KvCacheResult *result, dcpSize *counts,
                                    dcpSize capacity);
/**
 * @brief Copies the outlier indices.
 * @param result Result to inspect.
 * @param indices Receives the outlier indices.
 * @param capacity Capacity of the indices array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheOutlierIndices(const DCP_KvCacheResult *result, dcpSize *indices,
                                     dcpSize capacity);
/**
 * @brief Copies the outlier values.
 * @param result Result to inspect.
 * @param values Receives the outlier values.
 * @param capacity Capacity of the values array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_KvCacheOutlierValues(const DCP_KvCacheResult *result, float *values,
                                    dcpSize capacity);

DCP_END_EXTERN_C

#endif
