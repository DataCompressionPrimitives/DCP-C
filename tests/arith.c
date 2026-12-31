#include "dcp/codes/arith.h"
#include "dcp/codes/range.h"
#include "dcp/codes/ans.h"
#include "dcp/codes/ians.h"
#include "dcp/codes/tans.h"
#include "dcp/codes/ahuff.h"
#include "dcp/io/bytearr.h"
#include "dcp/alloc.h"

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

typedef DCP_Status (*DCP_TestEncodeFn)(DCP_BitOutput *, DCP_BitInput *, dcpSize);
typedef DCP_Status (*DCP_TestDecodeFn)(DCP_BitInput *, DCP_BitOutput *, dcpSize);

static int dcpHexNibble(char value)
{
    if (value >= '0' && value <= '9')
    {
        return (int)(value - '0');
    }
    if (value >= 'a' && value <= 'f')
    {
        return (int)(value - 'a') + 10;
    }
    if (value >= 'A' && value <= 'F')
    {
        return (int)(value - 'A') + 10;
    }
    return -1;
}

static int dcpMatchesHex(const dcpU8 *data, dcpSize size, const char *hex)
{
    dcpSize index;
    int high;
    int low;

    for (index = 0; index < size; index++)
    {
        high = dcpHexNibble(hex[index * 2]);
        low = dcpHexNibble(hex[index * 2 + 1]);
        if (high < 0 || low < 0)
        {
            return 0;
        }
        if ((dcpU32)data[index] != (dcpU32)((high << 4) | low))
        {
            return 0;
        }
    }
    return hex[size * 2] == '\0' ? 1 : 0;
}

static int dcpCheckEncodeDecodeSimple(DCP_TestEncodeFn encodeFn, DCP_TestDecodeFn decodeFn,
                                      const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitOutput *decoded;
    DCP_BitInput *encodedStream;
    DCP_Status status;
    int ok;

    ok = 1;
    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK)
    {
        return 0;
    }
    if (DCP_CreateByteArrayBitInput(&inputStream, input, length) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 0;
    }
    status = encodeFn(encoded, inputStream, length);
    DCP_DestroyBitInput(inputStream);
    if (status != DCP_OK || DCP_BitOutputFlushBits(encoded) != DCP_OK)
    {
        ok = 0;
        DCP_DestroyBitOutput(encoded);
        return ok;
    }
    if (DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                    DCP_BitOutputSize(encoded)) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 0;
    }
    if (DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) != DCP_OK)
    {
        DCP_DestroyBitInput(encodedStream);
        DCP_DestroyBitOutput(encoded);
        return 0;
    }
    status = decodeFn(encodedStream, decoded, length);
    DCP_DestroyBitInput(encodedStream);
    if (status != DCP_OK || DCP_BitOutputFlushBits(decoded) != DCP_OK)
    {
        ok = 0;
    }
    else if (DCP_BitOutputSize(decoded) != length)
    {
        ok = 0;
    }
    else if (length > 0 && memcmp(DCP_BitOutputData(decoded), input, (size_t)length) != 0)
    {
        ok = 0;
    }
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
    return ok;
}

static int dcpEncodeSimple(DCP_TestEncodeFn encodeFn, const dcpU8 *input, dcpSize length,
                           DCP_BitOutput **encodedOut)
{
    DCP_BitInput *inputStream;
    DCP_Status status;

    *encodedOut = DCP_NULL;
    if (DCP_CreateByteArrayBitOutput(encodedOut, DCP_NULL) != DCP_OK)
    {
        return 0;
    }
    if (DCP_CreateByteArrayBitInput(&inputStream, input, length) != DCP_OK)
    {
        DCP_DestroyBitOutput(*encodedOut);
        *encodedOut = DCP_NULL;
        return 0;
    }
    status = encodeFn(*encodedOut, inputStream, length);
    DCP_DestroyBitInput(inputStream);
    if (status != DCP_OK || DCP_BitOutputFlushBits(*encodedOut) != DCP_OK)
    {
        DCP_DestroyBitOutput(*encodedOut);
        *encodedOut = DCP_NULL;
        return 0;
    }
    return 1;
}

