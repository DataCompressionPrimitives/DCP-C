#include "dcp/dcp.h"
#include "dcp/codes/ppm.h"
#include "dcp/codes/ngram.h"
#include "dcp/codes/acb.h"
#include "dcp/codes/cabac.h"
#include "dcp/codes/dmc.h"
#include "dcp/codes/ctw.h"
#include "dcp/codes/token.h"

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

static int dcpTestHexNibble(char value)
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

static int dcpTestMatchesHex(const dcpU8 *data, dcpSize size, const char *hex)
{
    dcpSize index;
    int high;
    int low;

    for (index = 0; index < size; index++)
    {
        high = dcpTestHexNibble(hex[index * 2]);
        low = dcpTestHexNibble(hex[index * 2 + 1]);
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

static int dcpTestEncodeSimple(DCP_TestEncodeFn encodeFn, const dcpU8 *input, dcpSize length,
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

static void dcpTestSimpleVector(DCP_TestEncodeFn encodeFn, DCP_TestDecodeFn decodeFn,
                                const dcpU8 *input, dcpSize length, const char *hex)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    CHECK(dcpTestEncodeSimple(encodeFn, input, length, &encoded) == 1);
    if (encoded == DCP_NULL)
    {
        return;
    }
    CHECK(dcpTestMatchesHex(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), hex) == 1);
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

static int dcpTestSimpleRoundTrip(DCP_TestEncodeFn encodeFn, DCP_TestDecodeFn decodeFn,
                                  const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;
    int ok;

    ok = 1;
    if (!dcpTestEncodeSimple(encodeFn, input, length, &encoded))
    {
        return 0;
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

static void dcpTestExpectSimpleDecode(DCP_TestDecodeFn decodeFn, const dcpU8 *data,
                                      dcpSize dataLength, dcpSize outputLength, DCP_Status expected)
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

static void dcpTestFillRepeated(dcpU8 *data, dcpSize length, dcpU8 value)
{
    dcpSize index;

    for (index = 0; index < length; index++)
    {
        data[index] = value;
    }
}

static void dcpTestFillAllBytes(dcpU8 *data)
{
    dcpU32 index;

    for (index = 0; index < 256U; index++)
    {
        data[index] = (dcpU8)index;
    }
}

static void dcpTestFillPattern(dcpU8 *data, dcpSize length)
{
    dcpSize index;

    for (index = 0; index < length; index++)
    {
        data[index] = (dcpU8)((index * 17 + 3) & 0xFF);
    }
}

static void dcpTestFillRandom(dcpU8 *data, dcpSize length)
{
    dcpU32 state;
    dcpSize index;

    state = 7U;
    for (index = 0; index < length; index++)
    {
        state = state * 1664525U + 1013904223U;
        data[index] = (dcpU8)(state >> 24);
    }
}

static void dcpTestMeasureSimple(DCP_TestEncodeFn encodeFn, const dcpU8 *input, dcpSize length,
                                 dcpSize *encodedLength)
{
    DCP_BitOutput *encoded;

    CHECK(dcpTestEncodeSimple(encodeFn, input, length, &encoded) == 1);
    if (encoded != DCP_NULL)
    {
        *encodedLength = DCP_BitOutputSize(encoded);
        DCP_DestroyBitOutput(encoded);
    }
    else
    {
        *encodedLength = 0;
    }
}

static void dcpTestNgramExact(dcpU32 order, const dcpU8 *input, dcpSize length, const char *hex)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = DCP_NgramEncode(encoded, inputStream, length, order);
    DCP_DestroyBitInput(inputStream);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(dcpTestMatchesHex(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), hex) == 1);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_NgramDecode(encodedStream, decoded, length) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length > 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)length) == 0);
    }
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static int dcpTestNgramRoundTrip(dcpU32 order, const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;
    int ok;

    ok = 1;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = DCP_NgramEncode(encoded, inputStream, length, order);
    DCP_DestroyBitInput(inputStream);
    if (status != DCP_OK || DCP_BitOutputFlushBits(encoded) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 0;
    }
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    status = DCP_NgramDecode(encodedStream, decoded, length);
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

static void dcpTestCtwExact(dcpU32 depth, const dcpU8 *input, dcpSize length, const char *hex)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = DCP_CtwEncode(encoded, inputStream, length, depth);
    DCP_DestroyBitInput(inputStream);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(dcpTestMatchesHex(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), hex) == 1);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CtwDecode(encodedStream, decoded, length) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length > 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)length) == 0);
    }
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static int dcpTestCtwRoundTrip(dcpU32 depth, const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;
    int ok;

    ok = 1;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, input, length) == DCP_OK);
    status = DCP_CtwEncode(encoded, inputStream, length, depth);
    DCP_DestroyBitInput(inputStream);
    if (status != DCP_OK || DCP_BitOutputFlushBits(encoded) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 0;
    }
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    status = DCP_CtwDecode(encodedStream, decoded, length);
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

