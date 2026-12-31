#include "dcp/io/stream.h"

#include "../internal/bit_io_internal.h"

DCP_Status DCP_CreateCallbackBitInput(DCP_BitInput **out, DCP_ReadBytesFn readFn, void *userData)
{
    DCP_BitInput *input;

    if (out == DCP_NULL || readFn == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;

    input = (DCP_BitInput *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), sizeof(DCP_BitInput));
    if (input == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }

    input->allocator = DCP_DefaultAllocator();
    input->kind = DCP_BIT_INPUT_CALLBACK;
    input->data = DCP_NULL;
    input->position = 0;
    input->end = 0;
    input->readFn = readFn;
    input->userData = userData;
    input->bufferPosition = 0;
    input->bufferLength = 0;
    input->current = 0;
    input->mask = 0;
    input->bitsRead = 0;
    input->bytesRead = 0;
    *out = input;
    return DCP_OK;
}

DCP_Status DCP_CreateCallbackBitOutput(DCP_BitOutput **out, DCP_WriteBytesFn writeFn,
                                       void *userData, const DCP_Allocator *allocator)
{
    DCP_BitOutput *output;
    const DCP_Allocator *selected;

    if (out == DCP_NULL || writeFn == DCP_NULL)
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

    output->allocator = selected;
    output->kind = DCP_BIT_OUTPUT_CALLBACK;
    output->buffer = DCP_NULL;
    output->length = 0;
    output->capacity = 0;
    output->writeFn = writeFn;
    output->userData = userData;
    output->current = 0;
    output->mask = 0x80;
    output->bitsWritten = 0;
    output->bytesWritten = 0;
    output->flushes = 0;
    *out = output;
    return DCP_OK;
}