static void dcpCheckVectorSimple(DCP_TestEncodeFn encodeFn, DCP_TestDecodeFn decodeFn,
                                 const dcpU8 *input, dcpSize length, const char *hex)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    CHECK(dcpEncodeSimple(encodeFn, input, length, &encoded) == 1);
    if (encoded == DCP_NULL)
    {
        return;
    }
    CHECK(dcpMatchesHex(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), hex) == 1);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    status = decodeFn(encodedStream, decoded, length);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length > 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)length) == 0);
    }
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(encoded);
}

static void dcpCheckVectorIans(const dcpU8 *input, dcpSize length, dcpU32 lanes, const char *hex)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = DCP_InterleavedAnsEncode(encoded, inputStream, length, lanes);
    DCP_DestroyBitInput(inputStream);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(dcpMatchesHex(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), hex) == 1);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    status = DCP_InterleavedAnsDecode(encodedStream, decoded, length, lanes);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length > 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)length) == 0);
    }
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(encoded);
}

static void dcpCheckVectorTans(const dcpU8 *input, dcpSize length, DCP_TansSpreadMode mode,
                               const char *hex)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = DCP_TansEncode(encoded, inputStream, length, mode);
    DCP_DestroyBitInput(inputStream);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(dcpMatchesHex(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), hex) == 1);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    status = DCP_TansDecode(encodedStream, decoded, length, mode);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length > 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)length) == 0);
    }
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(encoded);
}

static void dcpCheckRoundTripAll(const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;
    dcpU32 lanes;
    DCP_TansSpreadMode mode;

    CHECK(dcpCheckEncodeDecodeSimple(DCP_ArithmeticEncode, DCP_ArithmeticDecode, input, length) ==
          1);
    CHECK(dcpCheckEncodeDecodeSimple(DCP_RangeEncode, DCP_RangeDecode, input, length) == 1);
    CHECK(dcpCheckEncodeDecodeSimple(DCP_AnsEncode, DCP_AnsDecode, input, length) == 1);

    for (lanes = 1; lanes <= 4; lanes++)
    {
        if (lanes == 3)
        {
            continue;
        }
        CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
        status = DCP_InterleavedAnsEncode(encoded, inputStream, length, lanes);
        DCP_DestroyBitInput(inputStream);
        CHECK(status == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                          DCP_BitOutputSize(encoded)) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        status = DCP_InterleavedAnsDecode(encodedStream, decoded, length, lanes);
        CHECK(status == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == length);
        if (length > 0)
        {
            CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)length) == 0);
        }
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitInput(encodedStream);
        DCP_DestroyBitOutput(encoded);
    }

    for (mode = DCP_TANS_SPREAD_FAST; mode <= DCP_TANS_SPREAD_CONTIGUOUS; mode++)
    {
        CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
        status = DCP_TansEncode(encoded, inputStream, length, mode);
        DCP_DestroyBitInput(inputStream);
        CHECK(status == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                          DCP_BitOutputSize(encoded)) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        status = DCP_TansDecode(encodedStream, decoded, length, mode);
        CHECK(status == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == length);
        if (length > 0)
        {
            CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)length) == 0);
        }
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitInput(encodedStream);
        DCP_DestroyBitOutput(encoded);
    }

    CHECK(dcpCheckEncodeDecodeSimple(DCP_AdaptiveHuffmanEncode, DCP_AdaptiveHuffmanDecode, input,
                                     length) == 1);
}

static void dcpExpectDecodeStatus(DCP_TestDecodeFn decodeFn, const dcpU8 *data, dcpSize dataLength,
                                  dcpSize outputLength, DCP_Status expected)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitInput(&input, data, dataLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    status = decodeFn(input, output, outputLength);
    CHECK(status == expected);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(input);
}

static void dcpExpectIansDecodeStatus(const dcpU8 *data, dcpSize dataLength, dcpSize outputLength,
                                      dcpU32 lanes, DCP_Status expected)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitInput(&input, data, dataLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    status = DCP_InterleavedAnsDecode(input, output, outputLength, lanes);
    CHECK(status == expected);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(input);
}

