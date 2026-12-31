#include "dcp/codes/brotli.h"

#include "dcp/alloc.h"
#include "internal/lz77.h"

#define DCP_BROTLI_MAX_LENGTH ((dcpU64)2147483647)
#define DCP_BROTLI_WINDOW_BITS 16u
#define DCP_BROTLI_WINDOW_SIZE 65536u
#define DCP_BROTLI_WINDOW_MASK 65535u
#define DCP_BROTLI_MAX_DISTANCE 65535u
#define DCP_BROTLI_MIN_MATCH 3u
#define DCP_BROTLI_MATCH_LENGTH_BITS 8u
#define DCP_BROTLI_MAX_MATCH 258u
#define DCP_BROTLI_CHAIN_LIMIT 64u

DCP_Status DCP_BrotliEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    const DCP_Allocator *allocator;
    DCP_Lz77Finder finder;
    dcpU8 *source;
    dcpSize position;
    dcpSize matchLength;
    dcpSize matchDistance;
    dcpSize offset;
    dcpBool found;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_BROTLI_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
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
    status = dcpLz77Init(&finder, source, inputLength, (dcpSize)DCP_BROTLI_MAX_DISTANCE,
                         (dcpSize)DCP_BROTLI_MIN_MATCH, (dcpSize)DCP_BROTLI_MAX_MATCH,
                         DCP_BROTLI_CHAIN_LIMIT, allocator);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    position = 0;
    status = DCP_OK;
    while (position < inputLength)
    {
        found = dcpLz77FindLongest(&finder, position, &matchLength, &matchDistance);
        if (found)
        {
            status = DCP_BitOutputWriteBit(output, 1);
            if (status == DCP_OK)
            {
                status =
                    DCP_BitOutputWriteBits64(output, DCP_BROTLI_WINDOW_BITS, (dcpU64)matchDistance);
            }
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteBits64(output, DCP_BROTLI_MATCH_LENGTH_BITS,
                                                  (dcpU64)(matchLength - DCP_BROTLI_MIN_MATCH));
            }
            if (status != DCP_OK)
            {
                break;
            }
            for (offset = 0; offset < matchLength; offset++)
            {
                dcpLz77Insert(&finder, position + offset);
            }
            position += matchLength;
        }
        else
        {
            status = DCP_BitOutputWriteBit(output, 0);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteBits64(output, 8u, (dcpU64)source[position]);
            }
            if (status != DCP_OK)
            {
                break;
            }
            dcpLz77Insert(&finder, position);
            position++;
        }
    }
    dcpLz77Release(&finder);
    DCP_AllocatorDeallocate(allocator, source);
    return status;
}

DCP_Status DCP_BrotliDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    const DCP_Allocator *allocator;
    dcpU8 *window;
    dcpU64 outputPosition;
    dcpU64 distance;
    dcpU64 matchCode;
    dcpU64 matchLength;
    dcpU64 value;
    dcpU64 mask;
    dcpU64 isMatch;
    dcpSize index;
    dcpSize sourceIndex;
    dcpSize targetIndex;
    dcpU8 byteValue;
    dcpU8 bitValue;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    allocator = DCP_DefaultAllocator();
    window = (dcpU8 *)DCP_AllocatorAllocate(allocator, (dcpSize)DCP_BROTLI_WINDOW_SIZE);
    if (window == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < DCP_BROTLI_WINDOW_SIZE; index++)
    {
        window[index] = 0;
    }
    outputPosition = 0;
    status = DCP_OK;
    while (outputPosition < (dcpU64)outputLength && status == DCP_OK)
    {
        status = DCP_BitInputReadBit(input, &bitValue);
        if (status != DCP_OK)
        {
            break;
        }
        isMatch = (dcpU64)bitValue;
        if (isMatch == 0u)
        {
            status = DCP_BitInputReadBits64(input, 8u, &value);
            if (status != DCP_OK)
            {
                break;
            }
            byteValue = (dcpU8)value;
            targetIndex = (dcpSize)(outputPosition & (dcpU64)DCP_BROTLI_WINDOW_MASK);
            window[targetIndex] = byteValue;
            status = DCP_BitOutputWriteByte(output, byteValue);
            if (status != DCP_OK)
            {
                break;
            }
            outputPosition++;
        }
        else
        {
            status = DCP_BitInputReadBits64(input, DCP_BROTLI_WINDOW_BITS, &distance);
            if (status != DCP_OK)
            {
                break;
            }
            status = DCP_BitInputReadBits64(input, DCP_BROTLI_MATCH_LENGTH_BITS, &matchCode);
            if (status != DCP_OK)
            {
                break;
            }
            matchLength = matchCode + (dcpU64)DCP_BROTLI_MIN_MATCH;
            if (distance < 1u || distance > outputPosition)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            if (matchLength > (dcpU64)outputLength - outputPosition)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            mask = (dcpU64)DCP_BROTLI_WINDOW_MASK;
            for (value = 0; value < matchLength; value++)
            {
                sourceIndex = (dcpSize)((outputPosition - distance) & mask);
                byteValue = window[sourceIndex];
                targetIndex = (dcpSize)(outputPosition & mask);
                window[targetIndex] = byteValue;
                status = DCP_BitOutputWriteByte(output, byteValue);
                if (status != DCP_OK)
                {
                    break;
                }
                outputPosition++;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, window);
    return status;
}
