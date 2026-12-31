#include "dcp/codes/rle.h"

#include "internal/intutil.h"

static DCP_Status dcpRunLengthEmit(DCP_BitOutput *output, dcpU64 symbol, dcpU64 runLength)
{
    DCP_Status status;

    status = DCP_BitOutputWriteBits64(output, 8, symbol);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteBits64(output, 16, runLength);
}

DCP_Status DCP_RunLengthEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    dcpU64 currentSymbol;
    dcpU64 nextSymbol;
    dcpU64 runLength;
    dcpSize remaining;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    status = DCP_BitInputReadBits64(input, 8, &currentSymbol);
    if (status != DCP_OK)
    {
        return status;
    }
    runLength = 1;
    remaining = inputLength - 1;
    while (remaining > 0)
    {
        status = DCP_BitInputReadBits64(input, 8, &nextSymbol);
        if (status != DCP_OK)
        {
            return status;
        }
        remaining--;
        if (nextSymbol == currentSymbol && runLength < 65535)
        {
            runLength++;
        }
        else
        {
            status = dcpRunLengthEmit(output, currentSymbol, runLength);
            if (status != DCP_OK)
            {
                return status;
            }
            currentSymbol = nextSymbol;
            runLength = 1;
        }
    }
    return dcpRunLengthEmit(output, currentSymbol, runLength);
}

DCP_Status DCP_RunLengthDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpU64 symbol;
    dcpU64 runLength;
    dcpU64 index;
    dcpSize produced;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    produced = 0;
    while (produced < outputLength)
    {
        status = DCP_BitInputReadBits64(input, 8, &symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadBits64(input, 16, &runLength);
        if (status != DCP_OK)
        {
            return status;
        }
        if (runLength == 0)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        if (runLength > (dcpU64)(outputLength - produced))
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        for (index = 0; index < runLength; index++)
        {
            status = DCP_BitOutputWriteBits64(output, 8, symbol);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        produced += (dcpSize)runLength;
    }
    return DCP_OK;
}