static double dcpTokenUniform(void *userData, dcpU64 position, dcpU32 token)
{
    (void)userData;
    (void)position;
    (void)token;
    return 0.25;
}

static double dcpTokenSkewed(void *userData, dcpU64 position, dcpU32 token)
{
    (void)userData;
    (void)position;
    if (token == 0U || token == 1U)
    {
        return 0.05;
    }
    if (token == 2U)
    {
        return 0.2;
    }
    return 0.7;
}

static double dcpTokenAdaptive(void *userData, dcpU64 position, dcpU32 token)
{
    static const double table[4][3] = {
        {0.0, 0.0, 1.0}, {0.8, 0.2, 0.0}, {0.1, 0.9, 0.0}, {0.0, 0.0, 1.0}};

    (void)userData;
    return table[(dcpSize)position][(dcpSize)token];
}

static double dcpTokenSingle(void *userData, dcpU64 position, dcpU32 token)
{
    (void)userData;
    (void)position;
    (void)token;
    return 1.0;
}

static double dcpTokenZero(void *userData, dcpU64 position, dcpU32 token)
{
    (void)userData;
    (void)position;
    (void)token;
    return 0.0;
}

static double dcpTokenOnlyFirst(void *userData, dcpU64 position, dcpU32 token)
{
    (void)userData;
    (void)position;
    return token == 0U ? 1.0 : 0.0;
}

static double dcpTokenNaN(void *userData, dcpU64 position, dcpU32 token)
{
    volatile double zero;
    (void)userData;
    if (position == 0U && token == 0U)
    {
        zero = 0.0;
        return zero / zero;
    }
    return 1.0;
}

