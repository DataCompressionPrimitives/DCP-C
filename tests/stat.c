#include "dcp/dcp.h"
#include "dcp/codes/huffman.h"
#include "dcp/codes/shanfan.h"
#include "dcp/codes/canon.h"
#include "dcp/codes/tunstall.h"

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

typedef DCP_Status (*EncodeFn)(DCP_BitOutput *, DCP_BitInput *, dcpSize);
typedef DCP_Status (*DecodeFn)(DCP_BitInput *, DCP_BitOutput *, dcpSize);

static void checkRoundTrip(EncodeFn encodeFn, DecodeFn decodeFn, const dcpU8 *input, dcpSize length)
{
    DCP_BitInput *inputStream;
    DCP_BitOutput *encoded;
    DCP_BitOutput *decoded;
    DCP_BitInput *decodeStream;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = encodeFn(encoded, inputStream, length);
    if (status != DCP_OK)
    {
        printf("encode status %d\n", (int)status);
    }
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(inputStream);

    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&decodeStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    status = decodeFn(decodeStream, decoded, length);
    if (status != DCP_OK)
    {
        printf("decode status %d\n", (int)status);
    }
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, length) == 0);
    }
    DCP_DestroyBitInput(decodeStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static dcpSize measureEncodedLength(EncodeFn encodeFn, const dcpU8 *input, dcpSize length)
{
    DCP_BitInput *inputStream;
    DCP_BitOutput *encoded;
    dcpSize result;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = encodeFn(encoded, inputStream, length);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    result = DCP_BitOutputSize(encoded);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(encoded);
    return result;
}

static void checkExact(EncodeFn encodeFn, const dcpU8 *input, dcpSize length, const dcpU8 *expected,
                       dcpSize expectedLength)
{
    DCP_BitInput *inputStream;
    DCP_BitOutput *encoded;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = encodeFn(encoded, inputStream, length);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == expectedLength);
    if (DCP_BitOutputSize(encoded) == expectedLength && expectedLength != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(encoded), expected, expectedLength) == 0);
    }
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(encoded);
}

