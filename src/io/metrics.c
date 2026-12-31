#include "dcp/io/metrics.h"

#include "../internal/bit_io_internal.h"

DCP_Status DCP_BitInputGetMetrics(const DCP_BitInput *input, DCP_BitStreamMetrics *metrics)
{
    if (input == DCP_NULL || metrics == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    metrics->bitsRead = input->bitsRead;
    metrics->bytesRead = input->bytesRead;
    metrics->bitsWritten = 0;
    metrics->bytesWritten = 0;
    metrics->flushes = 0;
    return DCP_OK;
}

DCP_Status DCP_BitOutputGetMetrics(const DCP_BitOutput *output, DCP_BitStreamMetrics *metrics)
{
    if (output == DCP_NULL || metrics == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    metrics->bitsRead = 0;
    metrics->bytesRead = 0;
    metrics->bitsWritten = output->bitsWritten;
    metrics->bytesWritten = output->bytesWritten;
    metrics->flushes = output->flushes;
    return DCP_OK;
}