static void dcpExpectTansDecodeStatus(const dcpU8 *data, dcpSize dataLength, dcpSize outputLength,
                                      DCP_TansSpreadMode mode, DCP_Status expected)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitInput(&input, data, dataLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    status = DCP_TansDecode(input, output, outputLength, mode);
    CHECK(status == expected);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(input);
}

static void testKnownVectors(void)
{
    static const dcpU8 zero[] = {0};
    static const dcpU8 abc[] = {'a', 'b', 'c'};
    static const dcpU8 sequence[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    static const dcpU8 hello[] = "Hello, arithmetic coding!";
    static const dcpU8 highBytes[] = {255, 0, 255, 0, 255, 255, 1, 2, 3};

    dcpCheckVectorSimple(DCP_ArithmeticEncode, DCP_ArithmeticDecode, zero, sizeof(zero),
                         "004000000000");
    dcpCheckVectorSimple(DCP_ArithmeticEncode, DCP_ArithmeticDecode, abc, sizeof(abc),
                         "6163018000000000");
    dcpCheckVectorSimple(DCP_ArithmeticEncode, DCP_ArithmeticDecode, sequence, sizeof(sequence),
                         "000201fbfe135ba69e0b0000000000");
    dcpCheckVectorSimple(DCP_ArithmeticEncode, DCP_ArithmeticDecode, hello,
                         (dcpSize)(sizeof(hello) - 1),
                         "4866078ae9c1cbb84cc4769a8a8119142dfc864d90cd3a7c0000000000");

    dcpCheckVectorSimple(DCP_RangeEncode, DCP_RangeDecode, zero, sizeof(zero),
                         "000000000000000000");
    dcpCheckVectorSimple(DCP_RangeEncode, DCP_RangeDecode, abc, sizeof(abc),
                         "61630071f90000000000");
    dcpCheckVectorSimple(DCP_RangeEncode, DCP_RangeDecode, sequence, sizeof(sequence),
                         "000201fbf8456a5885ef214e000000000000");
    dcpCheckVectorSimple(DCP_RangeEncode, DCP_RangeDecode, hello, (dcpSize)(sizeof(hello) - 1),
                         "486606dc79020f6b8a6fc40c68c79a2e3ab7b4c178f0a5e401b6000000000000");

    dcpCheckVectorSimple(DCP_AnsEncode, DCP_AnsDecode, zero, sizeof(zero), "000100100000800000");
    dcpCheckVectorSimple(DCP_AnsEncode, DCP_AnsDecode, abc, sizeof(abc),
                         "00036105566205556305550d804002");
    dcpCheckVectorSimple(
        DCP_AnsEncode, DCP_AnsDecode, sequence, sizeof(sequence),
        "000a00019f010199020199030199040199050199060199070199080199090199012a11132b59614e");
    dcpCheckVectorSimple(DCP_AnsEncode, DCP_AnsDecode, hello, (dcpSize)(sizeof(hello) - 1),
                         "00112001472100a32c00a34800a36100a36301476400a36501476700a36800a36901f86c0"
                         "1476d00a36e00a36f01477200a3740147051292f8d3fffd71c243fe3a516765d2");

    dcpCheckVectorIans(abc, sizeof(abc), 1, "00036105566205556305550d804002");
    dcpCheckVectorIans(abc, sizeof(abc), 2, "0003610556620555630555047fc2ae01801801");
    dcpCheckVectorIans(abc, sizeof(abc), 4,
                       "0003610556620555630555017fd0020180180101801d5600800000");
    dcpCheckVectorIans(zero, sizeof(zero), 4, "000100100000800000008000000080000000800000");

    dcpCheckVectorTans(zero, sizeof(zero), DCP_TANS_SPREAD_FAST, "00010010000000");
    dcpCheckVectorTans(zero, sizeof(zero), DCP_TANS_SPREAD_CONTIGUOUS, "00010010000000");
    dcpCheckVectorTans(abc, sizeof(abc), DCP_TANS_SPREAD_FAST, "0003610556620555630555af88");
    dcpCheckVectorTans(abc, sizeof(abc), DCP_TANS_SPREAD_CONTIGUOUS,
                       "000361055662055563055507fa00");
    dcpCheckVectorTans(
        sequence, sizeof(sequence), DCP_TANS_SPREAD_FAST,
        "000a00019f010199020199030199040199050199060199070199080199090199259c7ec62300");
    dcpCheckVectorTans(
        sequence, sizeof(sequence), DCP_TANS_SPREAD_CONTIGUOUS,
        "000a00019f0101990201990301990401990501990601990701990801990901990b3551b3c3c0");
    dcpCheckVectorTans(hello, (dcpSize)(sizeof(hello) - 1), DCP_TANS_SPREAD_FAST,
                       "00112001472100a32c00a34800a36100a36301476400a36501476700a36800a36901f86c014"
                       "76d00a36e00a36f01477200a374014740aa9d7777524e9b0cddeb2ac6c0");
    dcpCheckVectorTans(hello, (dcpSize)(sizeof(hello) - 1), DCP_TANS_SPREAD_CONTIGUOUS,
                       "00112001472100a32c00a34800a36100a36301476400a36501476700a36800a36901f86c014"
                       "76d00a36e00a36f01477200a374014729b044198e4800c9822438ba9b40");

    dcpCheckVectorSimple(DCP_AdaptiveHuffmanEncode, DCP_AdaptiveHuffmanDecode, zero, sizeof(zero),
                         "00");
    dcpCheckVectorSimple(DCP_AdaptiveHuffmanEncode, DCP_AdaptiveHuffmanDecode, abc, sizeof(abc),
                         "616161");
    dcpCheckVectorSimple(DCP_AdaptiveHuffmanEncode, DCP_AdaptiveHuffmanDecode, sequence,
                         sizeof(sequence), "00010203040506070809");
    dcpCheckVectorSimple(DCP_AdaptiveHuffmanEncode, DCP_AdaptiveHuffmanDecode, hello,
                         (dcpSize)(sizeof(hello) - 1),
                         "48646a04d85840bcd6c8d6c6ca105865f001052f88615efe00");
    dcpCheckVectorSimple(DCP_AdaptiveHuffmanEncode, DCP_AdaptiveHuffmanDecode, highBytes,
                         sizeof(highBytes), "ffff00020207e3f1f8");
}

static void testEmpty(void)
{
    DCP_BitOutput *output;
    DCP_BitOutput *decoded;
    DCP_BitInput *input;
    dcpU8 dummy[1];

    dummy[0] = 0;
    CHECK(dcpCheckEncodeDecodeSimple(DCP_ArithmeticEncode, DCP_ArithmeticDecode, dummy, 0) == 1);
    CHECK(dcpCheckEncodeDecodeSimple(DCP_RangeEncode, DCP_RangeDecode, dummy, 0) == 1);
    CHECK(dcpCheckEncodeDecodeSimple(DCP_AnsEncode, DCP_AnsDecode, dummy, 0) == 1);
    CHECK(dcpCheckEncodeDecodeSimple(DCP_AdaptiveHuffmanEncode, DCP_AdaptiveHuffmanDecode, dummy,
                                     0) == 1);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, dummy, 0) == DCP_OK);
    CHECK(DCP_InterleavedAnsEncode(output, input, 0, 2) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 0);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_InterleavedAnsDecode(input, decoded, 0, 2) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, dummy, 0) == DCP_OK);
    CHECK(DCP_TansEncode(output, input, 0, DCP_TANS_SPREAD_FAST) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 0);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_TansDecode(input, decoded, 0, DCP_TANS_SPREAD_FAST) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(output);
}