static void dcpTestTokenCheck(const dcpU8 *tokens, dcpU64 tokenCount, dcpU32 alphabetSize,
                              double (*probability)(void *, dcpU64, dcpU32), const char *hex)
{
    DCP_TokenDistribution distribution;
    DCP_TokenArithmeticHint hint;
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    distribution.probability = probability;
    distribution.userData = DCP_NULL;
    hint.tokenCount = tokenCount;
    hint.alphabetSize = alphabetSize;
    hint.distribution = &distribution;
    CHECK(DCP_TokenArithmeticHintValidate(&hint) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, tokens, (dcpSize)tokenCount) == DCP_OK);
    status = DCP_TokenArithmeticEncode(encoded, inputStream, &hint);
    DCP_DestroyBitInput(inputStream);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    if (hex != DCP_NULL)
    {
        CHECK(dcpTestMatchesHex(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), hex) == 1);
    }
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    status = DCP_TokenArithmeticDecode(encodedStream, decoded, &hint);
    DCP_DestroyBitInput(encodedStream);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == (dcpSize)tokenCount);
    if (tokenCount > 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), tokens, (size_t)tokenCount) == 0);
    }
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void dcpTestVectors(void)
{
    static const dcpU8 empty[1] = {0};
    static const dcpU8 abc[] = {'a', 'b', 'c'};
    static const dcpU8 abra[] = "abracadabra abracadabra abracadabra";
    static const dcpU8 tokensUniform[] = {0, 1, 2, 3, 3, 3, 2, 0, 1, 3, 3, 0};
    static const dcpU8 tokensAdaptive[] = {2, 0, 1, 2};
    static const dcpU8 tokensSingle[] = {0, 0, 0, 0};

    dcpTestSimpleVector(DCP_PpmEncode, DCP_PpmDecode, empty, 0, "4000000000");
    dcpTestSimpleVector(DCP_PpmEncode, DCP_PpmDecode, abc, 3, "61b158d000000000");
    dcpTestSimpleVector(DCP_PpmEncode, DCP_PpmDecode, abra, sizeof(abra) - 1,
                        "61b15c8944416c339a36cad000000000");

    dcpTestNgramExact(4, empty, 0, "044000000000");
    dcpTestNgramExact(4, abc, 3, "046162634000000000");
    dcpTestNgramExact(4, abra, sizeof(abra) - 1,
                      "04616272616361646162726120412150ef74f84219f5d3b6940c267efc7e015104"
                      "4000000000");
    dcpTestNgramExact(2, abc, 3, "026162634000000000");
    dcpTestNgramExact(6, abc, 3, "066162634000000000");

    dcpTestSimpleVector(DCP_AcbEncode, DCP_AcbDecode, empty, 0, "");
    dcpTestSimpleVector(DCP_AcbEncode, DCP_AcbDecode, abc, 3, "30988c60");
    dcpTestSimpleVector(DCP_AcbEncode, DCP_AcbDecode, abra, sizeof(abra) - 1,
                        "30988e46131984c861311c8c22030988e461d555aab55500");

    dcpTestSimpleVector(DCP_CabacEncode, DCP_CabacDecode, empty, 0, "");
    dcpTestSimpleVector(DCP_CabacEncode, DCP_CabacDecode, abc, 3, "616fa000000000");
    dcpTestSimpleVector(DCP_CabacEncode, DCP_CabacDecode, abra, sizeof(abra) - 1,
                        "61704d885e55ac7606db37113a9812ac32a50000000000");

    dcpTestSimpleVector(DCP_DmcEncode, DCP_DmcDecode, empty, 0, "");
    dcpTestSimpleVector(DCP_DmcEncode, DCP_DmcDecode, abc, 3, "6bf28d0000000000");
    dcpTestSimpleVector(DCP_DmcEncode, DCP_DmcDecode, abra, sizeof(abra) - 1,
                        "6bf2925b2df37b2811f687f96ec476a72b40c0506a709305ade4dd9a8b8838955a5b50"
                        "00000000");

    dcpTestCtwExact(8, empty, 0, "");
    dcpTestCtwExact(8, abc, 3, "0870e8ae0000000000");
    dcpTestCtwExact(8, abra, sizeof(abra) - 1,
                    "0870e8b0b6de30cc6f68cac6fafb808377a4c1f52a0000000000");
    dcpTestCtwExact(4, abc, 3, "0470e8570000000000");
    dcpTestCtwExact(1, abc, 3, "0170db7f6000000000");
    dcpTestCtwExact(12, abc, 3, "0c70e8ae0000000000");

    dcpTestTokenCheck(tokensUniform, sizeof(tokensUniform), 4, dcpTokenUniform, "1bf87c4000000000");
    dcpTestTokenCheck(tokensUniform, sizeof(tokensUniform), 4, dcpTokenSkewed, "00cb4b9400000000");
    dcpTestTokenCheck(tokensAdaptive, sizeof(tokensAdaptive), 3, dcpTokenAdaptive, "4000000000");
    dcpTestTokenCheck(tokensSingle, sizeof(tokensSingle), 1, dcpTokenSingle, "4000000000");
}

