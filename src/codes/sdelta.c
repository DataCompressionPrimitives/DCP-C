#include "dcp/codes/sdelta.h"

#include "internal/intutil.h"

DCP_Status DCP_StreamDeltaEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    dcpU8 current;
    dcpU8 previous;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    previous = 0;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &current);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)(current - previous));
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
    dcpU8 current;
    dcpU8 previous;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    previous = 0;
    for (index = 0; index < outputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &current);
        if (status != DCP_OK)
        {
            return status;
        }
        previous = (dcpU8)(previous + current);
        status = DCP_BitOutputWriteByte(output, previous);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
