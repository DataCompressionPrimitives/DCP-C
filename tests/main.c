#include "dcp/dcp.h"
#include "dcp/util/bitutil.h"

#include <stdio.h>
#include <string.h>

static int gFailures = 0;

#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                            \
            gFailures++;                                                                           \
        }                                                                                          \
    } while (0)

typedef struct CallbackState
{
    const dcpU8 *data;
    dcpSize length;
    dcpSize position;
    dcpU8 output[64];
    dcpSize outputLength;
} CallbackState;

static dcpSize readOneByte(void *userData, dcpU8 *destination, dcpSize capacity)
{
    CallbackState *state;

    state = (CallbackState *)userData;
    if (capacity == 0 || state->position >= state->length)
    {
        return 0;
    }
    destination[0] = state->data[state->position];
    state->position++;
    return 1;
}

static dcpSize writeAllBytes(void *userData, const dcpU8 *source, dcpSize length)
{
    CallbackState *state;
    dcpSize index;

    state = (CallbackState *)userData;
    if (state->outputLength + length > sizeof(state->output))
    {
        return 0;
    }
    for (index = 0; index < length; index++)
    {
        state->output[state->outputLength + index] = source[index];
    }
    state->outputLength += length;
    return length;
}

static dcpSize failingWrite(void *userData, const dcpU8 *source, dcpSize length)
{
    (void)userData;
    (void)source;
    (void)length;
    return 0;
}

static void testStatusAndVersion(void)
{
    CHECK(strcmp(DCP_StatusString(DCP_OK), "ok") == 0);
    CHECK(strcmp(DCP_StatusString(DCP_ERROR_INVALID_ARGUMENT), "invalid argument") == 0);
    CHECK(strcmp(DCP_StatusString(DCP_ERROR_OUT_OF_MEMORY), "out of memory") == 0);
    CHECK(strcmp(DCP_StatusString(DCP_ERROR_TRUNCATED_INPUT), "truncated input") == 0);
    CHECK(strcmp(DCP_StatusString(DCP_ERROR_MALFORMED_INPUT), "malformed input") == 0);
    CHECK(strcmp(DCP_StatusString(DCP_ERROR_OVERFLOW), "overflow") == 0);
    CHECK(strcmp(DCP_StatusString(DCP_ERROR_BUFFER_TOO_SMALL), "buffer too small") == 0);
    CHECK(strcmp(DCP_StatusString(DCP_ERROR_UNSUPPORTED), "unsupported") == 0);
    CHECK(strcmp(DCP_StatusString(DCP_ERROR_INTERNAL), "internal error") == 0);
    CHECK(strcmp(DCP_StatusString((DCP_Status)999), "unknown status") == 0);
    CHECK(strcmp(DCP_VersionString(), DCP_VERSION_STRING) == 0);
    CHECK(strcmp(DCP_VERSION_STRING, "1.0.0") == 0);
}

static void testBitUtil(void)
{
    CHECK(DCP_BitUtilMask(0) == 0);
    CHECK(DCP_BitUtilMask(1) == 1);
    CHECK(DCP_BitUtilMask(4) == 15);
    CHECK(DCP_BitUtilMask(8) == 255);
    CHECK(DCP_BitUtilMask(9) == 255);
    CHECK(DCP_BitUtilReverse8((dcpU8)0x01) == 0x80);
    CHECK(DCP_BitUtilReverse8((dcpU8)0xAA) == 0x55);
}