static void dcpTestRoundTrips(void)
{
    static const dcpU8 abc[] = {'a', 'b', 'c'};
    static const dcpU8 abra[] = "abracadabra abracadabra abracadabra";
    static const dcpU8 text[] = "Data compression primitives: prediction by partial matching. "
                                "Prediction by partial matching uses contexts. "
                                "Contexts up to order five with escape method C. ";
    dcpU8 allBytes[256];
    dcpU8 single[1];
    dcpU8 pattern[512];
    dcpU8 randomData[512];
    dcpU8 repeated[2048];

    dcpTestFillAllBytes(allBytes);
    single[0] = 42;
    dcpTestFillPattern(pattern, sizeof(pattern));
    dcpTestFillRandom(randomData, sizeof(randomData));
    dcpTestFillRepeated(repeated, sizeof(repeated), (dcpU8)'q');

    CHECK(dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, single, 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, abc, sizeof(abc)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, abra, sizeof(abra) - 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, text, sizeof(text) - 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, allBytes, sizeof(allBytes)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, pattern, sizeof(pattern)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, randomData, sizeof(randomData)) ==
          1);
    CHECK(dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, repeated, sizeof(repeated)) == 1);

    CHECK(dcpTestNgramRoundTrip(4, single, 1) == 1);
    CHECK(dcpTestNgramRoundTrip(4, abc, sizeof(abc)) == 1);
    CHECK(dcpTestNgramRoundTrip(4, abra, sizeof(abra) - 1) == 1);
    CHECK(dcpTestNgramRoundTrip(4, text, sizeof(text) - 1) == 1);
    CHECK(dcpTestNgramRoundTrip(4, allBytes, sizeof(allBytes)) == 1);
    CHECK(dcpTestNgramRoundTrip(4, pattern, sizeof(pattern)) == 1);
    CHECK(dcpTestNgramRoundTrip(4, randomData, sizeof(randomData)) == 1);
    CHECK(dcpTestNgramRoundTrip(4, repeated, sizeof(repeated)) == 1);
    CHECK(dcpTestNgramRoundTrip(1, pattern, sizeof(pattern)) == 1);
    CHECK(dcpTestNgramRoundTrip(6, pattern, sizeof(pattern)) == 1);

    CHECK(dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, single, 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, abc, sizeof(abc)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, abra, sizeof(abra) - 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, text, sizeof(text) - 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, allBytes, sizeof(allBytes)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, pattern, sizeof(pattern)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, randomData, sizeof(randomData)) ==
          1);
    CHECK(dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, repeated, sizeof(repeated)) == 1);

    CHECK(dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, single, 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, abc, sizeof(abc)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, abra, sizeof(abra) - 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, text, sizeof(text) - 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, allBytes, sizeof(allBytes)) ==
          1);
    CHECK(dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, pattern, sizeof(pattern)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, randomData,
                                 sizeof(randomData)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, repeated, sizeof(repeated)) ==
          1);

    CHECK(dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, single, 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, abc, sizeof(abc)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, abra, sizeof(abra) - 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, text, sizeof(text) - 1) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, allBytes, sizeof(allBytes)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, pattern, sizeof(pattern)) == 1);
    CHECK(dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, randomData, sizeof(randomData)) ==
          1);
    CHECK(dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, repeated, sizeof(repeated)) == 1);

    CHECK(dcpTestCtwRoundTrip(8, single, 1) == 1);
    CHECK(dcpTestCtwRoundTrip(8, abc, sizeof(abc)) == 1);
    CHECK(dcpTestCtwRoundTrip(8, abra, sizeof(abra) - 1) == 1);
    CHECK(dcpTestCtwRoundTrip(8, text, sizeof(text) - 1) == 1);
    CHECK(dcpTestCtwRoundTrip(8, allBytes, sizeof(allBytes)) == 1);
    CHECK(dcpTestCtwRoundTrip(8, pattern, sizeof(pattern)) == 1);
    CHECK(dcpTestCtwRoundTrip(8, randomData, sizeof(randomData)) == 1);
    CHECK(dcpTestCtwRoundTrip(8, repeated, sizeof(repeated)) == 1);
    CHECK(dcpTestCtwRoundTrip(4, pattern, sizeof(pattern)) == 1);
    CHECK(dcpTestCtwRoundTrip(12, pattern, sizeof(pattern)) == 1);

    dcpTestTokenCheck(allBytes, sizeof(allBytes), 256, dcpTokenSingle, DCP_NULL);
}

