#include "dcp/codes/for.h"

#include "internal/intutil.h"

#define DCP_FOR_MAX_COUNT ((dcpU64)0x7FFFFFFFU)

static DCP_Status dcpForWriteHeader(DCP_BitOutput *output, dcpSize count, dcpI32 blockSize)
{
    dcpU32 storedBlockSize;
    DCP_Status status;

    if ((dcpU64)count > DCP_FOR_MAX_COUNT)
    {
        return DCP_ERROR_OVERFLOW;
    }
    storedBlockSize = blockSize <= 0 ? (dcpU32)0 : (dcpU32)blockSize;
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)count);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteBits64(output, 32, (dcpU64)storedBlockSize);
}

static DCP_Status dcpForReadHeader(DCP_BitInput *input, dcpSize *count, dcpI32 *blockSize)
{
    dcpU64 rawCount;
    dcpU64 rawBlockSize;
    DCP_Status status;

    status = DCP_BitInputReadBits64(input, 32, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits64(input, 32, &rawBlockSize);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount > DCP_FOR_MAX_COUNT || rawBlockSize > DCP_FOR_MAX_COUNT)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    *count = (dcpSize)rawCount;
    *blockSize = (dcpI32)rawBlockSize;
    return DCP_OK;
}

DCP_Status DCP_ForWriteInts(DCP_BitOutput *output, const dcpI32 *values, dcpSize count,
                            dcpI32 blockSize)
{
    dcpSize actualBlockSize;
    dcpSize start;
    dcpSize length;
    dcpSize index;
    dcpI32 reference;
    dcpI32 maximum;
    dcpI32 value;
    dcpU64 maximumResidual;
    dcpU32 width;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpForWriteHeader(output, count, blockSize);
    if (status != DCP_OK)
    {
        return status;
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    actualBlockSize = blockSize <= 0 ? count : (dcpSize)(dcpU32)blockSize;
    start = 0;
    while (start < count)
    {
        length = count - start;
        if (length > actualBlockSize)
        {
            length = actualBlockSize;
        }
        reference = values[start];
        maximum = reference;
        for (index = 1; index < length; index++)
        {
            value = values[start + index];
            if (value < reference)
            {
                reference = value;
            }
            if (value > maximum)
            {
                maximum = value;
            }
        }
        maximumResidual = (dcpU64)((dcpU32)maximum - (dcpU32)reference);
        width = dcpBitLength64(maximumResidual);
        status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)(dcpU32)reference);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)width);
        if (status != DCP_OK)
        {
            return status;
        }
        for (index = 0; index < length; index++)
        {
            value = values[start + index];
            maximumResidual = (dcpU64)((dcpU32)value - (dcpU32)reference);
            if (width != 0)
            {
                status = DCP_BitOutputWriteBits64(output, width, maximumResidual);
                if (status != DCP_OK)
                {
                    return status;
                }
            }
        }
        start += length;
    }
    return DCP_OK;
}

