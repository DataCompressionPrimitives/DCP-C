/*!
 * @file dcp/loss/groupq.h
 * @brief Group-wise quantization.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_GROUPQ_H
#define DCP_LOSS_GROUPQ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Quantization format for group-wise quantization.
 */
typedef enum DCP_GroupFormat
{
    DCP_GROUP_FORMAT_INT4 = 0,
    DCP_GROUP_FORMAT_INT3 = 1,
    DCP_GROUP_FORMAT_NF4 = 2
} DCP_GroupFormat;

/**
 * @brief Opaque group-wise quantized data.
 */
typedef struct DCP_GroupWiseQuantized DCP_GroupWiseQuantized;

/**
 * @brief Quantizes values in groups with the selected format.
 * @param out Receives the quantized result.
 * @param values Input float values.
 * @param count Number of values.
 * @param groupSize Number of values per group.
 * @param format Quantization format.
 * @param outlierLimit Maximum number of outliers per group.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseQuantize(DCP_GroupWiseQuantized **out, const float *values, dcpSize count,
                                 dcpSize groupSize, DCP_GroupFormat format, dcpSize outlierLimit,
                                 const DCP_Allocator *allocator);
/**
 * @brief Destroys group-wise quantized data.
 * @param quantized Quantized data to destroy.
 */
void DCP_GroupWiseQuantizedDestroy(DCP_GroupWiseQuantized *quantized);
/**
 * @brief Dequantizes group-wise quantized values.
 * @param quantized Quantized data to decode.
 * @param values Receives dequantized values.
 * @param capacity Capacity of the values array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseDequantize(const DCP_GroupWiseQuantized *quantized, float *values,
                                   dcpSize capacity);
/**
 * @brief Returns the number of values in quantized data.
 * @param quantized Quantized data to inspect.
 * @param count Receives the value count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseValueCount(const DCP_GroupWiseQuantized *quantized, dcpSize *count);
/**
 * @brief Returns the group size used for quantization.
 * @param quantized Quantized data to inspect.
 * @param groupSize Receives the group size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseGroupSize(const DCP_GroupWiseQuantized *quantized, dcpSize *groupSize);
/**
 * @brief Returns the quantization format used.
 * @param quantized Quantized data to inspect.
 * @param format Receives the format.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseFormatGet(const DCP_GroupWiseQuantized *quantized, DCP_GroupFormat *format);
/**
 * @brief Returns the outlier limit used.
 * @param quantized Quantized data to inspect.
 * @param outlierLimit Receives the outlier limit.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseOutlierLimit(const DCP_GroupWiseQuantized *quantized,
                                     dcpSize *outlierLimit);
/**
 * @brief Returns the number of quantization groups.
 * @param quantized Quantized data to inspect.
 * @param groupCount Receives the group count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseGroupCount(const DCP_GroupWiseQuantized *quantized, dcpSize *groupCount);
/**
 * @brief Copies the per-group scales.
 * @param quantized Quantized data to inspect.
 * @param scales Receives the scales.
 * @param capacity Capacity of the scales array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseScales(const DCP_GroupWiseQuantized *quantized, float *scales,
                               dcpSize capacity);
/**
 * @brief Copies the per-value quantization codes.
 * @param quantized Quantized data to inspect.
 * @param codes Receives the codes.
 * @param capacity Capacity of the codes array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseCodes(const DCP_GroupWiseQuantized *quantized, dcpI8 *codes,
                              dcpSize capacity);
/**
 * @brief Copies the per-group outlier counts.
 * @param quantized Quantized data to inspect.
 * @param outlierCounts Receives the per-group outlier counts.
 * @param capacity Capacity of the outlierCounts array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseOutlierCounts(const DCP_GroupWiseQuantized *quantized,
                                      dcpSize *outlierCounts, dcpSize capacity);
/**
 * @brief Copies the outlier indices.
 * @param quantized Quantized data to inspect.
 * @param outlierIndices Receives the outlier indices.
 * @param capacity Capacity of the outlierIndices array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseOutlierIndices(const DCP_GroupWiseQuantized *quantized,
                                       dcpSize *outlierIndices, dcpSize capacity);
/**
 * @brief Copies the outlier values.
 * @param quantized Quantized data to inspect.
 * @param outlierValues Receives the outlier values.
 * @param capacity Capacity of the outlierValues array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GroupWiseOutlierValues(const DCP_GroupWiseQuantized *quantized, float *outlierValues,
                                      dcpSize capacity);

DCP_END_EXTERN_C

#endif
