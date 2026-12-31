#include "dcp/codes/zstd.h"

#include "dcp/alloc.h"

#define DCP_ZSTD_MAGIC0 0x28u
#define DCP_ZSTD_MAGIC1 0xB5u
#define DCP_ZSTD_MAGIC2 0x2Fu
#define DCP_ZSTD_MAGIC3 0xFDu
#define DCP_ZSTD_FCS_FLAG 2u
#define DCP_ZSTD_SINGLE_SEGMENT 1u
#define DCP_ZSTD_HEADER_DESCRIPTOR                                                                 \
    ((dcpU8)((DCP_ZSTD_FCS_FLAG << 6) | (DCP_ZSTD_SINGLE_SEGMENT << 5)))
#define DCP_ZSTD_MAX_CONTENT ((dcpU64)0xFFFFFFFFUL)
#define DCP_ZSTD_FCS_TWO_BYTE_OFFSET ((dcpU64)256)
#define DCP_ZSTD_MAX_BLOCK_SIZE ((dcpU32)131072)
#define DCP_ZSTD_ENCODE_BLOCK_SIZE ((dcpU32)65536)
#define DCP_ZSTD_BLOCK_TYPE_RAW 0u
#define DCP_ZSTD_BLOCK_TYPE_RLE 1u
#define DCP_ZSTD_BLOCK_SIZE_MASK 0x1FFFFFu
#define DCP_ZSTD_BUFFER_SIZE 8192u

static DCP_Status dcpZstdWriteBlockHeader(DCP_BitOutput *output, dcpBool lastBlock,
                                          dcpU32 blockType, dcpU32 blockSize)
{
    dcpU32 header;
    DCP_Status status;

    header = (lastBlock ? 1u : 0u) | (blockType << 1) | (blockSize << 3);
    status = DCP_BitOutputWriteByte(output, (dcpU8)(header & 0xFFu));
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteByte(output, (dcpU8)((header >> 8) & 0xFFu));
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteByte(output, (dcpU8)((header >> 16) & 0xFFu));
}

DCP_Status DCP_ZstdEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    const DCP_Allocator *allocator;
    dcpU8 *chunk;
    dcpU64 remaining;
    dcpU32 chunkSize;
    dcpU32 index;
    dcpSize byteIter;
    dcpBool lastBlock;
    dcpBool uniform;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_ZSTD_MAX_CONTENT)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_ZSTD_MAGIC0);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_ZSTD_MAGIC1);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_ZSTD_MAGIC2);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_ZSTD_MAGIC3);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, DCP_ZSTD_HEADER_DESCRIPTOR);
    }
    for (byteIter = 0; status == DCP_OK && byteIter < 4; byteIter++)
    {
        status = DCP_BitOutputWriteByte(output,
                                        (dcpU8)(((dcpU64)inputLength >> (8u * byteIter)) & 0xFFu));
    }
    if (status != DCP_OK)
    {
        return status;
    }
    if (inputLength == 0)
    {
        return dcpZstdWriteBlockHeader(output, DCP_TRUE, DCP_ZSTD_BLOCK_TYPE_RAW, 0u);
    }
    allocator = DCP_DefaultAllocator();
    chunk = (dcpU8 *)DCP_AllocatorAllocate(allocator, (dcpSize)DCP_ZSTD_ENCODE_BLOCK_SIZE);
    if (chunk == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    remaining = (dcpU64)inputLength;
    status = DCP_OK;
    while (remaining > 0u && status == DCP_OK)
    {
        chunkSize = remaining < (dcpU64)DCP_ZSTD_ENCODE_BLOCK_SIZE ? (dcpU32)remaining
                                                                   : DCP_ZSTD_ENCODE_BLOCK_SIZE;
        status = DCP_BitInputReadBytes(input, chunk, (dcpSize)chunkSize);
        if (status != DCP_OK)
        {
            break;
        }
        lastBlock = (dcpU64)chunkSize >= remaining ? DCP_TRUE : DCP_FALSE;
        uniform = DCP_TRUE;
        for (index = 1; index < chunkSize; index++)
        {
            if (chunk[index] != chunk[0])
            {
                uniform = DCP_FALSE;
                break;
            }
        }
        if (uniform)
        {
            status = dcpZstdWriteBlockHeader(output, lastBlock, DCP_ZSTD_BLOCK_TYPE_RLE, chunkSize);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteByte(output, chunk[0]);
            }
        }
        else
        {
            status = dcpZstdWriteBlockHeader(output, lastBlock, DCP_ZSTD_BLOCK_TYPE_RAW, chunkSize);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteBytes(output, chunk, (dcpSize)chunkSize);
            }
        }
        remaining -= (dcpU64)chunkSize;
    }
    DCP_AllocatorDeallocate(allocator, chunk);
    return status;
}

