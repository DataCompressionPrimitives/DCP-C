#include "dcp/codes/snappy.h"

#include "dcp/alloc.h"
#include "internal/lz77.h"

#define DCP_SNAPPY_MAX_LENGTH ((dcpU64)2147483647)
#define DCP_SNAPPY_WINDOW_SIZE 65536u
#define DCP_SNAPPY_WINDOW_MASK 65535u
#define DCP_SNAPPY_MAX_DISTANCE 65535u
#define DCP_SNAPPY_MIN_MATCH 4u
#define DCP_SNAPPY_MAX_MATCH 256u
#define DCP_SNAPPY_CHAIN_LIMIT 64u

static DCP_Status dcpSnappyWriteVarint(DCP_BitOutput *output, dcpSize value)
{
    dcpU32 remaining;
    DCP_Status status;

    remaining = (dcpU32)value;
    while ((remaining & ~(dcpU32)0x7Fu) != 0u)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)((remaining & 0x7Fu) | 0x80u));
        if (status != DCP_OK)
        {
            return status;
        }
        remaining >>= 7;
    }
    return DCP_BitOutputWriteByte(output, (dcpU8)remaining);
}

static DCP_Status dcpSnappyReadVarint(DCP_BitInput *input, dcpU64 *value)
{
    dcpU64 result;
    dcpU8 current;
    dcpU32 shift;
    dcpU32 index;
    DCP_Status status;

    result = 0;
    shift = 0;
    for (index = 0; index < 10u; index++)
    {
        status = DCP_BitInputReadByte(input, &current);
        if (status != DCP_OK)
        {
            return status;
        }
        result |= ((dcpU64)(current & 0x7Fu)) << shift;
        if ((current & 0x80u) == 0u)
        {
            *value = result;
            return DCP_OK;
        }
        shift += 7u;
        if (shift > 35u)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    return DCP_ERROR_MALFORMED_INPUT;
}

static DCP_Status dcpSnappyEmitLiteral(DCP_BitOutput *output, const dcpU8 *input, dcpSize start,
                                       dcpSize length)
{
    dcpSize lengthMinusOne;
    dcpU32 lengthBytes;
    dcpU32 byteIter;
    DCP_Status status;

    if (length == 0)
    {
        return DCP_OK;
    }
    lengthMinusOne = length - 1;
    if (lengthMinusOne < 60)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)((lengthMinusOne << 2) & 0xFFu));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    else
    {
        if (lengthMinusOne <= 0xFFu)
        {
            lengthBytes = 1u;
        }
        else if (lengthMinusOne <= 0xFFFFu)
        {
            lengthBytes = 2u;
        }
        else if (lengthMinusOne <= 0xFFFFFFu)
        {
            lengthBytes = 3u;
        }
        else
        {
            lengthBytes = 4u;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)((59u + lengthBytes) << 2));
        if (status != DCP_OK)
        {
            return status;
        }
        for (byteIter = 0; byteIter < lengthBytes; byteIter++)
        {
            status = DCP_BitOutputWriteByte(output,
                                            (dcpU8)((lengthMinusOne >> (8u * byteIter)) & 0xFFu));
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_BitOutputWriteBytes(output, input + start, length);
}

static DCP_Status dcpSnappyEmitCopy(DCP_BitOutput *output, dcpSize offset, dcpSize length)
{
    dcpSize chunkLength;
    DCP_Status status;

    while (length > 0)
    {
        chunkLength = length > 64 ? 64 : length;
        status = DCP_BitOutputWriteByte(output, (dcpU8)(((chunkLength - 1) << 2) | 2));
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)(offset & 0xFFu));
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)((offset >> 8) & 0xFFu));
        if (status != DCP_OK)
        {
            return status;
        }
        length -= chunkLength;
    }
    return DCP_OK;
}

