#ifndef DCP_INTERNAL_BIT_IO_H
#define DCP_INTERNAL_BIT_IO_H

#include "dcp/io/bit_input.h"
#include "dcp/io/bit_output.h"
#include "dcp/dcp_allocator.h"

typedef enum DCP_BitInputKind
{
    DCP_BIT_INPUT_BYTE_ARRAY = 0,
    DCP_BIT_INPUT_CALLBACK = 1
} DCP_BitInputKind;

typedef enum DCP_BitOutputKind
{
    DCP_BIT_OUTPUT_BYTE_ARRAY = 0,
    DCP_BIT_OUTPUT_CALLBACK = 1
} DCP_BitOutputKind;

struct DCP_BitInput
{
    const DCP_Allocator *allocator;
    DCP_BitInputKind kind;
    const dcpU8 *data;
    dcpSize position;
    dcpSize end;
    DCP_ReadBytesFn readFn;
    void *userData;
    dcpU8 buffer[256];
    dcpSize bufferPosition;
    dcpSize bufferLength;
    dcpU8 current;
    dcpU8 mask;
    dcpU64 bitsRead;
    dcpU64 bytesRead;
};

struct DCP_BitOutput
{
    const DCP_Allocator *allocator;
    DCP_BitOutputKind kind;
    dcpU8 *buffer;
    dcpSize length;
    dcpSize capacity;
    DCP_WriteBytesFn writeFn;
    void *userData;
    dcpU8 current;
    dcpU8 mask;
    dcpU64 bitsWritten;
    dcpU64 bytesWritten;
    dcpU64 flushes;
};

dcpBool dcpBitInputRefill(DCP_BitInput *input);
DCP_Status dcpBitOutputAppendByte(DCP_BitOutput *output, dcpU8 value);

#endif
