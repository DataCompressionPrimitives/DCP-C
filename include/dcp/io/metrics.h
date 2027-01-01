/*!
 * @file dcp/io/metrics.h
 * @brief Bit input and output stream read/write counters.
 * @ingroup dcp_io
 */

#ifndef DCP_IO_METRICS_H
#define DCP_IO_METRICS_H

#include "bitin.h"
#include "bitout.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_BitStreamMetrics
{
    dcpU64 bitsRead;
    dcpU64 bytesRead;
    dcpU64 bitsWritten;
    dcpU64 bytesWritten;
    dcpU64 flushes;
} DCP_BitStreamMetrics;

DCP_API DCP_Status DCP_BitInputGetMetrics(const DCP_BitInput *input, DCP_BitStreamMetrics *metrics);
DCP_API DCP_Status DCP_BitOutputGetMetrics(const DCP_BitOutput *output,
                                           DCP_BitStreamMetrics *metrics);

DCP_END_EXTERN_C

#endif