static void testByteArrayInput(void)
{
    static const dcpU8 data[] = {0xAA, 0x55};
    DCP_BitInput *input;
    dcpU8 bit;
    dcpU8 byte;
    dcpU32 value;
    DCP_BitStreamMetrics metrics;

    CHECK(DCP_CreateByteArrayBitInput(&input, data, sizeof(data)) == DCP_OK);
    CHECK(DCP_BitInputReadBits(input, 4, &value) == DCP_OK);
    CHECK(value == 0xA);
    CHECK(DCP_BitInputReadBits(input, 4, &value) == DCP_OK);
    CHECK(value == 0xA);
    CHECK(DCP_BitInputReadByte(input, &byte) == DCP_OK);
    CHECK(byte == 0x55);
    CHECK(DCP_BitInputReadBit(input, &bit) == DCP_ERROR_TRUNCATED_INPUT);
    CHECK(DCP_BitInputGetMetrics(input, &metrics) == DCP_OK);
    CHECK(metrics.bitsRead == 16);
    CHECK(metrics.bytesRead == 1);
    CHECK(metrics.bitsWritten == 0);
    CHECK(metrics.flushes == 0);
    DCP_DestroyBitInput(input);
}

static void testByteArrayInputPartialByte(void)
{
    static const dcpU8 data[] = {0xB3, 0xCC};
    DCP_BitInput *input;
    dcpU8 byte;
    dcpU32 value;

    CHECK(DCP_CreateByteArrayBitInput(&input, data, sizeof(data)) == DCP_OK);
    CHECK(DCP_BitInputReadBits(input, 3, &value) == DCP_OK);
    CHECK(value == 5);
    CHECK(DCP_BitInputReadByte(input, &byte) == DCP_OK);
    CHECK(byte == 0x9E);
    CHECK(DCP_BitInputReadBits(input, 5, &value) == DCP_OK);
    CHECK(value == 12);
    CHECK(DCP_BitInputAlignToByte(input) == DCP_OK);
    CHECK(DCP_BitInputReadBit(input, &byte) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testByteArrayInputBytes(void)
{
    static const dcpU8 data[] = {0x01, 0x02, 0x03, 0x04};
    DCP_BitInput *input;
    dcpU8 output[4];
    dcpU32 value;

    CHECK(DCP_CreateByteArrayBitInput(&input, data, sizeof(data)) == DCP_OK);
    CHECK(DCP_BitInputReadBits(input, 3, &value) == DCP_OK);
    CHECK(value == 0);
    CHECK(DCP_BitInputReadBytes(input, output, sizeof(output)) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, data, sizeof(data)) == DCP_OK);
    CHECK(DCP_BitInputReadBytes(input, output, sizeof(output)) == DCP_OK);
    CHECK(memcmp(output, data, sizeof(data)) == 0);
    CHECK(DCP_BitInputReadBytes(input, output, 0) == DCP_OK);
    DCP_DestroyBitInput(input);
}

static void testByteArrayOutput(void)
{
    static const dcpU8 expected[] = {0xB5, 0x50};
    static const dcpU8 tail[] = {0xDE, 0xAD};
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU8 restored[4];
    dcpU32 value;
    DCP_BitStreamMetrics metrics;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 3, 5) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 10, 0x2AA) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 1);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 2);
    CHECK(memcmp(DCP_BitOutputData(output), expected, sizeof(expected)) == 0);
    CHECK(DCP_BitOutputGetMetrics(output, &metrics) == DCP_OK);
    CHECK(metrics.bitsWritten == 13);
    CHECK(metrics.bytesWritten == 1);
    CHECK(metrics.flushes == 1);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 3, 5) == DCP_OK);
    CHECK(DCP_BitOutputWriteBytes(output, tail, sizeof(tail)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputFlush(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 3);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_BitInputReadBits(input, 3, &value) == DCP_OK);
    CHECK(value == 5);
    CHECK(DCP_BitInputReadBytes(input, restored, sizeof(tail)) == DCP_OK);
    CHECK(memcmp(restored, tail, sizeof(tail)) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testCallbackStreams(void)
{
    static const dcpU8 data[] = {0xA5, 0x3C};
    CallbackState state;
    DCP_BitInput *input;
    DCP_BitOutput *output;
    dcpU32 value;
    dcpU8 byte;

    memset(&state, 0, sizeof(state));
    state.data = data;
    state.length = sizeof(data);
    CHECK(DCP_CreateCallbackBitInput(&input, readOneByte, &state) == DCP_OK);
    CHECK(DCP_BitInputReadBits(input, 8, &value) == DCP_OK);
    CHECK(value == 0xA5);
    CHECK(DCP_BitInputReadByte(input, &byte) == DCP_OK);
    CHECK(byte == 0x3C);
    CHECK(DCP_BitInputReadBit(input, &byte) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    memset(&state, 0, sizeof(state));
    CHECK(DCP_CreateCallbackBitOutput(&output, writeAllBytes, &state, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 3, 5) == DCP_OK);
    CHECK(DCP_BitOutputFlush(output) == DCP_OK);
    CHECK(state.outputLength == 1);
    CHECK(state.output[0] == 0xA0);
    CHECK(DCP_BitOutputSize(output) == 0);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateCallbackBitOutput(&output, failingWrite, DCP_NULL, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 3, 5) == DCP_OK);
    CHECK(DCP_BitOutputFlush(output) == DCP_ERROR_INTERNAL);
    DCP_DestroyBitOutput(output);
}

static void testInvalidArguments(void)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    dcpU8 byte;
    dcpU32 value;
    dcpSize size;

    CHECK(DCP_CreateByteArrayBitInput(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitOutput(DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateCallbackBitInput(DCP_NULL, readOneByte, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateCallbackBitInput(&input, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateCallbackBitOutput(DCP_NULL, writeAllBytes, DCP_NULL, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateCallbackBitOutput(&output, DCP_NULL, DCP_NULL, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_BitInputReadBit(DCP_NULL, &byte) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitInputReadBits(DCP_NULL, 1, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitInputReadByte(DCP_NULL, &byte) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitInputReadBytes(DCP_NULL, &byte, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitInputAlignToByte(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputWriteBit(DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputWriteBits(DCP_NULL, 1, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputWriteByte(DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputWriteBytes(DCP_NULL, &byte, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputFlushBits(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputFlush(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    size = DCP_BitOutputSize(DCP_NULL);
    CHECK(size == 0);
    CHECK(DCP_BitOutputData(DCP_NULL) == DCP_NULL);
    CHECK(DCP_BitInputGetMetrics(DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputGetMetrics(DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(DCP_NULL);
    DCP_DestroyBitOutput(DCP_NULL);

    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_BitInputReadBits(input, 33, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitInputReadBits(input, 1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitInputReadBytes(input, DCP_NULL, 1) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(output, 2) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputWriteBits(output, 33, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BitOutputWriteBytes(output, DCP_NULL, 1) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);
}

static void testAllocatorHooks(void)
{
    DCP_Allocator allocator;
    DCP_BitOutput *output;

    CHECK(DCP_DefaultAllocator() != DCP_NULL);
    CHECK(DCP_AllocatorAllocate(DCP_DefaultAllocator(), 0) == DCP_NULL);
    CHECK(DCP_AllocatorAllocate(DCP_NULL, 8) == DCP_NULL);
    DCP_AllocatorDeallocate(DCP_NULL, DCP_NULL);
    allocator = *DCP_DefaultAllocator();
    CHECK(DCP_CreateByteArrayBitOutput(&output, &allocator) == DCP_OK);
    CHECK(DCP_BitOutputWriteByte(output, 0x7F) == DCP_OK);
    DCP_DestroyBitOutput(output);
    allocator.allocate = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&output, &allocator) == DCP_ERROR_INVALID_ARGUMENT);
}

int main(void)
{
    testStatusAndVersion();
    testBitUtil();
    testByteArrayInput();
    testByteArrayInputPartialByte();
    testByteArrayInputBytes();
    testByteArrayOutput();
    testCallbackStreams();
    testInvalidArguments();
    testAllocatorHooks();

    if (gFailures != 0)
    {
        printf("%d test(s) failed\n", gFailures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}

