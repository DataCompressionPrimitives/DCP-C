#include "dcp/codes/sdelta.h"

#include "internal/intutil.h"

DCP_Status DCP_StreamDeltaEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    dcpU64 current;
    dcpU64 previous;
    dcpU64 difference;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    previous = 0;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadBits64(input, 8, &current);
        if (status != DCP_OK)
        {
            return status;
        }
        difference = (current - previous) & 0xFF;
        status = DCP_BitOutputWriteBits64(output, 8, difference);
        if (status != DCP_OK)
        {
            return status;
        }
        previous = current;
    }
    return DCP_OK;
}

DCP_Status DCP_StreamDeltaDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpU64 current;
    dcpU64 previous;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    previous = 0;
    for (index = 0; index < outputLength; index++)
    {
        status = DCP_BitInputReadBits64(input, 8, &current);
        if (status != DCP_OK)
        {
            return status;
        }
        previous = (previous + current) & 0xFF;
        status = DCP_BitOutputWriteBits64(output, 8, previous);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