static void testHuffman(void)
{
    static const dcpU8 empty[1] = {0};
    static const dcpU8 singleSource[1] = {'A'};
    static const dcpU8 ab[2] = {'A', 'B'};
    static const dcpU8 expectedAb[3] = {0x90, 0x48, 0x48};
    static const dcpU8 aaa[3] = {'A', 'A', 'A'};
    static const dcpU8 expectedAaa[2] = {0x20, 0x80};
    static const dcpU8 text[] = "Data compression primitives make large data systems practical. "
                                "Data compression primitives are reusable and readable. "
                                "aaaaaaaaaaaaaaaabbbbbbbbccccddeefg";
    static const dcpU8 truncated[1] = {0x90};
    static const dcpU8 malformed[40] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    dcpU8 single[1000];
    dcpU8 skewed[5000];
    dcpU8 allBytes[256 * 7];
    dcpSize index;
    dcpSize encodedLength;
    DCP_BitInput *input;
    DCP_BitOutput *output;

    for (index = 0; index < sizeof(single); index++)
    {
        single[index] = 'A';
    }
    for (index = 0; index < sizeof(skewed); index++)
    {
        skewed[index] = 0;
    }
    for (index = 0; index < 50; index++)
    {
        skewed[index * 97] = (dcpU8)(index % 5 + 1);
    }
    for (index = 0; index < sizeof(allBytes); index++)
    {
        allBytes[index] = (dcpU8)(index % 256);
    }

    checkRoundTrip(DCP_HuffmanEncode, DCP_HuffmanDecode, empty, 0);
    checkRoundTrip(DCP_HuffmanEncode, DCP_HuffmanDecode, singleSource, 1);
    checkRoundTrip(DCP_HuffmanEncode, DCP_HuffmanDecode, ab, sizeof(ab));
    checkRoundTrip(DCP_HuffmanEncode, DCP_HuffmanDecode, text, sizeof(text) - 1);
    checkRoundTrip(DCP_HuffmanEncode, DCP_HuffmanDecode, single, sizeof(single));
    checkRoundTrip(DCP_HuffmanEncode, DCP_HuffmanDecode, skewed, sizeof(skewed));
    checkRoundTrip(DCP_HuffmanEncode, DCP_HuffmanDecode, allBytes, sizeof(allBytes));

    checkExact(DCP_HuffmanEncode, ab, sizeof(ab), expectedAb, sizeof(expectedAb));
    checkExact(DCP_HuffmanEncode, aaa, sizeof(aaa), expectedAaa, sizeof(expectedAaa));

    encodedLength = measureEncodedLength(DCP_HuffmanEncode, single, sizeof(single));
    CHECK(encodedLength < sizeof(single));
    encodedLength = measureEncodedLength(DCP_HuffmanEncode, text, sizeof(text) - 1);
    CHECK(encodedLength < sizeof(text) - 1);
    encodedLength = measureEncodedLength(DCP_HuffmanEncode, skewed, sizeof(skewed));
    CHECK(encodedLength < sizeof(skewed) / 4);

    CHECK(DCP_CreateByteArrayBitInput(&input, truncated, sizeof(truncated)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_HuffmanDecode(input, output, 2) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformed, sizeof(malformed)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_HuffmanDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_HuffmanEncode(DCP_NULL, input, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_HuffmanDecode(DCP_NULL, output, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_HuffmanEncode(output, DCP_NULL, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_HuffmanDecode(input, DCP_NULL, 1) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testShannonFano(void)
{
    static const dcpU8 empty[1] = {0};
    static const dcpU8 singleSource[1] = {'A'};
    static const dcpU8 ab[2] = {'A', 'B'};
    static const dcpU8 expectedAb[3] = {0x90, 0x48, 0x48};
    static const dcpU8 aaa[3] = {'A', 'A', 'A'};
    static const dcpU8 expectedAaa[2] = {0x20, 0x80};
    static const dcpU8 text[] = "Data compression primitives make large data systems practical. "
                                "Data compression primitives are reusable and readable. "
                                "aaaaaaaaaaaaaaaabbbbbbbbccccddeefg";
    static const dcpU8 malformed[40] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    dcpU8 single[1000];
    dcpU8 skewed[5000];
    dcpU8 allBytes[256 * 7];
    dcpSize index;
    dcpSize encodedLength;
    DCP_BitInput *input;
    DCP_BitOutput *output;

    for (index = 0; index < sizeof(single); index++)
    {
        single[index] = 'A';
    }
    for (index = 0; index < sizeof(skewed); index++)
    {
        skewed[index] = 0;
    }
    for (index = 0; index < 50; index++)
    {
        skewed[index * 97] = (dcpU8)(index % 5 + 1);
    }
    for (index = 0; index < sizeof(allBytes); index++)
    {
        allBytes[index] = (dcpU8)(index % 256);
    }

    checkRoundTrip(DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, empty, 0);
    checkRoundTrip(DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, singleSource, 1);
    checkRoundTrip(DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, ab, sizeof(ab));
    checkRoundTrip(DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, text, sizeof(text) - 1);
    checkRoundTrip(DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, single, sizeof(single));
    checkRoundTrip(DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, skewed, sizeof(skewed));
    checkRoundTrip(DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, allBytes, sizeof(allBytes));

    checkExact(DCP_ShannonFanoEncode, ab, sizeof(ab), expectedAb, sizeof(expectedAb));
    checkExact(DCP_ShannonFanoEncode, aaa, sizeof(aaa), expectedAaa, sizeof(expectedAaa));

    encodedLength = measureEncodedLength(DCP_ShannonFanoEncode, single, sizeof(single));
    CHECK(encodedLength < sizeof(single));
    encodedLength = measureEncodedLength(DCP_ShannonFanoEncode, text, sizeof(text) - 1);
    CHECK(encodedLength < sizeof(text) - 1);
    encodedLength = measureEncodedLength(DCP_ShannonFanoEncode, skewed, sizeof(skewed));
    CHECK(encodedLength < sizeof(skewed) / 4);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformed, sizeof(malformed)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ShannonFanoDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testCanonical(void)
{
    static const dcpU8 empty[1] = {0};
    static const dcpU8 singleSource[1] = {42};
    static const dcpU8 text[] = "canonical huffman canonical huffman canonical huffman";
    static const dcpU8 abra[4] = {'A', 'B', 'R', 'A'};
    static const dcpU8 expectedAbra[14] = {0x00, 0x00, 0x00, 0x03, 0x41, 0x00, 0x01,
                                           0x42, 0x00, 0x02, 0x52, 0x00, 0x02, 0x58};
    static const dcpU8 expectedSingle[8] = {0x00, 0x00, 0x00, 0x01, 0x2A, 0x00, 0x01, 0x00};
    static const dcpU8 malformedCount0[4] = {0x00, 0x00, 0x00, 0x00};
    static const dcpU8 malformedCount257[4] = {0x00, 0x00, 0x01, 0x01};
    static const dcpU8 malformedLength0[7] = {0x00, 0x00, 0x00, 0x01, 0x2A, 0x00, 0x00};
    static const dcpU8 truncatedHeader[3] = {0x00, 0x00, 0x00};
    static const dcpU8 truncatedPayload[7] = {0x00, 0x00, 0x00, 0x01, 0x2A, 0x00, 0x01};
    static const dcpI32 tableSymbols[3] = {1, 2, 3};
    static const dcpU64 tableWeights[3] = {5, 1, 1};
    static const dcpI32 badLengthSymbols[3] = {1, 2, 3};
    static const dcpU32 badLengths[3] = {1, 1, 1};
    static const dcpI32 duplicateSymbols[2] = {1, 1};
    static const dcpU64 duplicateWeights[2] = {1, 1};
    static const dcpU64 zeroWeight[1] = {0};
    static const dcpI32 oneSymbol[1] = {1};
    dcpU32 lengthOne;
    dcpU32 lengthTwo;
    dcpU32 lengthThree;
    dcpU32 maximumLength;
    dcpU32 codeLength;
    dcpI32 symbolValue;
    dcpU8 allBytes[256];
    dcpU8 repeated[4000];
    dcpU8 randomData[512];
    dcpU32 state;
    dcpSize index;
    dcpSize encodedLength;
    DCP_CanonicalHuffmanTable table;
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_BitOutput *encoded;

    CHECK(DCP_CanonicalHuffmanBuild(tableSymbols, tableWeights, 3, 16, &table) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanSymbolCount(&table) == 3);
    CHECK(DCP_CanonicalHuffmanCodeLength(&table, 1, &lengthOne) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanCodeLength(&table, 2, &lengthTwo) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanCodeLength(&table, 3, &lengthThree) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanMaximumLength(&table, &maximumLength) == DCP_OK);
    CHECK(lengthOne <= lengthTwo);
    CHECK(lengthTwo == lengthThree);
    CHECK(maximumLength <= 16);
    CHECK(DCP_CanonicalHuffmanSymbolAt(&table, 0, &symbolValue) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanLengthAt(&table, 0, &codeLength) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanCodeLength(&table, 99, &codeLength) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CanonicalHuffmanFromLengths(badLengthSymbols, badLengths, 3, &table) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CanonicalHuffmanBuild(duplicateSymbols, duplicateWeights, 2, 16, &table) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CanonicalHuffmanBuild(oneSymbol, zeroWeight, 1, 16, &table) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CanonicalHuffmanBuild(oneSymbol, zeroWeight, 0, 16, &table) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CanonicalHuffmanBuild(oneSymbol, zeroWeight, 1, 0, &table) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CanonicalHuffmanBuild(oneSymbol, zeroWeight, 1, 63, &table) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CanonicalHuffmanBuild(DCP_NULL, tableWeights, 3, 16, &table) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CanonicalHuffmanSymbolCount(DCP_NULL) == 0);

    for (index = 0; index < sizeof(allBytes); index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    for (index = 0; index < sizeof(repeated); index++)
    {
        repeated[index] = 'z';
    }
    state = 7;
    for (index = 0; index < sizeof(randomData); index++)
    {
        state = state * 1664525U + 1013904223U;
        randomData[index] = (dcpU8)(state >> 24);
    }

    checkRoundTrip(DCP_CanonicalHuffmanEncode, DCP_CanonicalHuffmanDecode, empty, 0);
    checkRoundTrip(DCP_CanonicalHuffmanEncode, DCP_CanonicalHuffmanDecode, singleSource, 1);
    checkRoundTrip(DCP_CanonicalHuffmanEncode, DCP_CanonicalHuffmanDecode, text, sizeof(text) - 1);
    checkRoundTrip(DCP_CanonicalHuffmanEncode, DCP_CanonicalHuffmanDecode, allBytes,
                   sizeof(allBytes));
    checkRoundTrip(DCP_CanonicalHuffmanEncode, DCP_CanonicalHuffmanDecode, repeated,
                   sizeof(repeated));
    checkRoundTrip(DCP_CanonicalHuffmanEncode, DCP_CanonicalHuffmanDecode, randomData,
                   sizeof(randomData));

    checkExact(DCP_CanonicalHuffmanEncode, singleSource, 1, expectedSingle, sizeof(expectedSingle));

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, abra, sizeof(abra)) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanEncode(encoded, input, sizeof(abra)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == 14);
    CHECK(memcmp(DCP_BitOutputData(encoded), expectedAbra, sizeof(expectedAbra)) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(encoded);

    encodedLength = measureEncodedLength(DCP_CanonicalHuffmanEncode, repeated, sizeof(repeated));
    CHECK(encodedLength < sizeof(repeated) / 5);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformedCount0, sizeof(malformedCount0)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformedCount257, sizeof(malformedCount257)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformedLength0, sizeof(malformedLength0)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, truncatedHeader, sizeof(truncatedHeader)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanDecode(input, output, 1) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, truncatedPayload, sizeof(truncatedPayload)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CanonicalHuffmanDecode(input, output, 1) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkTunstallRoundTrip(dcpU32 codeBits, const dcpU8 *input, dcpSize length)
{
    DCP_BitInput *inputStream;
    DCP_BitOutput *encoded;
    DCP_BitOutput *decoded;
    DCP_BitInput *decodeStream;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = DCP_TunstallEncode(encoded, inputStream, length, codeBits);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(inputStream);

    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&decodeStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    status = DCP_TunstallDecode(decodeStream, decoded, length);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, length) == 0);
    }
    DCP_DestroyBitInput(decodeStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void testTunstall(void)
{
    static const dcpU8 empty[1] = {0};
    static const dcpU8 ab[2] = {'A', 'B'};
    static const dcpU8 expectedAb2[10] = {0x02, 0x00, 0x03, 0x00, 0x41,
                                          0x42, 0x80, 0x08, 0x24, 0x26};
    static const dcpU8 text[] =
        "Data compression primitives: Tunstall coding builds a phrase dictionary.";
    static const dcpU8 invalidAlphabet[4] = {0, 1, 2, 3};
    static const dcpU8 shortEncoded[1] = {1};
    static const dcpU8 badCodeBits0[1] = {0x00};
    static const dcpU8 badCodeBits17[1] = {0x11};
    static const dcpU8 badAlphabet[3] = {0x08, 0x00, 0x00};
    static const dcpU8 badAlphabetTooBig[3] = {0x08, 0x01, 0x01};
    dcpU8 single[2000];
    dcpU8 allBytes[256 * 3];
    dcpSize index;
    dcpSize encodedLength;
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_BitOutput *crafted;

    for (index = 0; index < sizeof(single); index++)
    {
        single[index] = 'A';
    }
    for (index = 0; index < sizeof(allBytes); index++)
    {
        allBytes[index] = (dcpU8)(index % 256);
    }

    checkTunstallRoundTrip(8, empty, 0);
    checkTunstallRoundTrip(2, ab, sizeof(ab));
    checkTunstallRoundTrip(8, single, sizeof(single));
    checkTunstallRoundTrip(8, text, sizeof(text) - 1);
    checkTunstallRoundTrip(9, text, sizeof(text) - 1);
    checkTunstallRoundTrip(10, text, sizeof(text) - 1);
    checkTunstallRoundTrip(8, allBytes, sizeof(allBytes));

    CHECK(DCP_CreateByteArrayBitOutput(&crafted, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, ab, sizeof(ab)) == DCP_OK);
    CHECK(DCP_TunstallEncode(crafted, input, sizeof(ab), 2) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(crafted) == DCP_OK);
    CHECK(DCP_BitOutputSize(crafted) == sizeof(expectedAb2));
    CHECK(memcmp(DCP_BitOutputData(crafted), expectedAb2, sizeof(expectedAb2)) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(crafted);

    CHECK(DCP_CreateByteArrayBitOutput(&crafted, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, single, sizeof(single)) == DCP_OK);
    CHECK(DCP_TunstallEncode(crafted, input, sizeof(single), 8) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(crafted) == DCP_OK);
    encodedLength = DCP_BitOutputSize(crafted);
    CHECK(encodedLength < sizeof(single));
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(crafted);

    CHECK(DCP_CreateByteArrayBitInput(&input, invalidAlphabet, sizeof(invalidAlphabet)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TunstallEncode(output, input, sizeof(invalidAlphabet), 1) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TunstallEncode(output, input, sizeof(invalidAlphabet), 0) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TunstallEncode(output, input, sizeof(invalidAlphabet), 17) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, shortEncoded, sizeof(shortEncoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TunstallDecode(input, output, 1) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, badCodeBits0, sizeof(badCodeBits0)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TunstallDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, badCodeBits17, sizeof(badCodeBits17)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TunstallDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, badAlphabet, sizeof(badAlphabet)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TunstallDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, badAlphabetTooBig, sizeof(badAlphabetTooBig)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TunstallDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, text, sizeof(text) - 1) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TunstallEncode(output, input, sizeof(text) - 1, 8) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    DCP_DestroyBitInput(input);
    {
        DCP_BitInput *decodeInput;
        DCP_BitOutput *decoded;
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&decodeInput, DCP_BitOutputData(output), 2) == DCP_OK);
        CHECK(DCP_TunstallDecode(decodeInput, decoded, sizeof(text) - 1) ==
              DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitInput(decodeInput);
        DCP_DestroyBitOutput(decoded);
    }
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&crafted, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(crafted, 8, 8) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(crafted, 16, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(crafted, 8, 0) == DCP_OK);
    for (index = 0; index < 1030; index++)
    {
        CHECK(DCP_BitOutputWriteBit(crafted, 1) == DCP_OK);
    }
    CHECK(DCP_BitOutputWriteBits64(crafted, 8, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(crafted) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(crafted),
                                      DCP_BitOutputSize(crafted)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TunstallDecode(input, output, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitOutput(crafted);

    CHECK(DCP_TunstallEncode(DCP_NULL, DCP_NULL, 1, 8) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TunstallDecode(DCP_NULL, DCP_NULL, 1) == DCP_ERROR_INVALID_ARGUMENT);
}

int main(void)
{
    testHuffman();
    testShannonFano();
    testCanonical();
    testTunstall();

    if (gFailures != 0)
    {
        printf("%d stat test(s) failed\n", gFailures);
        return 1;
    }
    printf("all stat tests passed\n");
    return 0;
}
