#include "dcp/dcp.h"
#include "dcp/codes/for.h"
#include "dcp/codes/bss.h"
#include "dcp/codes/alp.h"
#include "dcp/codes/fsst.h"
#include "dcp/codes/roaring.h"
#include "dcp/util/crc.h"
#include "dcp/util/sha.h"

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

static dcpU32 testFloatBits(float value)
{
    dcpU32 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static float testBitsFloat(dcpU32 bits)
{
    float value;

    value = 0.0f;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static dcpU64 testDoubleBits(double value)
{
    dcpU64 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static double testBitsDouble(dcpU64 bits)
{
    double value;

    value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void testCrc(void)
{
    static const dcpU8 digits[] = "123456789";
    static const dcpU8 phrase[] = "compression primitives";
    static const dcpU8 pattern[] = {0xAB, 0x3C};
    static const dcpU8 aligned[] = {0x12, 0x34, 0xFE, 0x7B};
    dcpU8 zeros[257];
    dcpU8 payload[12];
    DCP_Crc *crc;
    DCP_Crc *invalid;
    DCP_Crc *alt;
    dcpU64 result;
    dcpU64 other;
    dcpSize index;

    memset(zeros, 0, sizeof(zeros));
    for (index = 0; index < sizeof(payload); index++)
    {
        payload[index] = (dcpU8)(index * 37 + 11);
    }
    CHECK(DCP_CrcCreateCrc32(&crc, DCP_NULL) == DCP_OK);
    CHECK(DCP_CrcWidth(crc) == 32);
    CHECK(DCP_CrcPolynomial(crc) == 0x04C11DB7U);
    CHECK(DCP_CrcInitialValue(crc) == 0xFFFFFFFFU);
    CHECK(DCP_CrcReflectInput(crc) == DCP_TRUE);
    CHECK(DCP_CrcReflectOutput(crc) == DCP_TRUE);
    CHECK(DCP_CrcXorOut(crc) == 0xFFFFFFFFU);
    CHECK(DCP_CrcCompute(crc, DCP_NULL, 0, &result) == DCP_OK);
    CHECK(result == 0);
    CHECK(DCP_CrcCompute(crc, digits, sizeof(digits) - 1, &result) == DCP_OK);
    CHECK(result == 0xCBF43926U);
    CHECK(DCP_CrcCompute(crc, phrase, sizeof(phrase) - 1, &result) == DCP_OK);
    CHECK(result == 0x120C527DU);
    CHECK(DCP_CrcCompute(crc, zeros, sizeof(zeros), &result) == DCP_OK);
    CHECK(result == 0xB7BFA0CEU);
    DCP_CrcDestroy(crc);

    CHECK(DCP_CrcCreateFt8(&crc, DCP_NULL) == DCP_OK);
    CHECK(DCP_CrcWidth(crc) == 14);
    CHECK(DCP_CrcPolynomial(crc) == 0x2757U);
    CHECK(DCP_CrcInitialValue(crc) == 0);
    CHECK(DCP_CrcReflectInput(crc) == DCP_FALSE);
    CHECK(DCP_CrcReflectOutput(crc) == DCP_FALSE);
    CHECK(DCP_CrcXorOut(crc) == 0);
    CHECK(DCP_CrcCompute(crc, pattern, sizeof(pattern), &result) == DCP_OK);
    CHECK(result == 0x3F32U);
    CHECK(DCP_CrcCreate(&alt, 14, 0x6757U, 0, DCP_FALSE, DCP_FALSE, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_CrcPolynomial(alt) == 0x2757U);
    CHECK(DCP_CrcCompute(alt, pattern, sizeof(pattern), &result) == DCP_OK);
    CHECK(result == 0x3F32U);
    DCP_CrcDestroy(alt);
    CHECK(DCP_CrcComputeBits(crc, aligned, sizeof(aligned), sizeof(aligned) * 8, &result) ==
          DCP_OK);
    CHECK(DCP_CrcCompute(crc, aligned, sizeof(aligned), &other) == DCP_OK);
    CHECK(result == other);
    CHECK(DCP_CrcComputeBits(crc, payload, sizeof(payload), 77, &result) == DCP_OK);
    CHECK(result == 0x0D46U);
    CHECK(DCP_CrcComputeBits(crc, payload, sizeof(payload), 82, &result) == DCP_OK);
    CHECK(result == 0x12CBU);
    CHECK(DCP_CrcCompute(crc, DCP_NULL, 0, &result) == DCP_OK);
    CHECK(result == 0);
    DCP_CrcDestroy(crc);

    invalid = DCP_NULL;
    CHECK(DCP_CrcCreate(&invalid, 0, 1, 0, DCP_FALSE, DCP_FALSE, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(invalid == DCP_NULL);
    CHECK(DCP_CrcCreate(&invalid, 33, 1, 0, DCP_FALSE, DCP_FALSE, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcCreate(&invalid, 14, (dcpU64)-1, 0, DCP_FALSE, DCP_FALSE, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcCreate(&invalid, 14, 0x8000U, 0, DCP_FALSE, DCP_FALSE, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcCreate(&invalid, 14, 0, 0, DCP_FALSE, DCP_FALSE, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcCreate(&invalid, 14, 0x6757U, 0x4000U, DCP_FALSE, DCP_FALSE, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcCreate(&invalid, 14, 0x6757U, 0, DCP_FALSE, DCP_FALSE, 0x4000U, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcCreateCrc32(&crc, DCP_NULL) == DCP_OK);
    CHECK(DCP_CrcCompute(crc, DCP_NULL, 1, &result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcCompute(crc, aligned, sizeof(aligned), DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcComputeBits(crc, aligned, sizeof(aligned), sizeof(aligned) * 8 + 1, &result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CrcComputeBits(crc, DCP_NULL, 0, 1, &result) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_CrcDestroy(crc);
    DCP_CrcDestroy(DCP_NULL);
}

static void testSha256(void)
{
    static const char expectedEmpty[] =
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    static const char expectedAbc[] =
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    static const char expectedLong[] =
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1";
    static const char expectedPhrase[] =
        "24bbde2f5a01c80e9d72b6f845bb0bdee7e48c5844c763b5feccf3b8f454ceb1";
    static const char phrase[] = "compression primitives";
    static const char rangeInput[] = "range based sha-256";
    static const char longInput[] = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    dcpU8 digest[32];
    dcpU8 other[32];
    dcpU8 streamData[9000];
    dcpU8 wrong[32];
    char hex[65];
    char smallHex[64];
    DCP_BitInput *input;
    dcpBool matches;
    dcpSize index;

    for (index = 0; index < sizeof(streamData); index++)
    {
        streamData[index] = (dcpU8)(index * 13 + 7);
    }

    CHECK(DCP_Sha256Digest(DCP_NULL, 0, digest) == DCP_OK);
    CHECK(DCP_Sha256Hex(digest, 32, hex, sizeof(hex)) == DCP_OK);
    CHECK(strcmp(hex, expectedEmpty) == 0);
    CHECK(DCP_Sha256Digest((const dcpU8 *)"abc", 3, digest) == DCP_OK);
    CHECK(DCP_Sha256Hex(digest, 32, hex, sizeof(hex)) == DCP_OK);
    CHECK(strcmp(hex, expectedAbc) == 0);
    CHECK(DCP_Sha256Digest((const dcpU8 *)longInput, strlen(longInput), digest) == DCP_OK);
    CHECK(DCP_Sha256Hex(digest, 32, hex, sizeof(hex)) == DCP_OK);
    CHECK(strcmp(hex, expectedLong) == 0);
    CHECK(DCP_Sha256Digest((const dcpU8 *)phrase, strlen(phrase), digest) == DCP_OK);
    CHECK(DCP_Sha256Hex(digest, 32, hex, sizeof(hex)) == DCP_OK);
    CHECK(strcmp(hex, expectedPhrase) == 0);

    CHECK(DCP_Sha256DigestRange((const dcpU8 *)rangeInput, strlen(rangeInput), 0,
                                strlen(rangeInput), digest) == DCP_OK);
    CHECK(DCP_Sha256Digest((const dcpU8 *)rangeInput, strlen(rangeInput), other) == DCP_OK);
    CHECK(DCP_Sha256Matches(digest, other, 32, &matches) == DCP_OK);
    CHECK(matches == DCP_TRUE);
    CHECK(DCP_Sha256DigestRange((const dcpU8 *)rangeInput, strlen(rangeInput), 6, 5, digest) ==
          DCP_OK);
    CHECK(DCP_Sha256Digest((const dcpU8 *)"based", 5, other) == DCP_OK);
    CHECK(DCP_Sha256Matches(digest, other, 32, &matches) == DCP_OK);
    CHECK(matches == DCP_TRUE);
    memcpy(wrong, other, sizeof(wrong));
    wrong[0] = (dcpU8)(wrong[0] ^ 0x01);
    CHECK(DCP_Sha256Matches(wrong, other, 32, &matches) == DCP_OK);
    CHECK(matches == DCP_FALSE);
    CHECK(DCP_Sha256Hex(digest, 32, smallHex, sizeof(smallHex)) == DCP_ERROR_BUFFER_TOO_SMALL);

    CHECK(DCP_Sha256Digest(streamData, sizeof(streamData), digest) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, streamData, sizeof(streamData)) == DCP_OK);
    CHECK(DCP_Sha256DigestStream(input, sizeof(streamData), other) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_Sha256Matches(digest, other, 32, &matches) == DCP_OK);
    CHECK(matches == DCP_TRUE);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_Sha256DigestStream(input, 0, other) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_Sha256Digest(DCP_NULL, 0, digest) == DCP_OK);
    CHECK(DCP_Sha256Matches(digest, other, 32, &matches) == DCP_OK);
    CHECK(matches == DCP_TRUE);
    CHECK(DCP_CreateByteArrayBitInput(&input, streamData, 1) == DCP_OK);
    CHECK(DCP_Sha256DigestStream(input, 2, other) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_Sha256Digest(DCP_NULL, 1, digest) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Sha256Digest((const dcpU8 *)"x", 1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Sha256DigestRange((const dcpU8 *)"abc", 3, 1, 3, digest) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Sha256DigestRange((const dcpU8 *)"abc", 3, 0, 4, digest) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Sha256DigestStream(DCP_NULL, 0, digest) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Sha256Hex(DCP_NULL, 32, hex, sizeof(hex)) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Sha256Hex(digest, 32, DCP_NULL, sizeof(hex)) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Sha256Matches(DCP_NULL, other, 32, &matches) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Sha256Matches(other, other, 32, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testForIntsRoundTrip(const dcpI32 *values, dcpSize length, dcpI32 blockSize)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI32 restored[16];
    dcpSize count;
    dcpSize index;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ForWriteInts(output, values, length, blockSize) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 99;
    CHECK(DCP_ForReadInts(input, restored, 16, &count) == DCP_OK);
    CHECK(count == length);
    for (index = 0; index < length; index++)
    {
        CHECK(restored[index] == values[index]);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testForLongsRoundTrip(const dcpI64 *values, dcpSize length, dcpI32 blockSize)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI64 restored[16];
    dcpSize count;
    dcpSize index;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ForWriteLongs(output, values, length, blockSize) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 99;
    CHECK(DCP_ForReadLongs(input, restored, 16, &count) == DCP_OK);
    CHECK(count == length);
    for (index = 0; index < length; index++)
    {
        CHECK(restored[index] == values[index]);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testFor(void)
{
    static const dcpI32 intValues[] = {100, 101, 101, 105, -50, 0, 2147483647, -2147483647 - 1};
    static const dcpI64 longValues[] = {1000, 1001, 1001, 1002, 1005, 1010, 1000000, 1000005};
    static const dcpI64 negativeValues[] = {-50, -49, -48, -10, 0, 20};
    static const dcpI64 overflowValues[] = {DCP_I64_MIN, DCP_I64_MAX};
    static const dcpI32 blocks[] = {0, 1, 3, 128};
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI32 restoredInts[8];
    dcpI64 restoredLongs[8];
    dcpSize count;
    dcpSize blockIndex;

    for (blockIndex = 0; blockIndex < sizeof(blocks) / sizeof(blocks[0]); blockIndex++)
    {
        testForIntsRoundTrip(intValues, 8, blocks[blockIndex]);
        testForLongsRoundTrip(longValues, 8, blocks[blockIndex]);
        testForLongsRoundTrip(negativeValues, 6, blocks[blockIndex]);
    }
    testForIntsRoundTrip(intValues, 0, 0);
    testForLongsRoundTrip(longValues, 0, 0);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ForWriteInts(output, intValues, 8, 3) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ForReadInts(input, restoredInts, 7, &count) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ForWriteLongs(output, overflowValues, 2, 0) == DCP_ERROR_OVERFLOW);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 7) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 8, 33) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ForReadInts(input, restoredInts, 8, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 64, 7) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 8, 64) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ForReadLongs(input, restoredLongs, 8, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    {
        static const dcpU8 truncated[] = {0x00, 0x00, 0x01};
        CHECK(DCP_CreateByteArrayBitInput(&input, truncated, sizeof(truncated)) == DCP_OK);
        CHECK(DCP_ForReadInts(input, restoredInts, 8, &count) == DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitInput(input);
    }
    CHECK(DCP_ForWriteInts(DCP_NULL, intValues, 8, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ForReadInts(DCP_NULL, restoredInts, 8, &count) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testByteStreamSplit(void)
{
    static const dcpU32 floatBits[] = {0x00000000U, 0x80000000U, 0x3FC00000U,
                                       0x7FC00001U, 0x7F800000U, 0xC1440000U};
    static const dcpU64 doubleBits[] = {(((dcpU64)0x00000000U << 32) | (dcpU64)0x00000000U),
                                        (((dcpU64)0x80000000U << 32) | (dcpU64)0x00000000U),
                                        (((dcpU64)0x400921FBU << 32) | (dcpU64)0x54442D18U),
                                        (((dcpU64)0x7FF80000U << 32) | (dcpU64)0x00000001U),
                                        (((dcpU64)0xFFF00000U << 32) | (dcpU64)0x00000000U),
                                        (((dcpU64)0x40450A00U << 32) | (dcpU64)0x00000000U)};
    static const dcpU32 oneFloat[] = {0x3F800000U};
    static const dcpU8 expectedFloatBytes[] = {0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x80, 0x3F};
    static const dcpU64 oneDouble[] = {(((dcpU64)0x3FF00000U << 32) | (dcpU64)0x00000000U)};
    static const dcpU8 expectedDoubleBytes[] = {0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
                                                0x00, 0x00, 0x00, 0x00, 0xF0, 0x3F};
    static const dcpU8 zeroHeader[] = {0x00, 0x00, 0x00, 0x00};
    static const dcpU8 malformedHeader[] = {0x80, 0x00, 0x00, 0x00};
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU32 restoredFloats[8];
    dcpU64 restoredDoubles[8];
    dcpSize count;
    dcpSize index;
    dcpU64 threeBits;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ByteStreamSplitWriteFloats(output, floatBits, 6) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ByteStreamSplitReadFloats(input, restoredFloats, 8, &count) == DCP_OK);
    CHECK(count == 6);
    for (index = 0; index < 6; index++)
    {
        CHECK(restoredFloats[index] == floatBits[index]);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ByteStreamSplitWriteDoubles(output, doubleBits, 6) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ByteStreamSplitReadDoubles(input, restoredDoubles, 8, &count) == DCP_OK);
    CHECK(count == 6);
    for (index = 0; index < 6; index++)
    {
        CHECK(restoredDoubles[index] == doubleBits[index]);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ByteStreamSplitWriteFloats(output, oneFloat, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == sizeof(expectedFloatBytes));
    CHECK(memcmp(DCP_BitOutputData(output), expectedFloatBytes, sizeof(expectedFloatBytes)) == 0);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ByteStreamSplitWriteDoubles(output, oneDouble, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == sizeof(expectedDoubleBytes));
    CHECK(memcmp(DCP_BitOutputData(output), expectedDoubleBytes, sizeof(expectedDoubleBytes)) == 0);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ByteStreamSplitWriteFloats(output, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == sizeof(zeroHeader));
    CHECK(memcmp(DCP_BitOutputData(output), zeroHeader, sizeof(zeroHeader)) == 0);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ByteStreamSplitReadFloats(input, restoredFloats, 8, &count) == DCP_OK);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformedHeader, sizeof(malformedHeader)) == DCP_OK);
    CHECK(DCP_ByteStreamSplitReadFloats(input, restoredFloats, 8, &count) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ByteStreamSplitWriteDoubles(output, doubleBits, 2) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ByteStreamSplitReadDoubles(input, restoredDoubles, 1, &count) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, expectedFloatBytes, 4) == DCP_OK);
    CHECK(DCP_ByteStreamSplitReadFloats(input, restoredFloats, 8, &count) ==
          DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 3, 5) == DCP_OK);
    CHECK(DCP_ByteStreamSplitWriteFloats(output, floatBits, 2) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_BitInputReadBits64(input, 3, &threeBits) == DCP_OK);
    CHECK(threeBits == 5);
    CHECK(DCP_ByteStreamSplitReadFloats(input, restoredFloats, 8, &count) == DCP_OK);
    CHECK(count == 2);
    CHECK(restoredFloats[0] == floatBits[0]);
    CHECK(restoredFloats[1] == floatBits[1]);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_ByteStreamSplitWriteFloats(DCP_NULL, floatBits, 2) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ByteStreamSplitReadFloats(DCP_NULL, restoredFloats, 8, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testAlp(void)
{
    double doubles[7];
    double restoredDoubles[7];
    float floats[6];
    float restoredFloats[6];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;
    dcpSize index;
    float dummyFloat;

    doubles[0] = 12.34;
    doubles[1] = 56.78;
    doubles[2] = -0.0;
    doubles[3] = 100.0;
    doubles[4] = testBitsDouble((((dcpU64)0x7FF80000U << 32) | (dcpU64)0x00000005U));
    doubles[5] = testBitsDouble((((dcpU64)0x7FF00000U << 32) | (dcpU64)0x00000000U));
    doubles[6] = 0.0001;
    floats[0] = 1.25f;
    floats[1] = -3.5f;
    floats[2] = 0.0f;
    floats[3] = 100000.0f;
    floats[4] = testBitsFloat(0x7FC00005U);
    floats[5] = testBitsFloat(0xFF800000U);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_AlpWriteDoubles(output, doubles, 7) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_AlpReadDoubles(input, restoredDoubles, 7, &count) == DCP_OK);
    CHECK(count == 7);
    for (index = 0; index < 7; index++)
    {
        CHECK(testDoubleBits(restoredDoubles[index]) == testDoubleBits(doubles[index]));
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_AlpWriteFloats(output, floats, 6) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_AlpReadFloats(input, restoredFloats, 6, &count) == DCP_OK);
    CHECK(count == 6);
    for (index = 0; index < 6; index++)
    {
        CHECK(testFloatBits(restoredFloats[index]) == testFloatBits(floats[index]));
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_AlpWriteDoubles(output, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_AlpReadDoubles(input, restoredDoubles, 7, &count) == DCP_OK);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 8, 19) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_AlpReadDoubles(input, restoredDoubles, 7, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_AlpWriteFloats(output, floats, 2) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_AlpReadFloats(input, &dummyFloat, 0, &count) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_AlpReadDoubles(DCP_NULL, restoredDoubles, 7, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AlpWriteDoubles(DCP_NULL, doubles, 7) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testFsst(void)
{
    static const dcpU8 smallA[] = {'a'};
    static const dcpU8 smallAbc[] = {'a', 'b', 'c', 'a', 'b', 'c', 'a', 'b', 'c'};
    static const dcpU8 malformedCode[] = {0x00, 0x00};
    static const dcpU8 malformedLength[] = {0x01, 0x05};
    static const dcpU8 truncated[] = {0x01, 0x01};
    dcpU8 repeated[512];
    dcpU8 allBytes[1024];
    DCP_BitOutput *encoded;
    DCP_BitInput *input;
    DCP_BitOutput *output;
    dcpSize index;
    dcpSize inputLength;

    for (index = 0; index < sizeof(repeated); index++)
    {
        repeated[index] = (dcpU8)("columnar data "[index % 14]);
    }
    for (index = 0; index < sizeof(allBytes); index++)
    {
        allBytes[index] = (dcpU8)(index % 256);
    }

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_FsstEncode(encoded, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_FsstEncode(encoded, input, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_FsstDecode(input, output, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    {
        static const dcpU8 *inputs[2];
        static const dcpSize lengths[2] = {1, 9};
        dcpSize caseIndex;

        inputs[0] = smallA;
        inputs[1] = smallAbc;
        for (caseIndex = 0; caseIndex < 2; caseIndex++)
        {
            inputLength = lengths[caseIndex];
            CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
            CHECK(DCP_CreateByteArrayBitInput(&input, inputs[caseIndex], inputLength) == DCP_OK);
            CHECK(DCP_FsstEncode(encoded, input, inputLength, DCP_NULL) == DCP_OK);
            CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
            DCP_DestroyBitInput(input);
            CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
            CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded),
                                              DCP_BitOutputSize(encoded)) == DCP_OK);
            CHECK(DCP_FsstDecode(input, output, inputLength, DCP_NULL) == DCP_OK);
            CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
            CHECK(DCP_BitOutputSize(output) == inputLength);
            CHECK(memcmp(DCP_BitOutputData(output), inputs[caseIndex], inputLength) == 0);
            DCP_DestroyBitInput(input);
            DCP_DestroyBitOutput(output);
            DCP_DestroyBitOutput(encoded);
        }
    }

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, repeated, sizeof(repeated)) == DCP_OK);
    CHECK(DCP_FsstEncode(encoded, input, sizeof(repeated), DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) < sizeof(repeated));
    DCP_DestroyBitInput(input);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_FsstDecode(input, output, sizeof(repeated), DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == sizeof(repeated));
    CHECK(memcmp(DCP_BitOutputData(output), repeated, sizeof(repeated)) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, allBytes, sizeof(allBytes)) == DCP_OK);
    CHECK(DCP_FsstEncode(encoded, input, sizeof(allBytes), DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_FsstDecode(input, output, sizeof(allBytes), DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == sizeof(allBytes));
    CHECK(memcmp(DCP_BitOutputData(output), allBytes, sizeof(allBytes)) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformedCode, sizeof(malformedCode)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_FsstDecode(input, output, 1, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformedLength, sizeof(malformedLength)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_FsstDecode(input, output, 1, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, truncated, sizeof(truncated)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_FsstDecode(input, output, 1, DCP_NULL) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_FsstDecode(DCP_NULL, DCP_NULL, 1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

static void checkRoaringRoundTrip(const DCP_RoaringBitmap *bitmap)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_RoaringBitmap *decoded;
    dcpU32 expected[8192];
    dcpU32 actual[8192];
    dcpSize expectedCount;
    dcpSize actualCount;
    dcpU64 expectedCardinality;
    dcpU64 actualCardinality;

    CHECK(DCP_RoaringBitmapCardinality(bitmap, &expectedCardinality) == DCP_OK);
    CHECK(DCP_RoaringBitmapToArray(bitmap, expected, 8192, &expectedCount) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_RoaringBitmapWrite(output, bitmap) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_RoaringBitmapRead(&decoded, input, DCP_NULL) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(decoded != DCP_NULL);
    CHECK(DCP_RoaringBitmapCardinality(decoded, &actualCardinality) == DCP_OK);
    CHECK(actualCardinality == expectedCardinality);
    CHECK(DCP_RoaringBitmapToArray(decoded, actual, 8192, &actualCount) == DCP_OK);
    CHECK(actualCount == expectedCount);
    CHECK(memcmp(actual, expected, expectedCount * sizeof(dcpU32)) == 0);
    DCP_RoaringBitmapDestroy(decoded);
}

static void testRoaring(void)
{
    static const dcpU32 boundaries[] = {
        0, 1, 65535, 65536, 65537, 0x10000U, 0x12345678U, 0x80000000U, 0x7FFFFFFFU, 0xFFFFFFFFU};
    DCP_RoaringBitmap *bitmap;
    DCP_RoaringBitmap *decoded;
    DCP_RoaringBitmap *other;
    DCP_RoaringBitmap *unionBitmap;
    DCP_RoaringBitmap *intersection;
    DCP_RoaringBitmap *xorBitmap;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU32 values[128];
    dcpSize count;
    dcpU64 cardinality;
    dcpBool flag;
    dcpSize index;
    dcpSize value;

    CHECK(DCP_RoaringBitmapCreate(&bitmap, DCP_NULL) == DCP_OK);
    CHECK(DCP_RoaringBitmapIsEmpty(bitmap) == DCP_TRUE);
    CHECK(DCP_RoaringBitmapCardinality(bitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 0);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 0) == DCP_OK);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 65535) == DCP_OK);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 65536) == DCP_OK);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 0xFFFFFFFFU) == DCP_OK);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 65535) == DCP_OK);
    CHECK(DCP_RoaringBitmapCardinality(bitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 4);
    CHECK(DCP_RoaringBitmapContains(bitmap, 0, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(bitmap, 65535, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(bitmap, 65536, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(bitmap, 0xFFFFFFFFU, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(bitmap, 1, &flag) == DCP_OK);
    CHECK(flag == DCP_FALSE);
    CHECK(DCP_RoaringBitmapToArray(bitmap, values, 16, &count) == DCP_OK);
    CHECK(count == 4);
    CHECK(values[0] == 0 && values[1] == 65535 && values[2] == 65536 && values[3] == 0xFFFFFFFFU);
    CHECK(DCP_RoaringBitmapRemove(bitmap, 65535, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapRemove(bitmap, 65535, &flag) == DCP_OK);
    CHECK(flag == DCP_FALSE);
    CHECK(DCP_RoaringBitmapCardinality(bitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 3);
    CHECK(DCP_RoaringBitmapClear(bitmap) == DCP_OK);
    CHECK(DCP_RoaringBitmapIsEmpty(bitmap) == DCP_TRUE);
    checkRoaringRoundTrip(bitmap);
    DCP_RoaringBitmapDestroy(bitmap);

    CHECK(DCP_RoaringBitmapCreate(&bitmap, DCP_NULL) == DCP_OK);
    for (value = 0; value < 5000; value++)
    {
        CHECK(DCP_RoaringBitmapAdd(bitmap, (dcpU32)value) == DCP_OK);
    }
    CHECK(DCP_RoaringBitmapCardinality(bitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 5000);
    CHECK(DCP_RoaringBitmapContains(bitmap, 4999, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    checkRoaringRoundTrip(bitmap);
    for (value = 0; value < 4900; value++)
    {
        CHECK(DCP_RoaringBitmapRemove(bitmap, (dcpU32)value, &flag) == DCP_OK);
        CHECK(flag == DCP_TRUE);
    }
    CHECK(DCP_RoaringBitmapCardinality(bitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 100);
    CHECK(DCP_RoaringBitmapToArray(bitmap, values, 128, &count) == DCP_OK);
    CHECK(count == 100);
    CHECK(values[0] == 4900 && values[99] == 4999);
    checkRoaringRoundTrip(bitmap);
    DCP_RoaringBitmapDestroy(bitmap);

    CHECK(DCP_RoaringBitmapCreate(&bitmap, DCP_NULL) == DCP_OK);
    for (index = 0; index < sizeof(boundaries) / sizeof(boundaries[0]); index++)
    {
        CHECK(DCP_RoaringBitmapAdd(bitmap, boundaries[index]) == DCP_OK);
    }
    CHECK(DCP_RoaringBitmapCardinality(bitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 9);
    checkRoaringRoundTrip(bitmap);
    DCP_RoaringBitmapDestroy(bitmap);

    CHECK(DCP_RoaringBitmapCreate(&bitmap, DCP_NULL) == DCP_OK);
    CHECK(DCP_RoaringBitmapCreate(&other, DCP_NULL) == DCP_OK);
    for (value = 0; value < 100; value++)
    {
        CHECK(DCP_RoaringBitmapAdd(bitmap, (dcpU32)value) == DCP_OK);
    }
    for (value = 50; value < 150; value++)
    {
        CHECK(DCP_RoaringBitmapAdd(other, (dcpU32)value) == DCP_OK);
    }
    CHECK(DCP_RoaringBitmapCreate(&unionBitmap, DCP_NULL) == DCP_OK);
    for (value = 0; value < 100; value++)
    {
        CHECK(DCP_RoaringBitmapAdd(unionBitmap, (dcpU32)value) == DCP_OK);
    }
    CHECK(DCP_RoaringBitmapOr(unionBitmap, other) == DCP_OK);
    CHECK(DCP_RoaringBitmapCardinality(unionBitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 150);
    CHECK(DCP_RoaringBitmapContains(unionBitmap, 0, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(unionBitmap, 149, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    DCP_RoaringBitmapDestroy(unionBitmap);

    CHECK(DCP_RoaringBitmapCreate(&intersection, DCP_NULL) == DCP_OK);
    for (value = 0; value < 100; value++)
    {
        CHECK(DCP_RoaringBitmapAdd(intersection, (dcpU32)value) == DCP_OK);
    }
    CHECK(DCP_RoaringBitmapAnd(intersection, other) == DCP_OK);
    CHECK(DCP_RoaringBitmapCardinality(intersection, &cardinality) == DCP_OK);
    CHECK(cardinality == 50);
    CHECK(DCP_RoaringBitmapContains(intersection, 50, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(intersection, 99, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(intersection, 100, &flag) == DCP_OK);
    CHECK(flag == DCP_FALSE);
    DCP_RoaringBitmapDestroy(intersection);

    CHECK(DCP_RoaringBitmapCreate(&xorBitmap, DCP_NULL) == DCP_OK);
    for (value = 0; value < 100; value++)
    {
        CHECK(DCP_RoaringBitmapAdd(xorBitmap, (dcpU32)value) == DCP_OK);
    }
    CHECK(DCP_RoaringBitmapXor(xorBitmap, other) == DCP_OK);
    CHECK(DCP_RoaringBitmapCardinality(xorBitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 100);
    CHECK(DCP_RoaringBitmapContains(xorBitmap, 0, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(xorBitmap, 149, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(xorBitmap, 75, &flag) == DCP_OK);
    CHECK(flag == DCP_FALSE);
    DCP_RoaringBitmapDestroy(xorBitmap);
    DCP_RoaringBitmapDestroy(other);
    DCP_RoaringBitmapDestroy(bitmap);

    CHECK(DCP_RoaringBitmapCreate(&bitmap, DCP_NULL) == DCP_OK);
    CHECK(DCP_RoaringBitmapCreate(&other, DCP_NULL) == DCP_OK);
    for (value = 0; value < 6000; value++)
    {
        CHECK(DCP_RoaringBitmapAdd(bitmap, (dcpU32)value) == DCP_OK);
    }
    for (value = 3000; value < 9000; value++)
    {
        CHECK(DCP_RoaringBitmapAdd(other, (dcpU32)value) == DCP_OK);
    }
    CHECK(DCP_RoaringBitmapAnd(bitmap, other) == DCP_OK);
    CHECK(DCP_RoaringBitmapCardinality(bitmap, &cardinality) == DCP_OK);
    CHECK(cardinality == 3000);
    CHECK(DCP_RoaringBitmapContains(bitmap, 3000, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(bitmap, 5999, &flag) == DCP_OK);
    CHECK(flag == DCP_TRUE);
    CHECK(DCP_RoaringBitmapContains(bitmap, 2999, &flag) == DCP_OK);
    CHECK(flag == DCP_FALSE);
    CHECK(DCP_RoaringBitmapContains(bitmap, 6000, &flag) == DCP_OK);
    CHECK(flag == DCP_FALSE);
    DCP_RoaringBitmapDestroy(other);
    DCP_RoaringBitmapDestroy(bitmap);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 65537) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    decoded = DCP_NULL;
    CHECK(DCP_RoaringBitmapRead(&decoded, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    CHECK(decoded == DCP_NULL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 16, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(output, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 4097) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    decoded = DCP_NULL;
    CHECK(DCP_RoaringBitmapRead(&decoded, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 16, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(output, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 65537) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    decoded = DCP_NULL;
    CHECK(DCP_RoaringBitmapRead(&decoded, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    decoded = DCP_NULL;
    CHECK(DCP_RoaringBitmapRead(&decoded, input, DCP_NULL) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 16, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(output, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    for (index = 0; index < 1024; index++)
    {
        CHECK(DCP_BitOutputWriteBits64(output, 64, 0) == DCP_OK);
    }
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    decoded = DCP_NULL;
    CHECK(DCP_RoaringBitmapRead(&decoded, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_RoaringBitmapCreate(&bitmap, DCP_NULL) == DCP_OK);
    CHECK(DCP_RoaringBitmapToArray(bitmap, values, 1, &count) == DCP_OK);
    CHECK(count == 0);
    CHECK(DCP_RoaringBitmapContains(DCP_NULL, 0, &flag) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RoaringBitmapAdd(DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RoaringBitmapRemove(bitmap, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RoaringBitmapRead(DCP_NULL, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_RoaringBitmapDestroy(bitmap);
    DCP_RoaringBitmapDestroy(DCP_NULL);
}

int main(void)
{
    testCrc();
    testSha256();
    testFor();
    testByteStreamSplit();
    testAlp();
    testFsst();
    testRoaring();

    if (gFailures != 0)
    {
        printf("%d columnar test(s) failed\n", gFailures);
        return 1;
    }
    printf("all columnar tests passed\n");
    return 0;
}
