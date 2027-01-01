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

typedef enum DCP_GroupFormat
{
    DCP_GROUP_FORMAT_INT4 = 0,
    DCP_GROUP_FORMAT_INT3 = 1,
    DCP_GROUP_FORMAT_NF4 = 2
} DCP_GroupFormat;

typedef struct DCP_GroupWiseQuantized DCP_GroupWiseQuantized;

DCP_Status DCP_GroupWiseQuantize(DCP_GroupWiseQuantized **out, const float *values, dcpSize count,
                                 dcpSize groupSize, DCP_GroupFormat format, dcpSize outlierLimit,
                                 const DCP_Allocator *allocator);
void DCP_GroupWiseQuantizedDestroy(DCP_GroupWiseQuantized *quantized);
DCP_Status DCP_GroupWiseDequantize(const DCP_GroupWiseQuantized *quantized, float *values,
                                   dcpSize capacity);
DCP_Status DCP_GroupWiseValueCount(const DCP_GroupWiseQuantized *quantized, dcpSize *count);
DCP_Status DCP_GroupWiseGroupSize(const DCP_GroupWiseQuantized *quantized, dcpSize *groupSize);
DCP_Status DCP_GroupWiseFormatGet(const DCP_GroupWiseQuantized *quantized, DCP_GroupFormat *format);
DCP_Status DCP_GroupWiseOutlierLimit(const DCP_GroupWiseQuantized *quantized,
                                     dcpSize *outlierLimit);
DCP_Status DCP_GroupWiseGroupCount(const DCP_GroupWiseQuantized *quantized, dcpSize *groupCount);
DCP_Status DCP_GroupWiseScales(const DCP_GroupWiseQuantized *quantized, float *scales,
                               dcpSize capacity);
DCP_Status DCP_GroupWiseCodes(const DCP_GroupWiseQuantized *quantized, dcpI8 *codes,
                              dcpSize capacity);
DCP_Status DCP_GroupWiseOutlierCounts(const DCP_GroupWiseQuantized *quantized,
                                      dcpSize *outlierCounts, dcpSize capacity);
DCP_Status DCP_GroupWiseOutlierIndices(const DCP_GroupWiseQuantized *quantized,
                                       dcpSize *outlierIndices, dcpSize capacity);
DCP_Status DCP_GroupWiseOutlierValues(const DCP_GroupWiseQuantized *quantized, float *outlierValues,
                                      dcpSize capacity);

DCP_END_EXTERN_C

#endif
