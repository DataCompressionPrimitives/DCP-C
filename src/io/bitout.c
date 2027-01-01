#include "dcp/io/bitout.h"

#include "../internal/bitio.h"

static DCP_Status dcpBitOutputEnsure(DCP_BitOutput *output, dcpSize additional)
{
    dcpU8 *next;
    dcpSize newCapacity;
    dcpSize index;
    dcpSize required;

    if (additional == 0)
    {
        return DCP_OK;
    }
    if (additional > (dcpSize)-1 - output->length)
    {
        return DCP_ERROR_OVERFLOW;
    }
    required = output->length + additional;
    if (required > output->capacity)
    {
        newCapacity = output->capacity == 0 ? (dcpSize)256 : output->capacity;
        while (newCapacity < required)
        {
            if (newCapacity > ((dcpSize)-1) / 2)
            {
                newCapacity = required;
                break;
            }
            newCapacity *= 2;
        }
        next = (dcpU8 *)DCP_AllocatorAllocate(output->allocator, newCapacity);
        if (next == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < output->length; index++)
        {
            next[index] = output->buffer[index];
        }
        if (output->buffer != DCP_NULL)
        {
            DCP_AllocatorDeallocate(output->allocator, output->buffer);
        }
        output->buffer = next;
        output->capacity = newCapacity;
    }
    return DCP_OK;
}

DCP_Status dcpBitOutputAppendByte(DCP_BitOutput *output, dcpU8 value)
{
    DCP_Status status;

    status = dcpBitOutputEnsure(output, 1);
    if (status != DCP_OK)
    {
        return status;
    }
    output->buffer[output->length] = value;
    output->length++;
    return DCP_OK;
}

static DCP_Status dcpBitOutputWriteBitFast(DCP_BitOutput *output, dcpU8 bit)
{
    DCP_Status status;

    if (bit != 0)
    {
        output->current = (dcpU8)(output->current | output->mask);
    }
    output->mask >>= 1;
    output->bitsWritten++;
    if (output->mask == 0)
    {
        status = dcpBitOutputAppendByte(output, output->current);
        output->current = 0;
        output->mask = 0x80;
        if (status != DCP_OK)
        {
            return status;
        }
        output->bytesWritten++;
    }
    return DCP_OK;
}

DCP_Status DCP_BitOutputWriteBit(DCP_BitOutput *output, dcpU8 bit)
{
    if (output == DCP_NULL || bit > 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpBitOutputWriteBitFast(output, bit);
}

DCP_Status DCP_BitOutputWriteBits(DCP_BitOutput *output, dcpU32 count, dcpU32 value)
{
    if (output == DCP_NULL || count > 32)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_BitOutputWriteBits64(output, count, (dcpU64)value);
}

DCP_Status DCP_BitOutputWriteBits64(DCP_BitOutput *output, dcpU32 count, dcpU64 value)
{
    dcpU32 index;
    dcpSize byteCount;
    DCP_Status status;

    if (output == DCP_NULL || count > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    if (output->mask == 0x80 && (count & 7U) == 0)
    {
        byteCount = (dcpSize)(count >> 3);
        status = dcpBitOutputEnsure(output, byteCount);
        if (status != DCP_OK)
        {
            return status;
        }
        for (index = (dcpU32)byteCount; index > 0; index--)
        {
            output->buffer[output->length] = (dcpU8)((value >> ((index - 1U) * 8U)) & (dcpU64)0xFF);
            output->length++;
        }
        output->bytesWritten += (dcpU64)byteCount;
        output->bitsWritten += (dcpU64)count;
        return DCP_OK;
    }
    for (index = count; index > 0; index--)
    {
        status = dcpBitOutputWriteBitFast(output, (dcpU8)((value >> (index - 1)) & (dcpU64)1));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_BitOutputWriteByte(DCP_BitOutput *output, dcpU8 value)
{
    dcpU32 index;
    DCP_Status status;

    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (output->mask == 0x80)
    {
        status = dcpBitOutputEnsure(output, 1);
        if (status != DCP_OK)
        {
            return status;
        }
        output->buffer[output->length] = value;
        output->length++;
        output->bytesWritten++;
        output->bitsWritten += 8;
        return DCP_OK;
    }
    for (index = 8; index > 0; index--)
    {
        status = dcpBitOutputWriteBitFast(output, (dcpU8)((value >> (index - 1)) & 1U));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    output->bytesWritten++;
    return DCP_OK;
}

DCP_Status DCP_BitOutputWriteBytes(DCP_BitOutput *output, const dcpU8 *source, dcpSize length)
{
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || (source == DCP_NULL && length != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }

    if (output->mask == 0x80)
    {
        status = dcpBitOutputEnsure(output, length);
        if (status != DCP_OK)
        {
            return status;
        }
        for (index = 0; index < length; index++)
        {
            output->buffer[output->length + index] = source[index];
        }
        output->length += length;
        output->bytesWritten += (dcpU64)length;
        output->bitsWritten += (dcpU64)length * 8;
        return DCP_OK;
    }

    for (index = 0; index < length; index++)
    {
        status = DCP_BitOutputWriteByte(output, source[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_BitOutputFlushBits(DCP_BitOutput *output)
{
    DCP_Status status;

    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (output->mask != 0x80)
    {
        status = dcpBitOutputAppendByte(output, output->current);
        if (status != DCP_OK)
        {
            return status;
        }
        output->current = 0;
        output->mask = 0x80;
    }
    output->flushes++;
    return DCP_OK;
}

DCP_Status DCP_BitOutputFlush(DCP_BitOutput *output)
{
    DCP_Status status;
    dcpSize written;

    status = DCP_BitOutputFlushBits(output);
    if (status != DCP_OK)
    {
        return status;
    }
    if (output->kind == DCP_BIT_OUTPUT_CALLBACK && output->length != 0)
    {
        written = output->writeFn(output->userData, output->buffer, output->length);
        if (written != output->length)
        {
            return DCP_ERROR_INTERNAL;
        }
        output->length = 0;
    }
    return DCP_OK;
}

dcpSize DCP_BitOutputSize(const DCP_BitOutput *output)
{
    if (output == DCP_NULL)
    {
        return 0;
    }
    return output->length;
}

const dcpU8 *DCP_BitOutputData(const DCP_BitOutput *output)
{
    if (output == DCP_NULL)
    {
        return DCP_NULL;
    }
    return output->buffer;
}

void DCP_DestroyBitOutput(DCP_BitOutput *output)
{
    const DCP_Allocator *allocator;

    if (output == DCP_NULL)
    {
        return;
    }
    allocator = output->allocator;
    if (output->buffer != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, output->buffer);
    }
    DCP_AllocatorDeallocate(allocator, output);
}