static void dcpTestCompression(void)
{
    static const dcpU8 ppmText[] = "Data compression primitives: prediction by partial matching. "
                                   "Prediction by partial matching uses contexts. "
                                   "Contexts up to order five with escape method C. ";
    dcpU8 skewed[10000];
    dcpU8 repeated[5000];
    dcpU8 largeRepeated[20000];
    dcpU8 repeatedM[2000];
    dcpSize encodedLength;
    dcpSize index;

    dcpTestFillRepeated(skewed, sizeof(skewed), (dcpU8)'A');
    for (index = 0; index < 50; index++)
    {
        skewed[index * 197] = (dcpU8)('B' + (index % 3));
    }
    dcpTestMeasureSimple(DCP_CabacEncode, skewed, sizeof(skewed), &encodedLength);
    CHECK(encodedLength < sizeof(skewed) / 4);

    dcpTestFillRepeated(repeated, sizeof(repeated), (dcpU8)'x');
    dcpTestMeasureSimple(DCP_AcbEncode, repeated, sizeof(repeated), &encodedLength);
    CHECK(encodedLength < sizeof(repeated) / 2);

    dcpTestFillRepeated(largeRepeated, sizeof(largeRepeated), (dcpU8)'z');
    dcpTestMeasureSimple(DCP_DmcEncode, largeRepeated, sizeof(largeRepeated), &encodedLength);
    CHECK(encodedLength < sizeof(largeRepeated) / 4);

    dcpTestMeasureSimple(DCP_PpmEncode, ppmText, sizeof(ppmText) - 1, &encodedLength);
    CHECK(encodedLength < sizeof(ppmText) - 1);

    dcpTestFillRepeated(repeated, sizeof(repeated), (dcpU8)'z');
    {
        DCP_BitOutput *encoded;
        DCP_BitInput *inputStream;
        DCP_BitInput *encodedStream;
        DCP_BitOutput *decoded;
        DCP_Status status;

        CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&inputStream, repeated, sizeof(repeated)) == DCP_OK);
        status = DCP_NgramEncode(encoded, inputStream, sizeof(repeated), 4);
        DCP_DestroyBitInput(inputStream);
        CHECK(status == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        encodedLength = DCP_BitOutputSize(encoded);
        CHECK(encodedLength < sizeof(repeated) / 4);
        CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                          encodedLength) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_NgramDecode(encodedStream, decoded, sizeof(repeated)) == DCP_OK);
        DCP_DestroyBitInput(encodedStream);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == sizeof(repeated));
        CHECK(memcmp(DCP_BitOutputData(decoded), repeated, sizeof(repeated)) == 0);
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
    }

    dcpTestFillRepeated(repeatedM, sizeof(repeatedM), (dcpU8)'m');
    {
        DCP_BitOutput *encoded;
        DCP_BitInput *inputStream;
        DCP_BitInput *encodedStream;
        DCP_BitOutput *decoded;
        DCP_Status status;

        CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&inputStream, repeatedM, sizeof(repeatedM)) == DCP_OK);
        status = DCP_CtwEncode(encoded, inputStream, sizeof(repeatedM), 8);
        DCP_DestroyBitInput(inputStream);
        CHECK(status == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        encodedLength = DCP_BitOutputSize(encoded);
        CHECK(encodedLength < sizeof(repeatedM) / 2);
        CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                          encodedLength) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_CtwDecode(encodedStream, decoded, sizeof(repeatedM)) == DCP_OK);
        DCP_DestroyBitInput(encodedStream);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == sizeof(repeatedM));
        CHECK(memcmp(DCP_BitOutputData(decoded), repeatedM, sizeof(repeatedM)) == 0);
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
    }
}

static void dcpTestEmpty(void)
{
    static const dcpU8 empty[1] = {0};
    static const dcpU8 tokensEmpty[1] = {0};
    DCP_TokenDistribution distribution;
    DCP_TokenArithmeticHint hint;
    DCP_BitOutput *encoded;
    DCP_BitInput *input;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;

    dcpTestSimpleRoundTrip(DCP_PpmEncode, DCP_PpmDecode, empty, 0);
    CHECK(dcpTestEncodeSimple(DCP_PpmEncode, empty, 0, &encoded) == 1);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_BitOutputSize(encoded) == 5);
        DCP_DestroyBitOutput(encoded);
    }

    CHECK(dcpTestNgramRoundTrip(4, empty, 0) == 1);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, empty, 0) == DCP_OK);
    CHECK(DCP_NgramEncode(encoded, input, 0, 4) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == 6);
    DCP_DestroyBitOutput(encoded);

    dcpTestSimpleRoundTrip(DCP_AcbEncode, DCP_AcbDecode, empty, 0);
    CHECK(dcpTestEncodeSimple(DCP_AcbEncode, empty, 0, &encoded) == 1);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_BitOutputSize(encoded) == 0);
        DCP_DestroyBitOutput(encoded);
    }

    dcpTestSimpleRoundTrip(DCP_CabacEncode, DCP_CabacDecode, empty, 0);
    CHECK(dcpTestEncodeSimple(DCP_CabacEncode, empty, 0, &encoded) == 1);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_BitOutputSize(encoded) == 0);
        DCP_DestroyBitOutput(encoded);
    }

    dcpTestSimpleRoundTrip(DCP_DmcEncode, DCP_DmcDecode, empty, 0);
    CHECK(dcpTestEncodeSimple(DCP_DmcEncode, empty, 0, &encoded) == 1);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_BitOutputSize(encoded) == 0);
        DCP_DestroyBitOutput(encoded);
    }

    dcpTestCtwRoundTrip(8, empty, 0);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, empty, 0) == DCP_OK);
    CHECK(DCP_CtwEncode(encoded, input, 0, 8) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == 0);
    DCP_DestroyBitOutput(encoded);

    distribution.probability = dcpTokenUniform;
    distribution.userData = DCP_NULL;
    hint.tokenCount = 0;
    hint.alphabetSize = 4;
    hint.distribution = &distribution;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, tokensEmpty, 0) == DCP_OK);
    CHECK(DCP_TokenArithmeticEncode(encoded, input, &hint) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == 0);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, empty, 0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_TokenArithmeticDecode(encodedStream, decoded, &hint) == DCP_OK);
    DCP_DestroyBitInput(encodedStream);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == 0);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_CreateByteArrayBitInput(&input, empty, 0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CabacDecode(input, decoded, 0) == DCP_OK);
    CHECK(DCP_DmcDecode(input, decoded, 0) == DCP_OK);
    CHECK(DCP_AcbDecode(input, decoded, 0) == DCP_OK);
    CHECK(DCP_CtwDecode(input, decoded, 0) == DCP_OK);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitInput(input);
}