DCP_Status DCP_ForReadInts(DCP_BitInput *input, dcpI32 *values, dcpSize capacity, dcpSize *count)
{
    dcpSize storedCount;
    dcpI32 blockSize;
    dcpSize actualBlockSize;
    dcpSize start;
    dcpSize length;
    dcpSize index;
    dcpU64 rawReference;
    dcpU64 rawWidth;
    dcpU64 residual;
    dcpU32 referenceBits;
    dcpU32 width;
    DCP_Status status;

    if (input == DCP_NULL || values == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpForReadHeader(input, &storedCount, &blockSize);
    if (status != DCP_OK)
    {
        return status;
    }
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (storedCount == 0)
    {
        *count = 0;
        return DCP_OK;
    }
    actualBlockSize = blockSize <= 0 ? storedCount : (dcpSize)(dcpU32)blockSize;
    start = 0;
    while (start < storedCount)
    {
        length = storedCount - start;
        if (length > actualBlockSize)
        {
            length = actualBlockSize;
        }
        status = DCP_BitInputReadBits64(input, 32, &rawReference);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadBits64(input, 8, &rawWidth);
        if (status != DCP_OK)
        {
            return status;
        }
        if (rawWidth > 32)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        width = (dcpU32)rawWidth;
        referenceBits = (dcpU32)rawReference;
        for (index = 0; index < length; index++)
        {
            if (width == 0)
            {
                residual = 0;
            }
            else
            {
                status = DCP_BitInputReadBits64(input, width, &residual);
                if (status != DCP_OK)
                {
                    return status;
                }
            }
            values[start + index] = (dcpI32)(referenceBits + (dcpU32)residual);
        }
        start += length;
    }
    *count = storedCount;
    return DCP_OK;
}

static DCP_Status dcpForWriteLongBlock(DCP_BitOutput *output, const dcpI64 *values, dcpSize length)
{
    dcpSize index;
    dcpI64 reference;
    dcpI64 maximum;
    dcpI64 value;
    dcpU64 maximumResidual;
    dcpU32 width;
    DCP_Status status;

    reference = values[0];
    maximum = reference;
    for (index = 1; index < length; index++)
    {
        value = values[index];
        if (value < reference)
        {
            reference = value;
        }
        if (value > maximum)
        {
            maximum = value;
        }
    }
    maximumResidual = (dcpU64)maximum - (dcpU64)reference;
    if (maximumResidual > (dcpU64)DCP_I64_MAX)
    {
        return DCP_ERROR_OVERFLOW;
    }
    width = dcpBitLength64(maximumResidual);
    status = DCP_BitOutputWriteBits64(output, 64, (dcpU64)reference);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)width);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        maximumResidual = (dcpU64)values[index] - (dcpU64)reference;
        if (width != 0)
        {
            status = DCP_BitOutputWriteBits64(output, width, maximumResidual);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_ForWriteLongs(DCP_BitOutput *output, const dcpI64 *values, dcpSize count,
                             dcpI32 blockSize)
{
    dcpSize actualBlockSize;
    dcpSize start;
    dcpSize length;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpForWriteHeader(output, count, blockSize);
    if (status != DCP_OK)
    {
        return status;
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    actualBlockSize = blockSize <= 0 ? count : (dcpSize)(dcpU32)blockSize;
    start = 0;
    while (start < count)
    {
        length = count - start;
        if (length > actualBlockSize)
        {
            length = actualBlockSize;
        }
        status = dcpForWriteLongBlock(output, values + start, length);
        if (status != DCP_OK)
        {
            return status;
        }
        start += length;
    }
    return DCP_OK;
}

DCP_Status DCP_ForReadLongs(DCP_BitInput *input, dcpI64 *values, dcpSize capacity, dcpSize *count)
{
    dcpSize storedCount;
    dcpI32 blockSize;
    dcpSize actualBlockSize;
    dcpSize start;
    dcpSize length;
    dcpSize index;
    dcpU64 rawReference;
    dcpU64 rawWidth;
    dcpU64 residual;
    dcpU64 referenceBits;
    dcpU32 width;
    DCP_Status status;

    if (input == DCP_NULL || values == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpForReadHeader(input, &storedCount, &blockSize);
    if (status != DCP_OK)
    {
        return status;
    }
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (storedCount == 0)
    {
        *count = 0;
        return DCP_OK;
    }
    actualBlockSize = blockSize <= 0 ? storedCount : (dcpSize)(dcpU32)blockSize;
    start = 0;
    while (start < storedCount)
    {
        length = storedCount - start;
        if (length > actualBlockSize)
        {
            length = actualBlockSize;
        }
        status = DCP_BitInputReadBits64(input, 64, &rawReference);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadBits64(input, 8, &rawWidth);
        if (status != DCP_OK)
        {
            return status;
        }
        if (rawWidth > 63)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        width = (dcpU32)rawWidth;
        referenceBits = rawReference;
        for (index = 0; index < length; index++)
        {
            if (width == 0)
            {
                residual = 0;
            }
            else
            {
                status = DCP_BitInputReadBits64(input, width, &residual);
                if (status != DCP_OK)
                {
                    return status;
                }
            }
            values[start + index] = (dcpI64)(referenceBits + residual);
        }
        start += length;
    }
    *count = storedCount;
    return DCP_OK;
}