static void testRoundTrips(void)
{
    dcpU8 allBytes[1024];
    dcpU8 pattern[1000];
    dcpU8 skewed[4096];
    dcpU8 text[4096];
    dcpU8 sample[600];
    dcpSize index;
    static const char *phrase = "interleaved rANS multi-state compression ";
    dcpSize phraseLength;
    DCP_BitOutput *encoded;
    DCP_BitInput *input;
    DCP_BitOutput *decoded;
    DCP_Status status;

    for (index = 0; index < sizeof(allBytes); index++)
    {
        allBytes[index] = (dcpU8)(index % 256);
    }
    for (index = 0; index < sizeof(pattern); index++)
    {
        pattern[index] = (dcpU8)((index * 31 + 7) % 256);
    }
    for (index = 0; index < sizeof(skewed); index++)
    {
        if (index % 7 == 0)
        {
            skewed[index] = 3;
        }
        else if (index % 97 == 0)
        {
            skewed[index] = 11;
        }
        else
        {
            skewed[index] = 0;
        }
    }
    phraseLength = (dcpSize)strlen(phrase);
    for (index = 0; index < sizeof(text); index++)
    {
        text[index] = (dcpU8)phrase[index % phraseLength];
    }
    for (index = 0; index < sizeof(sample); index++)
    {
        sample[index] = (dcpU8)'A';
    }
    for (index = 0; index < 10; index++)
    {
        sample[index * 53] = (dcpU8)('B' + (index % 3));
    }

    dcpCheckRoundTripAll(allBytes, sizeof(allBytes));
    dcpCheckRoundTripAll(pattern, sizeof(pattern));
    dcpCheckRoundTripAll(skewed, sizeof(skewed));
    dcpCheckRoundTripAll(text, sizeof(text));
    dcpCheckRoundTripAll(sample, sizeof(sample));

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, sample, sizeof(sample)) == DCP_OK);
    status = DCP_AdaptiveHuffmanEncode(encoded, input, sizeof(sample));
    DCP_DestroyBitInput(input);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) < sizeof(sample) / 4);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_AdaptiveHuffmanDecode(input, decoded, sizeof(sample)) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == sizeof(sample));
    CHECK(memcmp(DCP_BitOutputData(decoded), sample, sizeof(sample)) == 0);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);

    {
        dcpU8 single[5000];
        for (index = 0; index < sizeof(single); index++)
        {
            single[index] = 0;
        }
        CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, single, sizeof(single)) == DCP_OK);
        CHECK(DCP_AnsEncode(encoded, input, sizeof(single)) == DCP_OK);
        DCP_DestroyBitInput(input);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(encoded) < 20);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded),
                                          DCP_BitOutputSize(encoded)) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_AnsDecode(input, decoded, sizeof(single)) == DCP_OK);
        DCP_DestroyBitInput(input);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == sizeof(single));
        CHECK(memcmp(DCP_BitOutputData(decoded), single, sizeof(single)) == 0);
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
    }
}