static void dcpTestMalformed(void)
{
    static const dcpU8 empty[1] = {0};
    static const dcpU8 zeros[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    static const dcpU8 ones[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    static const dcpU8 bitHit[1] = {0x80};
    static const dcpU8 oneByte[1] = {0x00};
    static const dcpU8 badOrder0[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    static const dcpU8 badOrder7[6] = {0x07, 0x00, 0x00, 0x00, 0x00, 0x00};
    static const dcpU8 badDepth0[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    static const dcpU8 badDepth13[6] = {0x0D, 0x00, 0x00, 0x00, 0x00, 0x00};
    static const dcpU8 depth8[1] = {0x08};
    static const dcpU8 order4[1] = {0x04};
    static const dcpU8 uniformTokens[12] = {0, 1, 2, 3, 3, 3, 2, 0, 1, 3, 3, 0};
    static const dcpU8 zeroTokens[2] = {0, 1};
    static const dcpU8 outOfAlphabet[1] = {2};
    DCP_TokenDistribution distribution;
    DCP_TokenArithmeticHint hint;
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;

    dcpTestExpectSimpleDecode(DCP_PpmDecode, empty, 0, 0, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_PpmDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_PpmDecode, oneByte, 1, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_AcbDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_AcbDecode, bitHit, 1, 1, DCP_ERROR_MALFORMED_INPUT);
    dcpTestExpectSimpleDecode(DCP_AcbDecode, oneByte, 1, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_CabacDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_CabacDecode, oneByte, 1, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_DmcDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_DmcDecode, oneByte, 1, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_CtwDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_CtwDecode, badDepth0, 6, 1, DCP_ERROR_MALFORMED_INPUT);
    dcpTestExpectSimpleDecode(DCP_CtwDecode, badDepth13, 6, 1, DCP_ERROR_MALFORMED_INPUT);
    dcpTestExpectSimpleDecode(DCP_CtwDecode, depth8, 1, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_NgramDecode, empty, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
    dcpTestExpectSimpleDecode(DCP_NgramDecode, badOrder0, 6, 1, DCP_ERROR_MALFORMED_INPUT);
    dcpTestExpectSimpleDecode(DCP_NgramDecode, badOrder7, 6, 1, DCP_ERROR_MALFORMED_INPUT);
    dcpTestExpectSimpleDecode(DCP_NgramDecode, order4, 1, 0, DCP_ERROR_TRUNCATED_INPUT);

    CHECK(DCP_CreateByteArrayBitInput(&inputStream, ones, sizeof(ones)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_PpmEncode(encoded, inputStream, 4) == DCP_OK);
    DCP_DestroyBitInput(inputStream);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded), 1) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_PpmDecode(encodedStream, decoded, 4) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_CreateByteArrayBitInput(&inputStream, zeros, sizeof(zeros)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_PpmEncode(encoded, inputStream, 4) == DCP_OK);
    DCP_DestroyBitInput(inputStream);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded), 1) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_PpmDecode(encodedStream, decoded, 1) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);

    distribution.probability = dcpTokenUniform;
    distribution.userData = DCP_NULL;
    hint.tokenCount = 12;
    hint.alphabetSize = 4;
    hint.distribution = &distribution;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, uniformTokens, sizeof(uniformTokens)) ==
          DCP_OK);
    CHECK(DCP_TokenArithmeticEncode(encoded, inputStream, &hint) == DCP_OK);
    DCP_DestroyBitInput(inputStream);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded), 1) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_TokenArithmeticDecode(encodedStream, decoded, &hint) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);

    distribution.probability = dcpTokenZero;
    hint.tokenCount = 2;
    hint.alphabetSize = 2;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, zeroTokens, 2) == DCP_OK);
    CHECK(DCP_TokenArithmeticEncode(encoded, inputStream, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(encoded);

    distribution.probability = dcpTokenOnlyFirst;
    hint.tokenCount = 2;
    hint.alphabetSize = 2;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, zeroTokens, 2) == DCP_OK);
    CHECK(DCP_TokenArithmeticEncode(encoded, inputStream, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(encoded);

    distribution.probability = dcpTokenNaN;
    hint.tokenCount = 2;
    hint.alphabetSize = 2;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, zeroTokens, 2) == DCP_OK);
    CHECK(DCP_TokenArithmeticEncode(encoded, inputStream, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(encoded);

    distribution.probability = dcpTokenUniform;
    hint.tokenCount = 1;
    hint.alphabetSize = 2;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&inputStream, outOfAlphabet, 1) == DCP_OK);
    CHECK(DCP_TokenArithmeticEncode(encoded, inputStream, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_CreateByteArrayBitInput(&inputStream, zeros, sizeof(zeros)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    distribution.probability = dcpTokenZero;
    hint.tokenCount = 1;
    hint.alphabetSize = 2;
    CHECK(DCP_TokenArithmeticDecode(inputStream, decoded, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(decoded);
}

static void dcpTestValidation(void)
{
    static const dcpU8 dummy[1] = {0};
    static const dcpU8 tokens[2] = {0, 1};
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_TokenDistribution distribution;
    DCP_TokenArithmeticHint hint;
    DCP_TokenArithmeticHint badHint;

    distribution.probability = dcpTokenUniform;
    distribution.userData = DCP_NULL;
    hint.tokenCount = 2;
    hint.alphabetSize = 2;
    hint.distribution = &distribution;

    CHECK(DCP_TokenArithmeticHintValidate(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    badHint = hint;
    badHint.alphabetSize = 0;
    CHECK(DCP_TokenArithmeticHintValidate(&badHint) == DCP_ERROR_INVALID_ARGUMENT);
    badHint = hint;
    badHint.alphabetSize = 257;
    CHECK(DCP_TokenArithmeticHintValidate(&badHint) == DCP_ERROR_INVALID_ARGUMENT);
    badHint = hint;
    badHint.distribution = DCP_NULL;
    CHECK(DCP_TokenArithmeticHintValidate(&badHint) == DCP_ERROR_INVALID_ARGUMENT);
    badHint = hint;
    distribution.probability = DCP_NULL;
    badHint.distribution = &distribution;
    CHECK(DCP_TokenArithmeticHintValidate(&badHint) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_PpmEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PpmDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_NgramEncode(DCP_NULL, DCP_NULL, 0, 4) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_NgramDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AcbEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AcbDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CabacEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CabacDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DmcEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DmcDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CtwEncode(DCP_NULL, DCP_NULL, 0, 8) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CtwDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TokenArithmeticEncode(DCP_NULL, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TokenArithmeticDecode(DCP_NULL, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TokenArithmeticEncode(DCP_NULL, DCP_NULL, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TokenArithmeticDecode(DCP_NULL, DCP_NULL, &hint) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_PpmEncodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PpmDecodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_NgramEncodeAlloc(DCP_NULL, DCP_NULL, 0, 4, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_NgramDecodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AcbEncodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AcbDecodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DmcEncodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DmcDecodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CtwEncodeAlloc(DCP_NULL, DCP_NULL, 0, 8, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CtwDecodeAlloc(DCP_NULL, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, dummy, 0) == DCP_OK);
    CHECK(DCP_NgramEncode(output, input, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_NgramEncode(output, input, 0, 7) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CtwEncode(output, input, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CtwEncode(output, input, 0, 13) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_NgramDecode(input, output, 0) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, tokens, 2) == DCP_OK);
    CHECK(DCP_NgramEncodeAlloc(output, input, 2, 4, DCP_DefaultAllocator()) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

int main(void)
{
    dcpTestVectors();
    dcpTestRoundTrips();
    dcpTestCompression();
    dcpTestEmpty();
    dcpTestMalformed();
    dcpTestValidation();

    if (gFailures != 0)
    {
        printf("%d contextual codec test(s) failed\n", gFailures);
        return 1;
    }
    printf("all contextual codec tests passed\n");
    return 0;
}
