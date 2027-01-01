#include "dcp/io/bitin.h"

#include "../internal/bitio.h"

dcpBool dcpBitInputRefill(DCP_BitInput *input)
{
    if (input->kind == DCP_BIT_INPUT_BYTE_ARRAY)
    {
        if (input->position >= input->end)
        {
            return DCP_FALSE;
        }
        input->current = input->data[input->position];
        input->position++;
        input->mask = 0x80;
        return DCP_TRUE;
    }

    if (input->bufferPosition >= input->bufferLength)
    {
        dcpSize count;
        count = input->readFn(input->userData, input->buffer, (dcpSize)sizeof(input->buffer));
        if (count == 0)
        {
            return DCP_FALSE;
        }
        if (count > (dcpSize)sizeof(input->buffer))
        {
            count = (dcpSize)sizeof(input->buffer);
        }
        input->bufferPosition = 0;
        input->bufferLength = count;
    }

    input->current = input->buffer[input->bufferPosition];
    input->bufferPosition++;
    input->mask = 0x80;
    return DCP_TRUE;
}

static DCP_Status dcpBitInputReadBitFast(DCP_BitInput *input, dcpU8 *bit)
{
    if (input->mask == 0)
    {
        if (!dcpBitInputRefill(input))
        {
            return DCP_ERROR_TRUNCATED_INPUT;
        }
    }
    *bit = (dcpU8)((input->current & input->mask) != 0 ? 1 : 0);
    input->mask >>= 1;
    input->bitsRead++;
    return DCP_OK;
}

DCP_Status DCP_BitInputReadBit(DCP_BitInput *input, dcpU8 *bit)
{
    if (input == DCP_NULL || bit == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpBitInputReadBitFast(input, bit);
}

DCP_Status DCP_BitInputReadBits(DCP_BitInput *input, dcpU32 count, dcpU32 *value)
{
    dcpU32 result;
    dcpU32 index;
    dcpU8 bit;
    DCP_Status status;

    if (input == DCP_NULL || value == DCP_NULL || count > 32)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }

    result = 0;
    for (index = 0; index < count; index++)
    {
        status = dcpBitInputReadBitFast(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        result = (result << 1) | (dcpU32)bit;
    }
    *value = result;
    return DCP_OK;
}

DCP_Status DCP_BitInputReadBits64(DCP_BitInput *input, dcpU32 count, dcpU64 *value)
{
    dcpU64 result;
    dcpU32 index;
    dcpU8 bit;
    dcpSize byteCount;
    DCP_Status status;

    if (input == DCP_NULL || value == DCP_NULL || count > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0)
    {
        *value = 0;
        return DCP_OK;
    }
    if (input->mask == 0 && input->kind == DCP_BIT_INPUT_BYTE_ARRAY && (count & 7U) == 0)
    {
        byteCount = (dcpSize)(count >> 3);
        if (byteCount > input->end - input->position)
        {
            return DCP_ERROR_TRUNCATED_INPUT;
        }
        result = 0;
        for (index = 0; index < byteCount; index++)
        {
            result = (result << 8) | (dcpU64)input->data[input->position + index];
        }
        input->position += byteCount;
        input->bytesRead += (dcpU64)byteCount;
        input->bitsRead += (dcpU64)count;
        *value = result;
        return DCP_OK;
    }

    result = 0;
    for (index = 0; index < count; index++)
    {
        status = dcpBitInputReadBitFast(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        result = (result << 1) | (dcpU64)bit;
    }
    *value = result;
    return DCP_OK;
}

DCP_Status DCP_BitInputReadByte(DCP_BitInput *input, dcpU8 *value)
{
    dcpU32 result;
    dcpU32 index;
    dcpU8 bit;
    DCP_Status status;

    if (input == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }

    if (input->mask == 0)
    {
        if (!dcpBitInputRefill(input))
        {
            return DCP_ERROR_TRUNCATED_INPUT;
        }
        *value = input->current;
        input->mask = 0;
        input->bytesRead++;
        input->bitsRead += 8;
        return DCP_OK;
    }

    result = 0;
    for (index = 0; index < 8; index++)
    {
        status = dcpBitInputReadBitFast(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        result = (result << 1) | (dcpU32)bit;
    }
    *value = (dcpU8)result;
    input->bytesRead++;
    return DCP_OK;
}

DCP_Status DCP_BitInputReadBytes(DCP_BitInput *input, dcpU8 *destination, dcpSize length)
{
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || (destination == DCP_NULL && length != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }

    if (input->mask == 0 && input->kind == DCP_BIT_INPUT_BYTE_ARRAY)
    {
        if (length > input->end - input->position)
        {
            return DCP_ERROR_TRUNCATED_INPUT;
        }
        for (index = 0; index < length; index++)
        {
            destination[index] = input->data[input->position + index];
        }
        input->position += length;
        input->bytesRead += (dcpU64)length;
        input->bitsRead += (dcpU64)length * 8;
        return DCP_OK;
    }

    for (index = 0; index < length; index++)
    {
        status = DCP_BitInputReadByte(input, &destination[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_BitInputAlignToByte(DCP_BitInput *input)
{
    if (input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    input->mask = 0;
    return DCP_OK;
}

void DCP_DestroyBitInput(DCP_BitInput *input)
{
    const DCP_Allocator *allocator;

    if (input == DCP_NULL)
    {
        return;
    }
    allocator = input->allocator;
    DCP_AllocatorDeallocate(allocator, input);
}
