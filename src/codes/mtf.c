#include "dcp/codes/mtf.h"

#include "internal/intutil.h"

static void dcpMoveToFrontInitialize(dcpU8 *list)
{
    dcpU32 index;

    for (index = 0; index < 256; index++)
    {
        list[index] = (dcpU8)index;
    }
}

static dcpU32 dcpMoveToFrontFind(const dcpU8 *list, dcpU8 symbol)
{
    dcpU32 index;

    for (index = 0; index < 256; index++)
    {
        if (list[index] == symbol)
        {
            return index;
        }
    }
    return 0;
}

static void dcpMoveToFrontApply(dcpU8 *list, dcpU32 position)
{
    dcpU8 symbol;
    dcpU32 index;

    symbol = list[position];
    for (index = position; index > 0; index--)
    {
        list[index] = list[index - 1];
    }
    list[0] = symbol;
}

DCP_Status DCP_MoveToFrontEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    dcpU8 list[256];
    dcpU64 symbol;
    dcpU32 position;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpMoveToFrontInitialize(list);
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadBits64(input, 8, &symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        position = dcpMoveToFrontFind(list, (dcpU8)symbol);
        status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)position);
        if (status != DCP_OK)
        {
            return status;
        }
        dcpMoveToFrontApply(list, position);
    }
    return DCP_OK;
}

DCP_Status DCP_MoveToFrontDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpU8 list[256];
    dcpU64 position;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpMoveToFrontInitialize(list);
    for (index = 0; index < outputLength; index++)
    {
        status = DCP_BitInputReadBits64(input, 8, &position);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)list[position]);
        if (status != DCP_OK)
        {
            return status;
        }
        dcpMoveToFrontApply(list, (dcpU32)position);
    }
    return DCP_OK;
}