static void testMalformed(void)
{
    static const dcpU8 empty[] = {0};
    static const dcpU8 ansZeroCount[] = {0, 0};
    static const dcpU8 ansTooMany[] = {1, 1};
    static const dcpU8 ansTruncatedTable[] = {0, 1, 65};
    static const dcpU8 ansZeroFrequency[] = {0, 1, 65, 0, 0};
    static const dcpU8 ansHighFrequency[] = {0, 1, 65, 0x10, 0x01};
    static const dcpU8 ansBadSum[] = {0, 1, 65, 0, 1};
    static const dcpU8 ansValidTable[] = {0, 1, 65, 0x10, 0};
    static const dcpU8 ansSmallState[] = {0, 1, 65, 0x10, 0, 0, 0, 0, 0};
    static const dcpU8 iansBadLaneState[] = {0, 1, 65, 0x10, 0, 0, 0x80, 0, 0, 0, 0, 0, 0};
    static const dcpU8 tansZeroFrequency[] = {0, 1, 65, 0, 0};
    static const dcpU8 tansHighFrequency[] = {0, 1, 65, 0x10, 1};
    static const dcpU8 tansBadSum[] = {0, 1, 65, 0x08, 0};
    static const dcpU8 tansDuplicate[] = {0, 2, 65, 0x08, 0, 65, 0x08, 0};
    static const dcpU8 tansTruncated[] = {0, 1, 65, 0x10, 0};
    static const dcpU8 tansCorrupt[] = {0x7F, 0xFF};
    static const dcpU8 hello[] = "hello hello hello";
    static const dcpU8 tabbed[] = "tabled ANS streaming test input";
    static const dcpU8 abc[] = {'a', 'b', 'c'};
    DCP_BitOutput *encoded;
    DCP_BitInput *input;
    DCP_BitOutput *decoded;
    dcpU8 *encodedData;

    dcpExpectDecodeStatus(DCP_ArithmeticDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectDecodeStatus(DCP_ArithmeticDecode, empty, 1, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectDecodeStatus(DCP_RangeDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectDecodeStatus(DCP_RangeDecode, empty, sizeof(empty), 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectDecodeStatus(DCP_AdaptiveHuffmanDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);

    dcpExpectDecodeStatus(DCP_AnsDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, empty, 1, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, ansZeroCount, sizeof(ansZeroCount), 1,
                          DCP_ERROR_MALFORMED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, ansTooMany, sizeof(ansTooMany), 1,
                          DCP_ERROR_MALFORMED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, ansTruncatedTable, sizeof(ansTruncatedTable), 1,
                          DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, ansZeroFrequency, sizeof(ansZeroFrequency), 1,
                          DCP_ERROR_MALFORMED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, ansHighFrequency, sizeof(ansHighFrequency), 1,
                          DCP_ERROR_MALFORMED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, ansBadSum, sizeof(ansBadSum), 1,
                          DCP_ERROR_MALFORMED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, ansValidTable, sizeof(ansValidTable), 1,
                          DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectDecodeStatus(DCP_AnsDecode, ansSmallState, sizeof(ansSmallState), 1,
                          DCP_ERROR_MALFORMED_INPUT);

    dcpExpectIansDecodeStatus(empty, 0, 1, 2, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectIansDecodeStatus(ansZeroCount, sizeof(ansZeroCount), 1, 2, DCP_ERROR_MALFORMED_INPUT);
    dcpExpectIansDecodeStatus(ansValidTable, sizeof(ansValidTable), 1, 2,
                              DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectIansDecodeStatus(iansBadLaneState, sizeof(iansBadLaneState), 1, 2,
                              DCP_ERROR_MALFORMED_INPUT);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, empty, 0) == DCP_OK);
    CHECK(DCP_InterleavedAnsEncode(encoded, input, 1, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavedAnsEncode(encoded, input, 1, 9) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(encoded);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_InterleavedAnsDecode(input, decoded, 1, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavedAnsDecode(input, decoded, 1, 9) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitInput(input);

    dcpExpectTansDecodeStatus(empty, 0, 1, DCP_TANS_SPREAD_FAST, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectTansDecodeStatus(ansZeroCount, sizeof(ansZeroCount), 1, DCP_TANS_SPREAD_FAST,
                              DCP_ERROR_MALFORMED_INPUT);
    dcpExpectTansDecodeStatus(tansTruncated, 3, 1, DCP_TANS_SPREAD_FAST, DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectTansDecodeStatus(tansTruncated, sizeof(tansTruncated), 1, DCP_TANS_SPREAD_FAST,
                              DCP_ERROR_TRUNCATED_INPUT);
    dcpExpectTansDecodeStatus(tansZeroFrequency, sizeof(tansZeroFrequency), 1, DCP_TANS_SPREAD_FAST,
                              DCP_ERROR_MALFORMED_INPUT);
    dcpExpectTansDecodeStatus(tansHighFrequency, sizeof(tansHighFrequency), 1, DCP_TANS_SPREAD_FAST,
                              DCP_ERROR_MALFORMED_INPUT);
    dcpExpectTansDecodeStatus(tansBadSum, sizeof(tansBadSum), 1, DCP_TANS_SPREAD_FAST,
                              DCP_ERROR_MALFORMED_INPUT);
    dcpExpectTansDecodeStatus(tansDuplicate, sizeof(tansDuplicate), 1, DCP_TANS_SPREAD_FAST,
                              DCP_ERROR_MALFORMED_INPUT);
    dcpExpectTansDecodeStatus(tansCorrupt, sizeof(tansCorrupt), 1, DCP_TANS_SPREAD_FAST,
                              DCP_ERROR_MALFORMED_INPUT);
    dcpExpectTansDecodeStatus(empty, 0, 1, (DCP_TansSpreadMode)2, DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, empty, 0) == DCP_OK);
    CHECK(DCP_TansEncode(encoded, input, 1, (DCP_TansSpreadMode)2) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(encoded);
    DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_TansDecode(input, decoded, 1, (DCP_TansSpreadMode)2) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(decoded);

    CHECK(dcpEncodeSimple(DCP_AnsEncode, hello, sizeof(hello) - 1, &encoded) == 1);
    if (encoded != DCP_NULL)
    {
        dcpU8 *copy;
        dcpSize copySize;
        copySize = DCP_BitOutputSize(encoded) - 1;
        copy = (dcpU8 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), copySize);
        CHECK(copy != DCP_NULL);
        if (copy != DCP_NULL)
        {
            memcpy(copy, DCP_BitOutputData(encoded), (size_t)copySize);
            dcpExpectDecodeStatus(DCP_AnsDecode, copy, copySize, sizeof(hello) - 1,
                                  DCP_ERROR_TRUNCATED_INPUT);
            DCP_AllocatorDeallocate(DCP_DefaultAllocator(), copy);
        }
        DCP_DestroyBitOutput(encoded);
    }

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, tabbed, sizeof(tabbed) - 1) == DCP_OK);
    CHECK(DCP_TansEncode(encoded, input, sizeof(tabbed) - 1, DCP_TANS_SPREAD_FAST) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    if (DCP_BitOutputSize(encoded) > 0)
    {
        static const dcpU8 oneByte[] = {0};
        encodedData = (dcpU8 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), 1);
        CHECK(encodedData != DCP_NULL);
        if (encodedData != DCP_NULL)
        {
            encodedData[0] = DCP_BitOutputData(encoded)[0];
            dcpExpectTansDecodeStatus(encodedData, 1, sizeof(tabbed) - 1, DCP_TANS_SPREAD_FAST,
                                      DCP_ERROR_TRUNCATED_INPUT);
            DCP_AllocatorDeallocate(DCP_DefaultAllocator(), encodedData);
        }
        dcpExpectTansDecodeStatus(oneByte, 1, 1, DCP_TANS_SPREAD_FAST, DCP_ERROR_TRUNCATED_INPUT);
    }
    DCP_DestroyBitOutput(encoded);

    CHECK(dcpEncodeSimple(DCP_AdaptiveHuffmanEncode, abc, sizeof(abc), &encoded) == 1);
    if (encoded != DCP_NULL)
    {
        dcpU8 firstByte[1];
        firstByte[0] = DCP_BitOutputData(encoded)[0];
        dcpExpectDecodeStatus(DCP_AdaptiveHuffmanDecode, firstByte, 1, sizeof(abc),
                              DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitOutput(encoded);
    }

    CHECK(dcpEncodeSimple(DCP_RangeEncode, hello, sizeof(hello) - 1, &encoded) == 1);
    if (encoded != DCP_NULL)
    {
        dcpExpectDecodeStatus(DCP_RangeDecode, DCP_BitOutputData(encoded), 4, sizeof(hello) - 1,
                              DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitOutput(encoded);
    }
}

static void testValidation(void)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU8 dummy[1];

    dummy[0] = 0;
    CHECK(DCP_ArithmeticEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ArithmeticDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RangeEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RangeDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AnsEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AnsEncodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AnsDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavedAnsEncode(DCP_NULL, DCP_NULL, 0, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavedAnsEncodeAlloc(DCP_NULL, DCP_NULL, 0, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavedAnsDecode(DCP_NULL, DCP_NULL, 0, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TansEncode(DCP_NULL, DCP_NULL, 0, DCP_TANS_SPREAD_FAST) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TansEncodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_TANS_SPREAD_FAST, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TansDecode(DCP_NULL, DCP_NULL, 0, DCP_TANS_SPREAD_FAST) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TansDecodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_TANS_SPREAD_FAST, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AdaptiveHuffmanEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AdaptiveHuffmanDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, dummy, 0) == DCP_OK);
    CHECK(DCP_AnsEncode(output, input, (dcpSize)0x80000000UL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavedAnsEncode(output, input, (dcpSize)0x80000000UL, 2) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TansEncode(output, input, (dcpSize)0x80000000UL, DCP_TANS_SPREAD_FAST) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

int main(void)
{
    testKnownVectors();
    testEmpty();
    testRoundTrips();
    testMalformed();
    testValidation();

    if (gFailures != 0)
    {
        printf("%d arithmetic codec test(s) failed\n", gFailures);
        return 1;
    }
    printf("all arithmetic codec tests passed\n");
    return 0;
}
