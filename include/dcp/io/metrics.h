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

/**
 * @brief Read and write counters for a bit stream.
 */
typedef struct DCP_BitStreamMetrics
{
    dcpU64 bitsRead;
    dcpU64 bytesRead;
    dcpU64 bitsWritten;
    dcpU64 bytesWritten;
    dcpU64 flushes;
} DCP_BitStreamMetrics;

/**
 * @brief Reads the read/write counters for a bit input.
 * @param input Source bit input.
 * @param metrics Receives the stream counters.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitInputGetMetrics(const DCP_BitInput *input, DCP_BitStreamMetrics *metrics);
/**
 * @brief Reads the read/write counters for a bit output.
 * @param output Destination bit output.
 * @param metrics Receives the stream counters.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitOutputGetMetrics(const DCP_BitOutput *output,
                                           DCP_BitStreamMetrics *metrics);

DCP_END_EXTERN_C

#endif