DCP_Status DCP_ZstdDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpU8 buffer[DCP_ZSTD_BUFFER_SIZE];
    dcpU8 byteValue;
    dcpU32 byteIndex;
    dcpU32 blockHeader;
    dcpU32 blockType;
    dcpU32 blockSize;
    dcpU32 remaining;
    dcpU32 chunkSize;
    dcpU32 fillSize;
    dcpSize byteIter;
    dcpU32 descriptor;
    dcpU32 fcsFlag;
    dcpU32 dictionaryFlag;
    dcpU32 dictionaryBytes;
    dcpU32 fcsBytes;
    dcpBool singleSegment;
    dcpBool hasExpectedLength;
    dcpBool lastBlock;
    dcpU64 expectedLength;
    dcpU64 decodedBytes;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadByte(input, &byteValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if ((dcpU32)byteValue != DCP_ZSTD_MAGIC0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BitInputReadByte(input, &byteValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if ((dcpU32)byteValue != DCP_ZSTD_MAGIC1)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BitInputReadByte(input, &byteValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if ((dcpU32)byteValue != DCP_ZSTD_MAGIC2)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BitInputReadByte(input, &byteValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if ((dcpU32)byteValue != DCP_ZSTD_MAGIC3)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BitInputReadByte(input, &byteValue);
    if (status != DCP_OK)
    {
        return status;
    }
    descriptor = (dcpU32)byteValue;
    if ((descriptor & 0x08u) != 0u)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    fcsFlag = (descriptor >> 6) & 3u;
    singleSegment = ((descriptor >> 5) & 1u) != 0u ? DCP_TRUE : DCP_FALSE;
    if (((descriptor >> 2) & 1u) != 0u)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    dictionaryFlag = descriptor & 3u;
    if (!singleSegment)
    {
        status = DCP_BitInputReadByte(input, &byteValue);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if (dictionaryFlag == 0u)
    {
        dictionaryBytes = 0u;
    }
    else if (dictionaryFlag == 1u)
    {
        dictionaryBytes = 1u;
    }
    else if (dictionaryFlag == 2u)
    {
        dictionaryBytes = 2u;
    }
    else
    {
        dictionaryBytes = 4u;
    }
    for (byteIndex = 0; byteIndex < dictionaryBytes; byteIndex++)
    {
        status = DCP_BitInputReadByte(input, &byteValue);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if (fcsFlag == 0u)
    {
        fcsBytes = singleSegment ? 1u : 0u;
    }
    else if (fcsFlag == 1u)
    {
        fcsBytes = 2u;
    }
    else if (fcsFlag == 2u)
    {
        fcsBytes = 4u;
    }
    else
    {
        fcsBytes = 8u;
    }
    hasExpectedLength = fcsBytes > 0u ? DCP_TRUE : DCP_FALSE;
    expectedLength = 0;
    if (fcsBytes > 0u)
    {
        for (byteIter = 0; byteIter < (dcpSize)fcsBytes; byteIter++)
        {
            status = DCP_BitInputReadByte(input, &byteValue);
            if (status != DCP_OK)
            {
                return status;
            }
            expectedLength |= ((dcpU64)byteValue) << (8u * byteIter);
        }
        if (fcsBytes == 2u)
        {
            expectedLength += DCP_ZSTD_FCS_TWO_BYTE_OFFSET;
        }
        if (expectedLength > DCP_ZSTD_MAX_CONTENT)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    decodedBytes = 0;
    lastBlock = DCP_FALSE;
    while (!lastBlock)
    {
        status = DCP_BitInputReadByte(input, &byteValue);
        if (status != DCP_OK)
        {
            return status;
        }
        blockHeader = (dcpU32)byteValue;
        status = DCP_BitInputReadByte(input, &byteValue);
        if (status != DCP_OK)
        {
            return status;
        }
        blockHeader |= ((dcpU32)byteValue) << 8;
        status = DCP_BitInputReadByte(input, &byteValue);
        if (status != DCP_OK)
        {
            return status;
        }
        blockHeader |= ((dcpU32)byteValue) << 16;
        lastBlock = (blockHeader & 1u) != 0u ? DCP_TRUE : DCP_FALSE;
        blockType = (blockHeader >> 1) & 3u;
        blockSize = (blockHeader >> 3) & DCP_ZSTD_BLOCK_SIZE_MASK;
        if (blockSize > DCP_ZSTD_MAX_BLOCK_SIZE)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        if (blockType == DCP_ZSTD_BLOCK_TYPE_RAW)
        {
            remaining = blockSize;
            while (remaining > 0u)
            {
                chunkSize = remaining > (dcpU32)DCP_ZSTD_BUFFER_SIZE ? (dcpU32)DCP_ZSTD_BUFFER_SIZE
                                                                     : remaining;
                status = DCP_BitInputReadBytes(input, buffer, (dcpSize)chunkSize);
                if (status != DCP_OK)
                {
                    return status;
                }
                status = DCP_BitOutputWriteBytes(output, buffer, (dcpSize)chunkSize);
                if (status != DCP_OK)
                {
                    return status;
                }
                remaining -= chunkSize;
                decodedBytes += (dcpU64)chunkSize;
            }
        }
        else if (blockType == DCP_ZSTD_BLOCK_TYPE_RLE)
        {
            status = DCP_BitInputReadByte(input, &byteValue);
            if (status != DCP_OK)
            {
                return status;
            }
            fillSize =
                blockSize < (dcpU32)DCP_ZSTD_BUFFER_SIZE ? blockSize : (dcpU32)DCP_ZSTD_BUFFER_SIZE;
            for (byteIndex = 0; byteIndex < fillSize; byteIndex++)
            {
                buffer[byteIndex] = byteValue;
            }
            remaining = blockSize;
            while (remaining > 0u)
            {
                chunkSize = remaining < fillSize ? remaining : fillSize;
                status = DCP_BitOutputWriteBytes(output, buffer, (dcpSize)chunkSize);
                if (status != DCP_OK)
                {
                    return status;
                }
                remaining -= chunkSize;
                decodedBytes += (dcpU64)chunkSize;
            }
        }
        else if (blockType == 2u)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        else
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        if (decodedBytes > DCP_ZSTD_MAX_CONTENT)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    if (hasExpectedLength && decodedBytes != expectedLength)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (decodedBytes != (dcpU64)outputLength)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    return DCP_OK;
}
