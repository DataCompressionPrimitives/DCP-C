#include "dcp/io/byte_array.h"

#include "../internal/bit_io_internal.h"

static void dcpInitializeBitInput(DCP_BitInput *input, const DCP_Allocator *allocator)
{
    input->allocator = allocator;
    input->kind = DCP_BIT_INPUT_BYTE_ARRAY;
    input->data = DCP_NULL;
    input->position = 0;
    input->end = 0;
    input->readFn = DCP_NULL;
    input->userData = DCP_NULL;
    input->bufferPosition = 0;
    input->bufferLength = 0;
    input->current = 0;
    input->mask = 0;
    input->bitsRead = 0;
    input->bytesRead = 0;
}

static void dcpInitializeBitOutput(DCP_BitOutput *output, const DCP_Allocator *allocator)
{
    output->allocator = allocator;
    output->kind = DCP_BIT_OUTPUT_BYTE_ARRAY;
    output->buffer = DCP_NULL;
    output->length = 0;
    output->capacity = 0;
    output->writeFn = DCP_NULL;
    output->userData = DCP_NULL;
    output->current = 0;
    output->mask = 0x80;
    output->bitsWritten = 0;
    output->bytesWritten = 0;
    output->flushes = 0;
}

DCP_Status DCP_CreateByteArrayBitInput(DCP_BitInput **out, const dcpU8 *data, dcpSize length)
{
    DCP_BitInput *input;

    if (out == DCP_NULL || (data == DCP_NULL && length != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;

    input = (DCP_BitInput *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), sizeof(DCP_BitInput));
    if (input == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }

    dcpInitializeBitInput(input, DCP_DefaultAllocator());
    input->data = data;
    input->position = 0;
    input->end = length;
    *out = input;
    return DCP_OK;
}

DCP_Status DCP_CreateByteArrayBitOutput(DCP_BitOutput **out, const DCP_Allocator *allocator)
{
    DCP_BitOutput *output;
    const DCP_Allocator *selected;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;

    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }

    output = (DCP_BitOutput *)DCP_AllocatorAllocate(selected, sizeof(DCP_BitOutput));
    if (output == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }

    dcpInitializeBitOutput(output, selected);
    *out = output;
    return DCP_OK;
}
