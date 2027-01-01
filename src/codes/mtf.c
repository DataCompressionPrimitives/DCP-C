#include "dcp/codes/mtf.h"

#include "dcp/util/mtfutil.h"

DCP_Status DCP_MoveToFrontEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    dcpU8 list[256];
    dcpU8 positions[256];
    dcpU8 symbol;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_MtfReset(list, positions);
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteByte(output, DCP_MtfEncodeSymbol(list, positions, symbol));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_MoveToFrontDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpU8 list[256];
    dcpU8 position;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_MtfReset(list, DCP_NULL);
    for (index = 0; index < outputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &position);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteByte(output, DCP_MtfDecodeSymbol(list, position));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
