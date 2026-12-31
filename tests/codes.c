#include "dcp/dcp.h"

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

static void testRunLength(void)
{
    static const dcpU8 input[] = {0x41, 0x41, 0x41, 0x42};
    static const dcpU8 expected[] = {0x41, 0x00, 0x03, 0x42, 0x00, 0x01};
    static const dcpU8 malformed[] = {0x41, 0x00, 0x00};
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitOutput *decoded;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, sizeof(input)) == DCP_OK);
    CHECK(DCP_RunLengthEncode(encoded, inputStream, sizeof(input)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == sizeof(expected));
    CHECK(memcmp(DCP_BitOutputData(encoded), expected, sizeof(expected)) == 0);
    DCP_DestroyBitInput(inputStream);

    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_RunLengthDecode(inputStream, decoded, sizeof(input)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == sizeof(input));
    CHECK(memcmp(DCP_BitOutputData(decoded), input, sizeof(input)) == 0);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, malformed, sizeof(malformed)) == DCP_OK);
    CHECK(DCP_RunLengthDecode(inputStream, decoded, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(decoded);

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, 0) == DCP_OK);
    CHECK(DCP_RunLengthEncode(encoded, inputStream, 0) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == 0);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(encoded);
}

static void testMoveToFront(void)
{
    static const dcpU8 input[] = {0x41, 0x41, 0x42, 0x41};
    static const dcpU8 expected[] = {65, 0, 66, 1};
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitOutput *decoded;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, sizeof(input)) == DCP_OK);
    CHECK(DCP_MoveToFrontEncode(encoded, inputStream, sizeof(input)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == sizeof(expected));
    CHECK(memcmp(DCP_BitOutputData(encoded), expected, sizeof(expected)) == 0);
    DCP_DestroyBitInput(inputStream);

    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_MoveToFrontDecode(inputStream, decoded, sizeof(input)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == sizeof(input));
    CHECK(memcmp(DCP_BitOutputData(decoded), input, sizeof(input)) == 0);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void testStreamDelta(void)
{
    static const dcpU8 input[] = {1, 3, 2, 255};
    static const dcpU8 expected[] = {1, 2, 255, 253};
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitOutput *decoded;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, sizeof(input)) == DCP_OK);
    CHECK(DCP_StreamDeltaEncode(encoded, inputStream, sizeof(input)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == sizeof(expected));
    CHECK(memcmp(DCP_BitOutputData(encoded), expected, sizeof(expected)) == 0);
    DCP_DestroyBitInput(inputStream);

    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_StreamDeltaDecode(inputStream, decoded, sizeof(input)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == sizeof(input));
    CHECK(memcmp(DCP_BitOutputData(decoded), input, sizeof(input)) == 0);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void testDelta(void)
{
    static const dcpI64 values[] = {10, 13, 12, 20};
    static const dcpI64 expectedDeltas[] = {10, 3, -1, 8};
    dcpI64 deltas[4];
    dcpI64 restored[4];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;

    CHECK(DCP_DeltaEncodeArray(values, 4, deltas) == DCP_OK);
    CHECK(memcmp(deltas, expectedDeltas, sizeof(deltas)) == 0);
    CHECK(DCP_DeltaDecodeArray(deltas, 4, restored) == DCP_OK);
    CHECK(memcmp(restored, values, sizeof(values)) == 0);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_DeltaWrite(output, values, 4, 8) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_DeltaRead(input, 8, restored, 4, &count) == DCP_OK);
    CHECK(count == 4);
    CHECK(memcmp(restored, values, sizeof(values)) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_DeltaWrite(output, values, 4, 8) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_DeltaRead(input, 8, restored, 3, &count) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

int main(void)
{
    testRunLength();
    testMoveToFront();
    testStreamDelta();
    testDelta();

    if (gFailures != 0)
    {
        printf("%d codec test(s) failed\n", gFailures);
        return 1;
    }
    printf("all codec tests passed\n");
    return 0;
}