DCP_Status DCP_SnappyEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    const DCP_Allocator *allocator;
    DCP_Lz77Finder finder;
    dcpU8 *source;
    dcpSize position;
    dcpSize literalStart;
    dcpSize matchLength;
    dcpSize matchDistance;
    dcpSize offset;
    dcpBool found;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_SNAPPY_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpSnappyWriteVarint(output, inputLength);
    if (status != DCP_OK)
    {
        return status;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    allocator = DCP_DefaultAllocator();
    source = (dcpU8 *)DCP_AllocatorAllocate(allocator, inputLength);
    if (source == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBytes(input, source, inputLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    status = dcpLz77Init(&finder, source, inputLength, (dcpSize)DCP_SNAPPY_MAX_DISTANCE,
                         (dcpSize)DCP_SNAPPY_MIN_MATCH, (dcpSize)DCP_SNAPPY_MAX_MATCH,
                         DCP_SNAPPY_CHAIN_LIMIT, allocator);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    position = 0;
    literalStart = 0;
    status = DCP_OK;
    while (position < inputLength)
    {
        found = dcpLz77FindLongest(&finder, position, &matchLength, &matchDistance);
        dcpLz77Insert(&finder, position);
        if (found)
        {
            status = dcpSnappyEmitLiteral(output, source, literalStart, position - literalStart);
            if (status == DCP_OK)
            {
                status = dcpSnappyEmitCopy(output, matchDistance, matchLength);
            }
            if (status != DCP_OK)
            {
                break;
            }
            for (offset = 1; offset < matchLength; offset++)
            {
                dcpLz77Insert(&finder, position + offset);
            }
            position += matchLength;
            literalStart = position;
        }
        else
        {
            position++;
        }
    }
    if (status == DCP_OK)
    {
        status = dcpSnappyEmitLiteral(output, source, literalStart, inputLength - literalStart);
    }
    dcpLz77Release(&finder);
    DCP_AllocatorDeallocate(allocator, source);
    return status;
}

DCP_Status DCP_SnappyDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    const DCP_Allocator *allocator;
    dcpU8 *window;
    dcpU64 uncompressedLength;
    dcpU64 outputPosition;
    dcpU64 literalLength;
    dcpU64 offset;
    dcpU64 value;
    dcpU64 length;
    dcpU8 tag;
    dcpU8 current;
    dcpU8 byteValue;
    dcpU32 type;
    dcpU32 code;
    dcpU32 lengthBytes;
    dcpU32 byteIter;
    dcpU32 index;
    dcpSize windowIndex;
    DCP_Status status;

    (void)outputLength;
    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpSnappyReadVarint(input, &uncompressedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    if (uncompressedLength > 2147483647u)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (uncompressedLength == 0u)
    {
        return DCP_OK;
    }
    allocator = DCP_DefaultAllocator();
    window = (dcpU8 *)DCP_AllocatorAllocate(allocator, (dcpSize)DCP_SNAPPY_WINDOW_SIZE);
    if (window == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < DCP_SNAPPY_WINDOW_SIZE; index++)
    {
        window[index] = 0;
    }
    outputPosition = 0;
    status = DCP_OK;
    while (outputPosition < uncompressedLength)
    {
        status = DCP_BitInputReadByte(input, &tag);
        if (status != DCP_OK)
        {
            break;
        }
        type = (dcpU32)(tag & 3u);
        if (type == 0u)
        {
            code = (dcpU32)(tag >> 2);
            if (code < 60u)
            {
                literalLength = (dcpU64)code + 1u;
            }
            else
            {
                lengthBytes = code - 59u;
                value = 0;
                for (byteIter = 0; byteIter < lengthBytes; byteIter++)
                {
                    status = DCP_BitInputReadByte(input, &current);
                    if (status != DCP_OK)
                    {
                        break;
                    }
                    value |= ((dcpU64)current) << (8u * byteIter);
                }
                if (status != DCP_OK)
                {
                    break;
                }
                literalLength = value + 1u;
            }
            if (literalLength > uncompressedLength - outputPosition)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            for (value = 0; value < literalLength; value++)
            {
                status = DCP_BitInputReadByte(input, &byteValue);
                if (status != DCP_OK)
                {
                    break;
                }
                status = DCP_BitOutputWriteByte(output, byteValue);
                if (status != DCP_OK)
                {
                    break;
                }
                windowIndex = (dcpSize)(outputPosition & (dcpU64)DCP_SNAPPY_WINDOW_MASK);
                window[windowIndex] = byteValue;
                outputPosition++;
            }
            if (status != DCP_OK)
            {
                break;
            }
        }
        else
        {
            if (type == 1u)
            {
                length = (dcpU64)(4u + ((tag >> 2) & 7u));
                status = DCP_BitInputReadByte(input, &current);
                if (status != DCP_OK)
                {
                    break;
                }
                offset = (((dcpU64)((tag >> 5) & 7u)) << 8) | (dcpU64)current;
            }
            else if (type == 2u)
            {
                length = (dcpU64)(1u + (tag >> 2));
                status = DCP_BitInputReadByte(input, &current);
                if (status != DCP_OK)
                {
                    break;
                }
                offset = (dcpU64)current;
                status = DCP_BitInputReadByte(input, &current);
                if (status != DCP_OK)
                {
                    break;
                }
                offset |= ((dcpU64)current) << 8;
            }
            else
            {
                length = (dcpU64)(1u + (tag >> 2));
                offset = 0;
                for (byteIter = 0; byteIter < 4u; byteIter++)
                {
                    status = DCP_BitInputReadByte(input, &current);
                    if (status != DCP_OK)
                    {
                        break;
                    }
                    offset |= ((dcpU64)current) << (8u * byteIter);
                }
                if (status != DCP_OK)
                {
                    break;
                }
            }
            if (offset < 1u || offset > outputPosition || offset > (dcpU64)DCP_SNAPPY_WINDOW_SIZE)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            if (length > uncompressedLength - outputPosition)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            for (value = 0; value < length; value++)
            {
                windowIndex = (dcpSize)((outputPosition - offset) & (dcpU64)DCP_SNAPPY_WINDOW_MASK);
                byteValue = window[windowIndex];
                status = DCP_BitOutputWriteByte(output, byteValue);
                if (status != DCP_OK)
                {
                    break;
                }
                windowIndex = (dcpSize)(outputPosition & (dcpU64)DCP_SNAPPY_WINDOW_MASK);
                window[windowIndex] = byteValue;
                outputPosition++;
            }
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, window);
    return status;
}
