/*
 * Floating-point tolerance policy for the lossy/tensor/columnar batch:
 * exact round trips allow 1e-9 to 1e-12 absolute error (double) or 1e-5
 * (float) depending on the operation; lossy quantizers are checked at
 * half-step or against the Java reference vectors (e.g. banding <= 0.5,
 * scalar <= 0.25 + 1e-9, clustering <= 1.0, exponential range relative
 * error < 0.02 at 12 bits, dynamic range <= 20/255 + 0.01, orthogonal
 * block absolute error <= maxAbsoluteError + 1e-4, PCA <= 1e-5).
 * All math is local (no libm); log/exp use range reduction and series
 * whose error is far below these tolerances for the tested ranges.
 */
#include "dcp/dcp.h"
#include "dcp/loss/banding.h"
#include "dcp/loss/bloomq.h"
#include "dcp/loss/cluster.h"
#include "dcp/loss/diffx.h"
#include "dcp/loss/dimsamp.h"
#include "dcp/loss/dynrange.h"
#include "dcp/loss/eigsamp.h"
#include "dcp/loss/exprng.h"
#include "dcp/loss/fractal.h"
#include "dcp/loss/groupq.h"
#include "dcp/loss/hll.h"
#include "dcp/loss/jlsketch.h"
#include "dcp/loss/kvdelta.h"
#include "dcp/loss/matryq.h"
#include "dcp/loss/orthblk.h"
#include "dcp/loss/periodw.h"
#include "dcp/loss/polyq.h"
#include "dcp/loss/regress.h"
#include "dcp/loss/scalarq.h"
#include "dcp/loss/topkdel.h"
#include "dcp/loss/ttpack.h"
#include "dcp/loss/vecq.h"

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

static int closeDouble(double expected, double actual, double tolerance)
{
    double difference;

    difference = expected - actual;
    if (difference < 0.0)
    {
        difference = -difference;
    }
    return difference <= tolerance ? 1 : 0;
}

static int closeFloat(float expected, float actual, float tolerance)
{
    float difference;

    difference = expected - actual;
    if (difference < 0.0f)
    {
        difference = -difference;
    }
    return difference <= tolerance ? 1 : 0;
}

static int hexToBytes(const char *hex, dcpU8 *out, dcpSize capacity, dcpSize *length)
{
    dcpSize count;
    dcpSize index;
    unsigned int high;
    unsigned int low;
    char first;
    char second;

    count = (dcpSize)strlen(hex);
    if (count % 2 != 0)
    {
        return 0;
    }
    count /= 2;
    if (count > capacity)
    {
        return 0;
    }
    for (index = 0; index < count; index++)
    {
        first = hex[index * 2];
        second = hex[index * 2 + 1];
        if (first >= '0' && first <= '9')
        {
            high = (unsigned int)(first - '0');
        }
        else if (first >= 'a' && first <= 'f')
        {
            high = (unsigned int)(first - 'a') + 10U;
        }
        else if (first >= 'A' && first <= 'F')
        {
            high = (unsigned int)(first - 'A') + 10U;
        }
        else
        {
            return 0;
        }
        if (second >= '0' && second <= '9')
        {
            low = (unsigned int)(second - '0');
        }
        else if (second >= 'a' && second <= 'f')
        {
            low = (unsigned int)(second - 'a') + 10U;
        }
        else if (second >= 'A' && second <= 'F')
        {
            low = (unsigned int)(second - 'A') + 10U;
        }
        else
        {
            return 0;
        }
        out[index] = (dcpU8)((high << 4) | low);
    }
    *length = count;
    return 1;
}

static DCP_BitOutput *newOutput(void)
{
    DCP_BitOutput *output;

    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    return output;
}

static int outputMatchesHex(DCP_BitOutput *output, const char *hex)
{
    dcpU8 expected[1024];
    dcpSize expectedLength;
    dcpSize actualLength;

    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    if (!hexToBytes(hex, expected, sizeof(expected), &expectedLength))
    {
        return 0;
    }
    actualLength = DCP_BitOutputSize(output);
    if (actualLength != expectedLength)
    {
        return 0;
    }
    return memcmp(DCP_BitOutputData(output), expected, expectedLength) == 0 ? 1 : 0;
}

static DCP_BitInput *inputFromHex(const char *hex, dcpU8 *storage, dcpSize storageCapacity)
{
    dcpSize length;
    DCP_BitInput *input;

    if (!hexToBytes(hex, storage, storageCapacity, &length))
    {
        return DCP_NULL;
    }
    input = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, storage, length) != DCP_OK)
    {
        return DCP_NULL;
    }
    return input;
}

static double bitsToDouble(dcpU64 bits)
{
    double value;

    value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void testBanding(void)
{
    static const char golden[] = "000000033fb999999999999a3ff0000000000000000000000000000100000002";
    double values[3];
    double readValues[3];
    double empty[1];
    dcpU8 storage[128];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;

    values[0] = 0.1;
    values[1] = 1.2;
    values[2] = 2.4;
    output = newOutput();
    CHECK(DCP_BandingWrite(output, values, 3, 1.0) == DCP_OK);
    CHECK(outputMatchesHex(output, golden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(golden, storage, sizeof(storage));
    CHECK(input != DCP_NULL);
    count = 0;
    CHECK(DCP_BandingRead(input, readValues, 3, &count) == DCP_OK);
    CHECK(count == 3);
    CHECK(closeDouble(0.6, readValues[0], 1e-12));
    CHECK(closeDouble(1.6, readValues[1], 1e-12));
    CHECK(closeDouble(2.6, readValues[2], 1e-12));
    DCP_DestroyBitInput(input);

    input = inputFromHex(golden, storage, sizeof(storage));
    count = 0;
    CHECK(DCP_BandingRead(input, readValues, 2, &count) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_BandingWrite(output, values, 3, 0.0) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_BandingWrite(output, empty, 0, 2.0) == DCP_OK);
    CHECK(DCP_IntegerWrite(output, 32U, 0) == DCP_OK);
    DCP_DestroyBitOutput(output);

    input = inputFromHex("0000000000000000000000000000000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_BandingRead(input, readValues, 3, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_BandingWrite(output, empty, 0, 1.0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output) - 1) == DCP_OK);
    count = 0;
    CHECK(DCP_BandingRead(input, readValues, 3, &count) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testBloomFilter(void)
{
    static const char golden[] = "00000040000000030130000100401204";
    static const char goldenBits[] = "800c008000024820";
    DCP_BloomFilter *filter;
    DCP_BloomFilter *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU8 storage[128];
    dcpU8 bits[16];
    dcpSize byteCount;
    dcpSize bitCount;
    dcpSize hashCount;
    dcpBool contained;
    dcpSize index;
    int falsePositives;

    CHECK(DCP_BloomFilterCreate(&filter, 64, 3, DCP_NULL) == DCP_OK);
    CHECK(DCP_BloomFilterAdd(filter, 1) == DCP_OK);
    CHECK(DCP_BloomFilterAdd(filter, 7) == DCP_OK);
    CHECK(DCP_BloomFilterAdd(filter, -5) == DCP_OK);
    CHECK(DCP_BloomFilterMightContain(filter, 7, &contained) == DCP_OK);
    CHECK(contained != DCP_FALSE);
    CHECK(DCP_BloomFilterBitCount(filter, &bitCount) == DCP_OK);
    CHECK(bitCount == 64);
    CHECK(DCP_BloomFilterHashCount(filter, &hashCount) == DCP_OK);
    CHECK(hashCount == 3);
    output = newOutput();
    CHECK(DCP_BloomFilterWrite(filter, output) == DCP_OK);
    CHECK(outputMatchesHex(output, golden));
    DCP_DestroyBitOutput(output);

    byteCount = 0;
    CHECK(DCP_BloomFilterBits(filter, bits, sizeof(bits), &byteCount) == DCP_OK);
    CHECK(byteCount == 8);
    {
        dcpU8 expectedBits[16];
        dcpSize expectedLength;
        CHECK(hexToBytes(goldenBits, expectedBits, sizeof(expectedBits), &expectedLength));
        CHECK(expectedLength == byteCount);
        CHECK(memcmp(bits, expectedBits, byteCount) == 0);
    }
    CHECK(DCP_BloomFilterBits(filter, bits, 2, &byteCount) == DCP_ERROR_BUFFER_TOO_SMALL);

    input = inputFromHex(golden, storage, sizeof(storage));
    decoded = DCP_NULL;
    CHECK(DCP_BloomFilterRead(&decoded, input, DCP_NULL) == DCP_OK);
    CHECK(decoded != DCP_NULL);
    CHECK(DCP_BloomFilterMightContain(decoded, 1, &contained) == DCP_OK);
    CHECK(contained != DCP_FALSE);
    CHECK(DCP_BloomFilterMightContain(decoded, 7, &contained) == DCP_OK);
    CHECK(contained != DCP_FALSE);
    CHECK(DCP_BloomFilterMightContain(decoded, -5, &contained) == DCP_OK);
    CHECK(contained != DCP_FALSE);
    DCP_BloomFilterDestroy(decoded);
    DCP_DestroyBitInput(input);

    DCP_BloomFilterDestroy(filter);
    DCP_BloomFilterDestroy(DCP_NULL);
    CHECK(DCP_BloomFilterCreate(&filter, 0, 1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BloomFilterCreate(&filter, 1, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_BloomFilterCreate(&filter, 2048, 5, DCP_NULL) == DCP_OK);
    for (index = 0; index < 100; index++)
    {
        CHECK(DCP_BloomFilterAdd(filter, (dcpI64)index) == DCP_OK);
    }
    for (index = 0; index < 100; index++)
    {
        CHECK(DCP_BloomFilterMightContain(filter, (dcpI64)index, &contained) == DCP_OK);
        CHECK(contained != DCP_FALSE);
    }
    falsePositives = 0;
    for (index = 1000; index < 2000; index++)
    {
        CHECK(DCP_BloomFilterMightContain(filter, (dcpI64)index, &contained) == DCP_OK);
        if (contained != DCP_FALSE)
        {
            falsePositives++;
        }
    }
    CHECK(falsePositives < 50);
    DCP_BloomFilterDestroy(filter);

    input = inputFromHex("0000000000000001", storage, sizeof(storage));
    decoded = DCP_NULL;
    CHECK(DCP_BloomFilterRead(&decoded, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    CHECK(decoded == DCP_NULL);
    DCP_DestroyBitInput(input);

    input = inputFromHex("0000004000000003", storage, sizeof(storage));
    decoded = DCP_NULL;
    CHECK(DCP_BloomFilterRead(&decoded, input, DCP_NULL) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testClustering(void)
{
    static const char golden[] = "0000000600000002000000013fe000000000000040592000000000001c";
    double values[6];
    double readValues[6];
    double empty[1];
    dcpU8 storage[128];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;
    dcpSize index;

    values[0] = 0.0;
    values[1] = 0.5;
    values[2] = 1.0;
    values[3] = 100.0;
    values[4] = 100.5;
    values[5] = 101.0;
    output = newOutput();
    CHECK(DCP_ClusteringWrite(output, values, 6, 2, 10) == DCP_OK);
    CHECK(outputMatchesHex(output, golden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(golden, storage, sizeof(storage));
    count = 0;
    CHECK(DCP_ClusteringRead(input, readValues, 6, &count) == DCP_OK);
    CHECK(count == 6);
    for (index = 0; index < 3; index++)
    {
        CHECK(closeDouble(0.5, readValues[index], 1e-9));
    }
    for (index = 3; index < 6; index++)
    {
        CHECK(closeDouble(100.5, readValues[index], 1e-9));
    }
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_ClusteringWrite(output, values, 6, 0, 10) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ClusteringWrite(output, values, 6, 257, 10) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_ClusteringWrite(output, empty, 0, 2, 3) == DCP_OK);
    DCP_DestroyBitOutput(output);
    input = inputFromHex("0000000000000001000000013fe0000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_ClusteringRead(input, readValues, 2, &count) == DCP_OK);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);

    input = inputFromHex("0000000000000001000000003fe0000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_ClusteringRead(input, readValues, 2, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    input = inputFromHex("0000000100000001000000013fe0000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_ClusteringRead(input, readValues, 1, &count) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testDifferential(void)
{
    double values[5];
    double deltas[5];
    double restored[5];
    double readValues[5];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;

    values[0] = 1.5;
    values[1] = 2.0;
    values[2] = 10.0;
    values[3] = 9.5;
    values[4] = 100.0;
    CHECK(DCP_DifferentialTransform(values, 5, deltas) == DCP_OK);
    CHECK(closeDouble(1.5, deltas[0], 0.0));
    CHECK(closeDouble(0.5, deltas[1], 1e-12));
    CHECK(closeDouble(-0.5, deltas[3], 1e-12));
    CHECK(DCP_DifferentialInverse(deltas, 5, restored) == DCP_OK);
    CHECK(DCP_DifferentialTransform(DCP_NULL, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_DifferentialInverse(DCP_NULL, 0, DCP_NULL) == DCP_OK);

    output = newOutput();
    CHECK(DCP_DifferentialWrite(output, values, 5) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 0;
    CHECK(DCP_DifferentialRead(input, readValues, 5, &count) == DCP_OK);
    CHECK(count == 5);
    {
        dcpSize index;
        for (index = 0; index < 5; index++)
        {
            CHECK(closeDouble(values[index], readValues[index], 1e-9));
        }
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_DifferentialWrite(output, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 7;
    CHECK(DCP_DifferentialRead(input, readValues, 5, &count) == DCP_OK);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    {
        dcpU8 storage[64];
        DCP_BitInput *malformed;
        output = newOutput();
        CHECK(DCP_IntegerWrite(output, 32U, -1) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
        memcpy(storage, DCP_BitOutputData(output), DCP_BitOutputSize(output));
        CHECK(DCP_CreateByteArrayBitInput(&malformed, storage, DCP_BitOutputSize(output)) ==
              DCP_OK);
        count = 0;
        CHECK(DCP_DifferentialRead(malformed, readValues, 5, &count) == DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(malformed);
        DCP_DestroyBitOutput(output);
    }
}

static void testDynamicRange(void)
{
    static const char golden[] = "0000000500000008c0240000000000004024000000000000007380bfff";
    double values[5];
    double readValues[5];
    double expected[5];
    double empty[1];
    double invalid[1];
    dcpU8 storage[128];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;
    dcpSize index;

    values[0] = -10.0;
    values[1] = -1.0;
    values[2] = 0.0;
    values[3] = 5.0;
    values[4] = 10.0;
    expected[0] = -10.0;
    expected[1] = -0.98039215686274506;
    expected[2] = 0.0392156862745098;
    expected[3] = 4.980392156862745;
    expected[4] = 10.0;
    output = newOutput();
    CHECK(DCP_DynamicRangeWrite(output, values, 5, 8) == DCP_OK);
    CHECK(outputMatchesHex(output, golden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(golden, storage, sizeof(storage));
    count = 0;
    CHECK(DCP_DynamicRangeRead(input, readValues, 5, &count) == DCP_OK);
    CHECK(count == 5);
    for (index = 0; index < 5; index++)
    {
        CHECK(closeDouble(expected[index], readValues[index], 1e-9));
    }
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_DynamicRangeWrite(output, empty, 0, 8) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 0;
    CHECK(DCP_DynamicRangeRead(input, readValues, 5, &count) == DCP_OK);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_DynamicRangeWrite(output, values, 5, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DynamicRangeWrite(output, values, 5, 33) == DCP_ERROR_INVALID_ARGUMENT);
    invalid[0] = bitsToDouble((((dcpU64)0x7FF80000U) << 32));
    CHECK(DCP_DynamicRangeWrite(output, invalid, 1, 8) == DCP_ERROR_INVALID_ARGUMENT);
    invalid[0] = bitsToDouble((((dcpU64)0x7FF00000U) << 32));
    CHECK(DCP_DynamicRangeWrite(output, invalid, 1, 8) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    input =
        inputFromHex("000000010000000800000000000000000000000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_DynamicRangeRead(input, readValues, 5, &count) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_IntegerWrite(output, 32U, 0) == DCP_OK);
    CHECK(DCP_IntegerWrite(output, 32U, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 64U, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 64U, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 0;
    CHECK(DCP_DynamicRangeRead(input, readValues, 5, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testExponentialRange(void)
{
    static const char golden[] =
        "000000070000000cc01ba18a998fffa0401ba18a998fffa00002ab555800aaad55fff0";
    double values[7];
    double readValues[7];
    double relativeError;
    double invalid[1];
    dcpU8 storage[128];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;
    dcpSize index;

    values[0] = 0.001;
    values[1] = 0.01;
    values[2] = 0.1;
    values[3] = 1.0;
    values[4] = 10.0;
    values[5] = 100.0;
    values[6] = 1000.0;
    input = inputFromHex(golden, storage, sizeof(storage));
    count = 0;
    CHECK(DCP_ExponentialRangeRead(input, readValues, 7, &count) == DCP_OK);
    CHECK(count == 7);
    for (index = 0; index < 7; index++)
    {
        relativeError = readValues[index] - values[index];
        if (relativeError < 0.0)
        {
            relativeError = -relativeError;
        }
        relativeError = relativeError / values[index];
        CHECK(relativeError < 0.02);
    }
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_ExponentialRangeWrite(output, values, 7, 12) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 0;
    CHECK(DCP_ExponentialRangeRead(input, readValues, 7, &count) == DCP_OK);
    CHECK(count == 7);
    for (index = 0; index < 7; index++)
    {
        relativeError = readValues[index] - values[index];
        if (relativeError < 0.0)
        {
            relativeError = -relativeError;
        }
        relativeError = relativeError / values[index];
        CHECK(relativeError < 0.02);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    invalid[0] = 0.0;
    CHECK(DCP_ExponentialRangeWrite(output, invalid, 1, 8) == DCP_ERROR_INVALID_ARGUMENT);
    invalid[0] = -1.0;
    CHECK(DCP_ExponentialRangeWrite(output, invalid, 1, 8) == DCP_ERROR_INVALID_ARGUMENT);
    invalid[0] = bitsToDouble((((dcpU64)0x7FF00000U) << 32));
    CHECK(DCP_ExponentialRangeWrite(output, invalid, 1, 8) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ExponentialRangeWrite(output, values, 7, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ExponentialRangeWrite(output, values, 7, 33) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_ExponentialRangeWrite(output, DCP_NULL, 0, 8) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 3;
    CHECK(DCP_ExponentialRangeRead(input, readValues, 7, &count) == DCP_OK);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    input = inputFromHex("0000000700000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_ExponentialRangeRead(input, readValues, 7, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testFractalAndPeriodic(void)
{
    static const char fractalGolden[] =
        "0000000b000000020000000600000000000000004010000000000000402000000000000040280000"
        "0000000040300000000000004034000000000000";
    static const char periodicGolden[] =
        "0000000c00000003000000033ff000000000000040000000000000004008000000000000";
    double linear[11];
    double readValues[11];
    double patternValues[12];
    double readPattern[12];
    dcpU8 storage[256];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;
    dcpSize index;

    for (index = 0; index < 11; index++)
    {
        linear[index] = (double)index * 2.0;
    }
    output = newOutput();
    CHECK(DCP_FractalWrite(output, linear, 11, 2) == DCP_OK);
    CHECK(outputMatchesHex(output, fractalGolden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(fractalGolden, storage, sizeof(storage));
    count = 0;
    CHECK(DCP_FractalRead(input, readValues, 11, &count) == DCP_OK);
    CHECK(count == 11);
    for (index = 0; index < 11; index++)
    {
        CHECK(closeDouble(linear[index], readValues[index], 1e-9));
    }
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_FractalWrite(output, linear, 11, 0) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_FractalWrite(output, DCP_NULL, 0, 3) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 0;
    CHECK(DCP_FractalRead(input, readValues, 11, &count) == DCP_OK);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    input = inputFromHex("0000000300000002", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_FractalRead(input, readValues, 11, &count) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    for (index = 0; index < 12; index++)
    {
        patternValues[index] = (double)((index % 3) + 1);
    }
    output = newOutput();
    CHECK(DCP_PeriodicWaveWrite(output, patternValues, 12, 3) == DCP_OK);
    CHECK(outputMatchesHex(output, periodicGolden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(periodicGolden, storage, sizeof(storage));
    count = 0;
    CHECK(DCP_PeriodicWaveRead(input, readPattern, 12, &count) == DCP_OK);
    CHECK(count == 12);
    for (index = 0; index < 12; index++)
    {
        CHECK(closeDouble(patternValues[index], readPattern[index], 1e-9));
    }
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_PeriodicWaveWrite(output, patternValues, 12, 0) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    input = inputFromHex("0000000c0000000300000002", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_PeriodicWaveRead(input, readPattern, 12, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testDimensionalSampler(void)
{
    static const char golden[] =
        "000000030000000200000000000000023ff000000000000040080000000000004010000000000000"
        "4018000000000000401c0000000000004022000000000000";
    double points[9];
    double sampled[6];
    double readSampled[6];
    dcpSize dimensions[2];
    dcpSize readDimensions[2];
    dcpSize count;
    dcpSize rowsOut;
    dcpSize columnsOut;
    dcpU8 storage[256];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize index;

    for (index = 0; index < 9; index++)
    {
        points[index] = (double)(index + 1);
    }
    dimensions[0] = 0;
    dimensions[1] = 2;
    CHECK(DCP_DimSamplerSample(points, 3, 3, dimensions, 2, sampled) == DCP_OK);
    CHECK(closeDouble(1.0, sampled[0], 0.0));
    CHECK(closeDouble(3.0, sampled[1], 0.0));
    CHECK(closeDouble(7.0, sampled[4], 0.0));
    CHECK(closeDouble(9.0, sampled[5], 0.0));

    output = newOutput();
    CHECK(DCP_DimSamplerWrite(output, points, 3, 3, dimensions, 2) == DCP_OK);
    CHECK(outputMatchesHex(output, golden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(golden, storage, sizeof(storage));
    rowsOut = 0;
    columnsOut = 0;
    CHECK(DCP_DimSamplerRead(input, readSampled, 6, &rowsOut, &columnsOut) == DCP_OK);
    CHECK(rowsOut == 3);
    CHECK(columnsOut == 2);
    for (index = 0; index < 6; index++)
    {
        CHECK(closeDouble(sampled[index], readSampled[index], 1e-12));
    }
    DCP_DestroyBitInput(input);

    input = inputFromHex(golden, storage, sizeof(storage));
    count = 0;
    CHECK(DCP_DimSamplerReadDimensions(input, readDimensions, 2, &count) == DCP_OK);
    CHECK(count == 2);
    CHECK(readDimensions[0] == 0);
    CHECK(readDimensions[1] == 2);
    DCP_DestroyBitInput(input);

    {
        double flat[6];
        CHECK(DCP_DimSamplerFlatten(sampled, 3, 2, flat) == DCP_OK);
        CHECK(closeDouble(sampled[5], flat[5], 0.0));
    }

    dimensions[0] = 3;
    CHECK(DCP_DimSamplerSample(points, 3, 3, dimensions, 1, sampled) == DCP_ERROR_INVALID_ARGUMENT);
    output = newOutput();
    CHECK(DCP_DimSamplerWrite(output, points, 3, 3, dimensions, 1) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    input = inputFromHex(golden, storage, sizeof(storage));
    rowsOut = 0;
    columnsOut = 0;
    CHECK(DCP_DimSamplerRead(input, readSampled, 5, &rowsOut, &columnsOut) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitInput(input);

    input = inputFromHex("ffffffff00000002", storage, sizeof(storage));
    rowsOut = 0;
    columnsOut = 0;
    CHECK(DCP_DimSamplerRead(input, readSampled, 6, &rowsOut, &columnsOut) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testEigenvalueSampler(void)
{
    static const char golden2[] =
        "0000000500000002000000020000000240000000000000004010000000000000000000023fdc9f25"
        "c5bfedda3fec9f25c5bfedda000000020000000000000000000000000000000000000002c011e3779b"
        "97f4a8000000000000000000000002c001e3779b97f4a800000000000000000000000200000000000"
        "000000000000000000000000000024001e3779b97f4a80000000000000000000000024011e3779b97"
        "f4a80000000000000000";
    double data[10];
    double sampled[10];
    double readValues[10];
    dcpU8 storage[512];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize rowsOut;
    dcpSize columnsOut;
    dcpSize row;
    dcpSize dim;

    data[0] = 0.0;
    data[1] = 0.0;
    data[2] = 1.0;
    data[3] = 2.0;
    data[4] = 2.0;
    data[5] = 4.0;
    data[6] = 3.0;
    data[7] = 6.0;
    data[8] = 4.0;
    data[9] = 8.0;
    CHECK(DCP_EigenSamplerSample(data, 5, 2, 1, sampled) == DCP_OK);
    for (row = 0; row < 5; row++)
    {
        for (dim = 0; dim < 2; dim++)
        {
            CHECK(closeDouble(data[row * 2 + dim], sampled[row * 2 + dim], 1e-5));
        }
    }

    input = inputFromHex(golden2, storage, sizeof(storage));
    CHECK(input != DCP_NULL);
    rowsOut = 0;
    columnsOut = 0;
    CHECK(DCP_EigenSamplerRead(input, readValues, 10, &rowsOut, &columnsOut) == DCP_OK);
    CHECK(rowsOut == 5);
    CHECK(columnsOut == 2);
    for (row = 0; row < 5; row++)
    {
        for (dim = 0; dim < 2; dim++)
        {
            CHECK(closeDouble(data[row * 2 + dim], readValues[row * 2 + dim], 1e-5));
        }
    }
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_EigenSamplerWrite(output, data, 5, 2, 2) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    rowsOut = 0;
    columnsOut = 0;
    CHECK(DCP_EigenSamplerRead(input, readValues, 10, &rowsOut, &columnsOut) == DCP_OK);
    CHECK(rowsOut == 5);
    CHECK(columnsOut == 2);
    for (row = 0; row < 5; row++)
    {
        for (dim = 0; dim < 2; dim++)
        {
            CHECK(closeDouble(data[row * 2 + dim], readValues[row * 2 + dim], 1e-5));
        }
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_EigenSamplerWrite(output, DCP_NULL, 0, 0, 0) == DCP_OK);
    CHECK(outputMatchesHex(output, "000000000000000000000000"));
    DCP_DestroyBitOutput(output);

    input = inputFromHex("000000000000000000000000", storage, sizeof(storage));
    rowsOut = 1;
    columnsOut = 1;
    CHECK(DCP_EigenSamplerRead(input, readValues, 10, &rowsOut, &columnsOut) == DCP_OK);
    CHECK(rowsOut == 0);
    CHECK(columnsOut == 0);
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_EigenSamplerWrite(output, data, 5, 2, 3) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_EigenSamplerWrite(output, data, 5, 0, 1) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    input = inputFromHex("000000050000000200000003", storage, sizeof(storage));
    rowsOut = 0;
    columnsOut = 0;
    CHECK(DCP_EigenSamplerRead(input, readValues, 10, &rowsOut, &columnsOut) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testScalarQuantizer(void)
{
    static const char golden[] = "000000033fe0000000000000800000020000000100000005";
    double values[3];
    double readValues[3];
    double empty[1];
    dcpI32 quantized[3];
    dcpI8 bytes[2];
    double byteValues[2];
    dcpU8 storage[128];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;
    double stepOut;
    double one;
    dcpI32 oneQ;

    values[0] = -1.2;
    values[1] = 0.3;
    values[2] = 2.7;
    output = newOutput();
    CHECK(DCP_ScalarWrite(output, values, 3, 0.5) == DCP_OK);
    CHECK(outputMatchesHex(output, golden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(golden, storage, sizeof(storage));
    count = 0;
    stepOut = 0.0;
    CHECK(DCP_ScalarRead(input, readValues, 3, &count, &stepOut) == DCP_OK);
    CHECK(count == 3);
    CHECK(closeDouble(0.5, stepOut, 0.0));
    CHECK(closeDouble(-1.0, readValues[0], 1e-9));
    CHECK(closeDouble(0.5, readValues[1], 1e-9));
    CHECK(closeDouble(2.5, readValues[2], 1e-9));
    DCP_DestroyBitInput(input);

    CHECK(DCP_ScalarQuantize(values, 3, 0.5, quantized) == DCP_OK);
    CHECK(quantized[0] == -2);
    CHECK(quantized[1] == 1);
    CHECK(quantized[2] == 5);
    CHECK(DCP_ScalarQuantizeValue(1.0, 0.5, &oneQ) == DCP_OK);
    CHECK(oneQ == 2);
    CHECK(DCP_ScalarDequantizeValue(oneQ, 0.5, &one) == DCP_OK);
    CHECK(closeDouble(1.0, one, 0.0));
    bytes[0] = -2;
    bytes[1] = 3;
    CHECK(DCP_ScalarDequantizeBytes(bytes, 2, 0.25, byteValues) == DCP_OK);
    CHECK(closeDouble(-0.5, byteValues[0], 0.0));
    CHECK(closeDouble(0.75, byteValues[1], 0.0));

    output = newOutput();
    CHECK(DCP_ScalarWrite(output, values, 3, 0.0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ScalarWrite(output, values, 3, -1.0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ScalarQuantizeValue(bitsToDouble((((dcpU64)0x7FF00000U) << 32)), 1.0, &oneQ) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ScalarQuantizeValue(1.0e300, 1.0e-30, &oneQ) == DCP_ERROR_OVERFLOW);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_ScalarWrite(output, empty, 0, 0.25) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 9;
    CHECK(DCP_ScalarRead(input, readValues, 3, &count, DCP_NULL) == DCP_OK);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    input = inputFromHex("000000013fe0000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_ScalarRead(input, readValues, 3, &count, DCP_NULL) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    input = inputFromHex("000000023fe0000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_ScalarRead(input, readValues, 1, &count, DCP_NULL) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitInput(input);
}

static void testRegressionAndPolynomial(void)
{
    static const char regressionGolden[] = "0000000540080000000000004000000000000000";
    static const char polynomialGolden[] =
        "0000000600000002000000033ff00000000000323fffffffffffffb03fe000000000001e";
    double linear[5];
    double quadratic[6];
    double readValues[6];
    double intercept;
    double slope;
    double coefficients[9];
    dcpU8 storage[256];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize count;
    dcpSize index;

    linear[0] = 3.0;
    linear[1] = 5.0;
    linear[2] = 7.0;
    linear[3] = 9.0;
    linear[4] = 11.0;
    CHECK(DCP_RegressionFitLinear(linear, 5, &intercept, &slope) == DCP_OK);
    CHECK(closeDouble(3.0, intercept, 1e-12));
    CHECK(closeDouble(2.0, slope, 1e-12));
    CHECK(DCP_RegressionFitLinear(DCP_NULL, 0, &intercept, &slope) == DCP_OK);
    CHECK(closeDouble(0.0, intercept, 0.0));
    CHECK(closeDouble(0.0, slope, 0.0));

    output = newOutput();
    CHECK(DCP_RegressionWrite(output, linear, 5) == DCP_OK);
    CHECK(outputMatchesHex(output, regressionGolden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(regressionGolden, storage, sizeof(storage));
    count = 0;
    CHECK(DCP_RegressionRead(input, readValues, 5, &count) == DCP_OK);
    CHECK(count == 5);
    for (index = 0; index < 5; index++)
    {
        CHECK(closeDouble(linear[index], readValues[index], 1e-9));
    }
    DCP_DestroyBitInput(input);

    for (index = 0; index < 6; index++)
    {
        quadratic[index] = 1.0 + 2.0 * (double)index + 0.5 * (double)index * (double)index;
    }
    CHECK(DCP_PolynomialFit(quadratic, 6, 2, coefficients, 3) == DCP_OK);
    CHECK(closeDouble(1.0, coefficients[0], 1e-9));
    CHECK(closeDouble(2.0, coefficients[1], 1e-9));
    CHECK(closeDouble(0.5, coefficients[2], 1e-9));

    output = newOutput();
    CHECK(DCP_PolynomialWrite(output, quadratic, 6, 2) == DCP_OK);
    CHECK(outputMatchesHex(output, polynomialGolden));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 0;
    CHECK(DCP_PolynomialRead(input, readValues, 6, &count) == DCP_OK);
    CHECK(count == 6);
    for (index = 0; index < 6; index++)
    {
        CHECK(closeDouble(quadratic[index], readValues[index], 1e-5));
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_PolynomialWrite(output, linear, 5, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    count = 0;
    CHECK(DCP_PolynomialRead(input, readValues, 5, &count) == DCP_OK);
    CHECK(count == 5);
    for (index = 0; index < 5; index++)
    {
        CHECK(closeDouble(linear[index], readValues[index], 1e-6));
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_PolynomialWrite(output, linear, 5, 9) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PolynomialFit(linear, 5, 9, coefficients, 9) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PolynomialFit(linear, 5, 2, coefficients, 2) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_RegressionWrite(output, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_PolynomialWrite(output, DCP_NULL, 0, 0) == DCP_OK);
    DCP_DestroyBitOutput(output);

    input = inputFromHex("0000000500000009", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_PolynomialRead(input, readValues, 6, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    input = inputFromHex("8000000100000000000000000000000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_RegressionRead(input, readValues, 5, &count) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    input = inputFromHex("000000010000000000000000", storage, sizeof(storage));
    count = 0;
    CHECK(DCP_RegressionRead(input, readValues, 1, &count) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testHyperLogLog(void)
{
    DCP_HyperLogLog *sketch;
    DCP_HyperLogLog *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    double estimate;
    double decodedEstimate;
    double goldenEstimate;
    dcpSize precision;
    dcpSize registerCount;
    dcpU8 registers[256];
    dcpU8 storage[512];
    dcpI64 value;
    dcpSize index;
    int nonzeroRegisters;

    CHECK(DCP_HyperLogLogCreate(&sketch, 12, DCP_NULL) == DCP_OK);
    for (value = 0; value < 5000; value++)
    {
        CHECK(DCP_HyperLogLogAdd(sketch, value) == DCP_OK);
    }
    CHECK(DCP_HyperLogLogEstimate(sketch, &estimate) == DCP_OK);
    CHECK(estimate > 4000.0 && estimate < 6000.0);
    output = newOutput();
    CHECK(DCP_HyperLogLogWrite(sketch, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    decoded = DCP_NULL;
    CHECK(DCP_HyperLogLogRead(&decoded, input, DCP_NULL) == DCP_OK);
    CHECK(decoded != DCP_NULL);
    CHECK(DCP_HyperLogLogEstimate(decoded, &decodedEstimate) == DCP_OK);
    CHECK(closeDouble(estimate, decodedEstimate, 0.5));
    CHECK(DCP_HyperLogLogPrecision(decoded, &precision) == DCP_OK);
    CHECK(precision == 12);
    DCP_HyperLogLogDestroy(decoded);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_HyperLogLogDestroy(sketch);

    CHECK(DCP_HyperLogLogCreate(&sketch, 8, DCP_NULL) == DCP_OK);
    for (value = 0; value < 100; value++)
    {
        CHECK(DCP_HyperLogLogAdd(sketch, value) == DCP_OK);
    }
    CHECK(DCP_HyperLogLogEstimate(sketch, &estimate) == DCP_OK);
    goldenEstimate = 103.299555322;
    CHECK(closeDouble(goldenEstimate, estimate, 1e-6));
    CHECK(DCP_HyperLogLogRegisters(sketch, registers, sizeof(registers), &registerCount) == DCP_OK);
    CHECK(registerCount == 256);
    nonzeroRegisters = 0;
    for (index = 0; index < registerCount; index++)
    {
        if (registers[index] != 0)
        {
            nonzeroRegisters++;
        }
    }
    CHECK(nonzeroRegisters > 0);
    CHECK(DCP_HyperLogLogRegisters(sketch, registers, 4, &registerCount) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_HyperLogLogDestroy(sketch);

    CHECK(DCP_HyperLogLogCreate(&sketch, 3, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_HyperLogLogCreate(&sketch, 17, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_HyperLogLogCreate(&sketch, 4, DCP_NULL) == DCP_OK);
    DCP_HyperLogLogDestroy(sketch);
    CHECK(DCP_HyperLogLogCreate(&sketch, 16, DCP_NULL) == DCP_OK);
    DCP_HyperLogLogDestroy(sketch);

    input = inputFromHex("0003", storage, sizeof(storage));
    decoded = DCP_NULL;
    CHECK(DCP_HyperLogLogRead(&decoded, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    input = inputFromHex("0008", storage, sizeof(storage));
    decoded = DCP_NULL;
    CHECK(DCP_HyperLogLogRead(&decoded, input, DCP_NULL) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testGroupWiseQuantizer(void)
{
    float values[6];
    float expectedInt4[6];
    float expectedNf4[6];
    float expectedInt3[6];
    float restored[6];
    float scales[8];
    float outlierValues[8];
    dcpI8 codes[8];
    dcpSize outlierCounts[8];
    dcpSize outlierIndices[8];
    DCP_GroupWiseQuantized *quantized;
    DCP_GroupFormat format;
    dcpSize count;
    dcpSize groupSize;
    dcpSize outlierLimit;
    dcpSize groupCount;
    dcpSize index;

    values[0] = 1.0f;
    values[1] = -2.0f;
    values[2] = 0.5f;
    values[3] = 10.0f;
    values[4] = -0.25f;
    values[5] = 0.75f;
    expectedInt4[0] = 1.0f;
    expectedInt4[1] = -2.0f;
    expectedInt4[2] = 0.428571463f;
    expectedInt4[3] = 10.0f;
    expectedInt4[4] = -0.214285716f;
    expectedInt4[5] = 0.75f;
    expectedNf4[0] = 0.795803010f;
    expectedNf4[1] = -1.84773433f;
    expectedNf4[2] = 0.795803010f;
    expectedNf4[3] = 10.0f;
    expectedNf4[4] = -0.213331044f;
    expectedNf4[5] = 0.75f;
    expectedInt3[0] = 1.33333337f;
    expectedInt3[1] = -2.0f;
    expectedInt3[2] = 0.0f;
    expectedInt3[3] = 10.0f;
    expectedInt3[4] = -0.25f;
    expectedInt3[5] = 0.75f;

    CHECK(DCP_GroupWiseQuantize(&quantized, values, 6, 3, DCP_GROUP_FORMAT_INT4, 1, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_GroupWiseValueCount(quantized, &count) == DCP_OK);
    CHECK(count == 6);
    CHECK(DCP_GroupWiseGroupSize(quantized, &groupSize) == DCP_OK);
    CHECK(groupSize == 3);
    CHECK(DCP_GroupWiseFormatGet(quantized, &format) == DCP_OK);
    CHECK(format == DCP_GROUP_FORMAT_INT4);
    CHECK(DCP_GroupWiseOutlierLimit(quantized, &outlierLimit) == DCP_OK);
    CHECK(outlierLimit == 1);
    CHECK(DCP_GroupWiseGroupCount(quantized, &groupCount) == DCP_OK);
    CHECK(groupCount == 2);
    CHECK(DCP_GroupWiseScales(quantized, scales, 8) == DCP_OK);
    CHECK(closeFloat(0.14285715f, scales[0], 1e-6f));
    CHECK(closeFloat(0.10714286f, scales[1], 1e-6f));
    CHECK(DCP_GroupWiseCodes(quantized, codes, 8) == DCP_OK);
    CHECK(codes[0] == 7);
    CHECK(codes[1] == 0);
    CHECK(codes[2] == 3);
    CHECK(codes[3] == 0);
    CHECK(codes[4] == -2);
    CHECK(codes[5] == 7);
    CHECK(DCP_GroupWiseOutlierCounts(quantized, outlierCounts, 8) == DCP_OK);
    CHECK(outlierCounts[0] == 1);
    CHECK(outlierCounts[1] == 1);
    CHECK(DCP_GroupWiseOutlierIndices(quantized, outlierIndices, 8) == DCP_OK);
    CHECK(outlierIndices[0] == 1);
    CHECK(outlierIndices[3] == 3);
    CHECK(DCP_GroupWiseOutlierValues(quantized, outlierValues, 8) == DCP_OK);
    CHECK(outlierValues[0] == -2.0f);
    CHECK(outlierValues[3] == 10.0f);
    CHECK(DCP_GroupWiseDequantize(quantized, restored, 6) == DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(closeFloat(expectedInt4[index], restored[index], 1e-5f));
    }
    CHECK(DCP_GroupWiseDequantize(quantized, restored, 5) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_GroupWiseScales(quantized, scales, 1) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_GroupWiseCodes(quantized, codes, 5) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_GroupWiseOutlierCounts(quantized, outlierCounts, 1) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_GroupWiseOutlierIndices(quantized, outlierIndices, 5) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_GroupWiseOutlierValues(quantized, outlierValues, 5) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_GroupWiseQuantizedDestroy(quantized);

    CHECK(DCP_GroupWiseQuantize(&quantized, values, 6, 4, DCP_GROUP_FORMAT_NF4, 0, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_GroupWiseDequantize(quantized, restored, 6) == DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(closeFloat(expectedNf4[index], restored[index], 1e-5f));
    }
    DCP_GroupWiseQuantizedDestroy(quantized);

    CHECK(DCP_GroupWiseQuantize(&quantized, values, 6, 2, DCP_GROUP_FORMAT_INT3, 0, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_GroupWiseDequantize(quantized, restored, 6) == DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(closeFloat(expectedInt3[index], restored[index], 1e-5f));
    }
    DCP_GroupWiseQuantizedDestroy(quantized);

    CHECK(DCP_GroupWiseQuantize(&quantized, DCP_NULL, 0, 3, DCP_GROUP_FORMAT_INT4, 1, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_GroupWiseGroupCount(quantized, &groupCount) == DCP_OK);
    CHECK(groupCount == 0);
    DCP_GroupWiseQuantizedDestroy(quantized);

    CHECK(DCP_GroupWiseQuantize(&quantized, values, 6, 0, DCP_GROUP_FORMAT_INT4, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GroupWiseQuantize(&quantized, values, 6, 3, (DCP_GroupFormat)9, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_GroupWiseQuantizedDestroy(DCP_NULL);
}

static void testKvCacheDelta(void)
{
    float values[8];
    float expected[8];
    float restored[8];
    float scales[2];
    dcpI8 codes[8];
    dcpSize counts[8];
    dcpSize indices[8];
    float outlierValues[8];
    DCP_KvCacheHint hint;
    DCP_KvCacheResult *result;
    dcpSize sequenceLength;
    dcpSize channels;
    dcpSize outlierLimit;
    dcpSize index;

    values[0] = 1.0f;
    values[1] = 2.0f;
    values[2] = 1.1f;
    values[3] = 2.1f;
    values[4] = 50.0f;
    values[5] = 2.2f;
    values[6] = 1.2f;
    values[7] = 2.3f;
    expected[0] = 1.0f;
    expected[1] = 2.0f;
    expected[2] = 1.1f;
    expected[3] = 2.1f;
    expected[4] = 50.0f;
    expected[5] = 2.2f;
    expected[6] = 1.2f;
    expected[7] = 2.3f;

    CHECK(DCP_KvCacheHintInit(&hint, 0, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KvCacheHintInit(&hint, 2, 1) == DCP_OK);
    CHECK(DCP_KvCacheEncode(&result, values, 8, &hint, DCP_NULL) == DCP_OK);
    CHECK(result != DCP_NULL);
    CHECK(DCP_KvCacheSequenceLength(result, &sequenceLength) == DCP_OK);
    CHECK(sequenceLength == 4);
    CHECK(DCP_KvCacheChannels(result, &channels) == DCP_OK);
    CHECK(channels == 2);
    CHECK(DCP_KvCacheOutlierLimit(result, &outlierLimit) == DCP_OK);
    CHECK(outlierLimit == 1);
    CHECK(DCP_KvCacheChannelScales(result, scales, 2) == DCP_OK);
    CHECK(closeFloat(0.14285715f, scales[0], 1e-6f));
    CHECK(closeFloat(0.014285735f, scales[1], 1e-6f));
    scales[0] = 99.0f;
    scales[0] = 0.0f;
    CHECK(DCP_KvCacheChannelScales(result, scales, 2) == DCP_OK);
    CHECK(closeFloat(0.14285715f, scales[0], 1e-6f));
    CHECK(DCP_KvCacheOutlierCounts(result, counts, 8) == DCP_OK);
    CHECK(counts[0] == 1);
    CHECK(counts[1] == 1);
    CHECK(counts[2] == 1);
    CHECK(counts[3] == 1);
    CHECK(DCP_KvCacheOutlierIndices(result, indices, 8) == DCP_OK);
    CHECK(indices[2] == 4);
    CHECK(DCP_KvCacheOutlierValues(result, outlierValues, 8) == DCP_OK);
    CHECK(outlierValues[2] == 50.0f);
    CHECK(DCP_KvCacheCodes(result, codes, 8) == DCP_OK);
    CHECK(DCP_KvCacheDecode(result, restored, 8) == DCP_OK);
    for (index = 0; index < 8; index++)
    {
        CHECK(closeFloat(expected[index], restored[index], index == 4 ? 0.0f : 0.5f));
    }
    CHECK(restored[4] == 50.0f);
    CHECK(restored[0] == 1.0f);
    CHECK(DCP_KvCacheDecode(result, restored, 7) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_KvCacheChannelScales(result, scales, 1) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_KvCacheCodes(result, codes, 7) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_KvCacheOutlierCounts(result, counts, 3) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_KvCacheOutlierIndices(result, indices, 3) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_KvCacheOutlierValues(result, outlierValues, 3) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_KvCacheResultDestroy(result);

    CHECK(DCP_KvCacheEncode(&result, DCP_NULL, 0, &hint, DCP_NULL) == DCP_OK);
    CHECK(DCP_KvCacheDecode(result, restored, 8) == DCP_OK);
    CHECK(DCP_KvCacheSequenceLength(result, &sequenceLength) == DCP_OK);
    CHECK(sequenceLength == 0);
    DCP_KvCacheResultDestroy(result);

    CHECK(DCP_KvCacheEncode(&result, values, 3, &hint, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KvCacheEncode(&result, values, 8, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KvCacheHintInit(&hint, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KvCacheDecode(DCP_NULL, restored, 8) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_KvCacheResultDestroy(DCP_NULL);
}

static void testMatryoshka(void)
{
    float vector[16];
    float copied[16];
    float expected0[4];
    float expected1[8];
    const float *layerValues;
    dcpSize layerCount;
    dcpSize layerSize;
    dcpSize prefix[3];
    dcpSize prefixBad[2];
    dcpSize index;
    DCP_MatryoshkaHint hint;
    DCP_MatryoshkaResult *result;

    for (index = 0; index < 16; index++)
    {
        vector[index] = ((float)index - 7.0f) * 0.5f;
    }
    expected0[0] = -3.5f;
    expected0[1] = -3.0f;
    expected0[2] = -2.5f;
    expected0[3] = -2.0f;
    expected1[0] = -3.5f;
    expected1[1] = -3.0f;
    expected1[2] = -2.5f;
    expected1[3] = -2.0f;
    expected1[4] = -1.5f;
    expected1[5] = -1.0f;
    expected1[6] = -0.5f;
    expected1[7] = 0.0f;
    prefix[0] = 4;
    prefix[1] = 8;
    prefix[2] = 16;

    CHECK(DCP_MatryoshkaHintInit(&hint, 16, DCP_MATRYOSHKA_UNBOUNDED, DCP_MATRYOSHKA_UNBOUNDED) ==
          DCP_OK);
    CHECK(DCP_MatryoshkaQuantize(&result, vector, 16, prefix, 3, &hint, DCP_NULL) == DCP_OK);
    CHECK(DCP_MatryoshkaLayerCount(result, &layerCount) == DCP_OK);
    CHECK(layerCount == 3);
    CHECK(DCP_MatryoshkaLayer(result, 0, &layerValues, &layerSize) == DCP_OK);
    CHECK(layerSize == 4);
    for (index = 0; index < 4; index++)
    {
        CHECK(closeFloat(expected0[index], layerValues[index], 1e-6f));
    }
    CHECK(DCP_MatryoshkaLayer(result, 1, &layerValues, &layerSize) == DCP_OK);
    CHECK(layerSize == 8);
    for (index = 0; index < 8; index++)
    {
        CHECK(closeFloat(expected1[index], layerValues[index], 1e-6f));
    }
    CHECK(DCP_MatryoshkaLayerCopy(result, 0, copied, 4) == DCP_OK);
    CHECK(copied[0] == expected0[0]);
    CHECK(DCP_MatryoshkaLayerCopy(result, 0, copied, 3) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_MatryoshkaLayer(result, 3, &layerValues, &layerSize) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_MatryoshkaResultDestroy(result);

    CHECK(DCP_MatryoshkaHintInit(&hint, 16, 100, 1) == DCP_OK);
    CHECK(DCP_MatryoshkaQuantize(&result, vector, 16, prefix, 3, &hint, DCP_NULL) == DCP_OK);
    CHECK(DCP_MatryoshkaLayerCount(result, &layerCount) == DCP_OK);
    CHECK(layerCount == 2);
    CHECK(DCP_MatryoshkaLayer(result, 1, &layerValues, &layerSize) == DCP_OK);
    CHECK(layerSize == 8);
    DCP_MatryoshkaResultDestroy(result);

    CHECK(DCP_MatryoshkaHintInit(&hint, 0, 0, 0) == DCP_OK);
    CHECK(DCP_MatryoshkaQuantize(&result, vector, 16, prefix, 3, &hint, DCP_NULL) == DCP_OK);
    CHECK(DCP_MatryoshkaLayerCount(result, &layerCount) == DCP_OK);
    CHECK(layerCount == 1);
    DCP_MatryoshkaResultDestroy(result);

    CHECK(DCP_MatryoshkaHintInit(&hint, -1, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MatryoshkaHintInit(&hint, 0, -2, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MatryoshkaHintInit(&hint, 0, 0, -2) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MatryoshkaHintInit(&hint, 16, DCP_MATRYOSHKA_UNBOUNDED, DCP_MATRYOSHKA_UNBOUNDED) ==
          DCP_OK);

    CHECK(DCP_MatryoshkaQuantize(&result, DCP_NULL, 16, prefix, 3, &hint, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MatryoshkaQuantize(&result, vector, 16, DCP_NULL, 3, &hint, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MatryoshkaQuantize(&result, vector, 16, prefix, 0, &hint, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MatryoshkaQuantize(&result, vector, 16, prefix, 3, DCP_NULL, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    prefixBad[0] = 4;
    prefixBad[1] = 4;
    CHECK(DCP_MatryoshkaQuantize(&result, vector, 16, prefixBad, 2, &hint, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    prefixBad[0] = 17;
    CHECK(DCP_MatryoshkaQuantize(&result, vector, 16, prefixBad, 1, &hint, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_MatryoshkaResultDestroy(DCP_NULL);
}

static void testOrthogonalBlock(void)
{
    float values[6];
    float restored[6];
    float expected[6];
    dcpI32 coefficients[8];
    dcpI32 expectedCoefficients[8];
    DCP_OrthBlockResult *result;
    dcpSize valueCount;
    dcpSize blockSize;
    dcpSize blockCount;
    dcpSize index;
    double error;
    double maxError;
    double stepSize;

    values[0] = 1.5f;
    values[1] = -2.25f;
    values[2] = 0.75f;
    values[3] = 4.0f;
    values[4] = -0.125f;
    values[5] = 3.3f;
    expected[0] = 1.50123787f;
    expected[1] = -2.26223111f;
    expected[2] = 0.762231171f;
    expected[3] = 3.99876213f;
    expected[4] = -0.122690521f;
    expected[5] = 3.30369759f;
    expectedCoefficients[0] = 40;
    expectedCoefficients[1] = -49;
    expectedCoefficients[2] = 70;
    expectedCoefficients[3] = 26;
    expectedCoefficients[4] = 32;
    expectedCoefficients[5] = 16;
    expectedCoefficients[6] = -34;
    expectedCoefficients[7] = -44;

    CHECK(DCP_OrthBlockCompress(&result, values, 6, 4, 0.05, DCP_NULL) == DCP_OK);
    CHECK(DCP_OrthBlockValueCount(result, &valueCount) == DCP_OK);
    CHECK(valueCount == 6);
    CHECK(DCP_OrthBlockBlockSize(result, &blockSize) == DCP_OK);
    CHECK(blockSize == 4);
    CHECK(DCP_OrthBlockBlockCount(result, &blockCount) == DCP_OK);
    CHECK(blockCount == 2);
    CHECK(DCP_OrthBlockMaxAbsoluteError(result, &maxError) == DCP_OK);
    CHECK(closeDouble(0.05, maxError, 0.0));
    CHECK(DCP_OrthBlockStepSize(result, &stepSize) == DCP_OK);
    CHECK(closeDouble(0.05, stepSize, 1e-12));
    CHECK(DCP_OrthBlockCoefficients(result, coefficients, 8) == DCP_OK);
    for (index = 0; index < 8; index++)
    {
        CHECK(coefficients[index] == expectedCoefficients[index]);
    }
    CHECK(DCP_OrthBlockCoefficients(result, coefficients, 7) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_OrthBlockDecompress(result, restored, 6) == DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(closeFloat(expected[index], restored[index], 1e-4f));
        error = (double)restored[index] - (double)values[index];
        if (error < 0.0)
        {
            error = -error;
        }
        CHECK(error <= 0.05 + 1e-4);
    }
    CHECK(DCP_OrthBlockDecompress(result, restored, 5) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_OrthBlockResultDestroy(result);
    DCP_OrthBlockResultDestroy(DCP_NULL);

    CHECK(DCP_OrthBlockCompress(&result, DCP_NULL, 0, 4, 0.1, DCP_NULL) == DCP_OK);
    CHECK(DCP_OrthBlockBlockCount(result, &blockCount) == DCP_OK);
    CHECK(blockCount == 0);
    DCP_OrthBlockResultDestroy(result);

    CHECK(DCP_OrthBlockCompress(&result, values, 6, 0, 0.05, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OrthBlockCompress(&result, values, 6, 4, 0.0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OrthBlockCompress(&result, values, 6, 4, bitsToDouble((((dcpU64)0x7FF00000U) << 32)),
                                DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testTensorTrain(void)
{
    static const char golden[] =
        "000000030000000100000002000000023ff0000000000000400000000000000040080000000000004010000000"
        "0000000000000200000002000000023ff0000000000000000000000000000000000000000000003ff000000000"
        "000040000000000000003ff00000000000003ff000000000000040000000000000000000000200000002000000"
        "013ff0000000000000400000000000000040080000000000004010000000000000";
    double core0Values[4];
    double core1Values[8];
    double core2Values[4];
    double expected[8];
    double contracted[8];
    double value;
    DCP_TTCore cores[3];
    DCP_TTCore *unpacked;
    dcpSize unpackedCount;
    dcpSize count;
    dcpSize coordinates[3];
    dcpU8 storage[512];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize index;

    core0Values[0] = 1.0;
    core0Values[1] = 2.0;
    core0Values[2] = 3.0;
    core0Values[3] = 4.0;
    core1Values[0] = 1.0;
    core1Values[1] = 0.0;
    core1Values[2] = 0.0;
    core1Values[3] = 1.0;
    core1Values[4] = 2.0;
    core1Values[5] = 1.0;
    core1Values[6] = 1.0;
    core1Values[7] = 2.0;
    core2Values[0] = 1.0;
    core2Values[1] = 2.0;
    core2Values[2] = 3.0;
    core2Values[3] = 4.0;
    expected[0] = 11.0;
    expected[1] = 18.0;
    expected[2] = 17.0;
    expected[3] = 24.0;
    expected[4] = 23.0;
    expected[5] = 38.0;
    expected[6] = 37.0;
    expected[7] = 52.0;

    CHECK(DCP_TensorTrainCoreInit(&cores[0], 1, 2, 2, core0Values, DCP_NULL) == DCP_OK);
    CHECK(DCP_TensorTrainCoreInit(&cores[1], 2, 2, 2, core1Values, DCP_NULL) == DCP_OK);
    CHECK(DCP_TensorTrainCoreInit(&cores[2], 2, 2, 1, core2Values, DCP_NULL) == DCP_OK);
    CHECK(DCP_TensorTrainCoreGet(&cores[1], 1, 0, 1, &value) == DCP_OK);
    CHECK(closeDouble(1.0, value, 0.0));
    CHECK(DCP_TensorTrainCoreGet(&cores[1], 2, 0, 0, &value) == DCP_ERROR_INVALID_ARGUMENT);

    output = newOutput();
    CHECK(DCP_TensorTrainPack(output, cores, 3) == DCP_OK);
    CHECK(outputMatchesHex(output, golden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(golden, storage, sizeof(storage));
    unpacked = DCP_NULL;
    unpackedCount = 0;
    CHECK(DCP_TensorTrainUnpack(input, &unpacked, &unpackedCount, DCP_NULL) == DCP_OK);
    CHECK(unpackedCount == 3);
    CHECK(unpacked != DCP_NULL);
    DCP_DestroyBitInput(input);

    count = 0;
    CHECK(DCP_TensorTrainContract(unpacked, 3, contracted, 8, &count) == DCP_OK);
    CHECK(count == 8);
    for (index = 0; index < 8; index++)
    {
        CHECK(closeDouble(expected[index], contracted[index], 1e-12));
    }
    CHECK(DCP_TensorTrainContract(unpacked, 3, contracted, 7, &count) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    coordinates[0] = 1;
    coordinates[1] = 0;
    coordinates[2] = 1;
    CHECK(DCP_TensorTrainContractAt(unpacked, 3, coordinates, &value) == DCP_OK);
    CHECK(closeDouble(38.0, value, 1e-12));
    coordinates[2] = 2;
    CHECK(DCP_TensorTrainContractAt(unpacked, 3, coordinates, &value) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_TensorTrainCoresDestroy(unpacked, unpackedCount);

    count = 99;
    CHECK(DCP_TensorTrainContract(DCP_NULL, 0, DCP_NULL, 0, &count) == DCP_OK);
    CHECK(count == 0);
    output = newOutput();
    CHECK(DCP_TensorTrainPack(output, DCP_NULL, 0) == DCP_OK);
    CHECK(outputMatchesHex(output, "00000000"));
    DCP_DestroyBitOutput(output);

    input = inputFromHex("ffffffff", storage, sizeof(storage));
    unpacked = DCP_NULL;
    unpackedCount = 0;
    CHECK(DCP_TensorTrainUnpack(input, &unpacked, &unpackedCount, DCP_NULL) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    input = inputFromHex("00000001000000000000000200000002", storage, sizeof(storage));
    unpacked = DCP_NULL;
    unpackedCount = 0;
    CHECK(DCP_TensorTrainUnpack(input, &unpacked, &unpackedCount, DCP_NULL) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    for (index = 0; index < 3; index++)
    {
        DCP_TensorTrainCoreDestroy(&cores[index]);
    }
    CHECK(DCP_TensorTrainCoreInit(&cores[0], 0, 2, 2, core0Values, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TensorTrainCoreInit(&cores[0], 1, 2, 2, DCP_NULL, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_TensorTrainCoresDestroy(unpacked, 0);
    DCP_TensorTrainCoreDestroy(DCP_NULL);
}

static void testTopKSparseDelta(void)
{
    float gradient[5];
    float expectedResidual[5];
    float residual[5];
    float dense[5];
    dcpSize indices[2];
    float values[2];
    DCP_TopKSparseResult *result;
    dcpSize length;
    dcpSize topK;
    dcpSize index;

    gradient[0] = 0.1f;
    gradient[1] = -7.0f;
    gradient[2] = 0.2f;
    gradient[3] = 3.0f;
    gradient[4] = -0.05f;
    expectedResidual[0] = 0.1f;
    expectedResidual[1] = 0.0f;
    expectedResidual[2] = 0.2f;
    expectedResidual[3] = 0.0f;
    expectedResidual[4] = -0.05f;

    CHECK(DCP_TopKSparseEncode(&result, gradient, 5, 2, DCP_NULL) == DCP_OK);
    CHECK(DCP_TopKSparseLength(result, &length) == DCP_OK);
    CHECK(length == 5);
    CHECK(DCP_TopKSparseTopK(result, &topK) == DCP_OK);
    CHECK(topK == 2);
    CHECK(DCP_TopKSparseIndices(result, indices, 2) == DCP_OK);
    CHECK(indices[0] == 1);
    CHECK(indices[1] == 3);
    CHECK(DCP_TopKSparseValues(result, values, 2) == DCP_OK);
    CHECK(values[0] == -7.0f);
    CHECK(values[1] == 3.0f);
    CHECK(DCP_TopKSparseResidual(result, residual, 5) == DCP_OK);
    for (index = 0; index < 5; index++)
    {
        CHECK(closeFloat(expectedResidual[index], residual[index], 1e-6f));
    }
    CHECK(DCP_TopKSparseDecode(result, dense, 5) == DCP_OK);
    CHECK(dense[1] == -7.0f);
    CHECK(dense[3] == 3.0f);
    for (index = 0; index < 5; index++)
    {
        CHECK(closeFloat(gradient[index], dense[index] + residual[index], 1e-6f));
    }
    CHECK(DCP_TopKSparseDecode(result, dense, 4) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_TopKSparseIndices(result, indices, 1) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_TopKSparseValues(result, values, 1) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_TopKSparseResidual(result, residual, 4) == DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_TopKSparseDestroy(result);

    CHECK(DCP_TopKSparseEncode(&result, DCP_NULL, 0, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_TopKSparseLength(result, &length) == DCP_OK);
    CHECK(length == 0);
    CHECK(DCP_TopKSparseDecode(result, dense, 5) == DCP_OK);
    DCP_TopKSparseDestroy(result);

    CHECK(DCP_TopKSparseEncode(&result, gradient, 5, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_TopKSparseDecode(result, dense, 5) == DCP_OK);
    CHECK(dense[1] == 0.0f);
    CHECK(DCP_TopKSparseResidual(result, residual, 5) == DCP_OK);
    CHECK(closeFloat(gradient[1], residual[1], 0.0f));
    DCP_TopKSparseDestroy(result);

    {
        float zeros[3];
        zeros[0] = 0.0f;
        zeros[1] = 0.0f;
        zeros[2] = 0.0f;
        CHECK(DCP_TopKSparseEncode(&result, zeros, 3, 2, DCP_NULL) == DCP_OK);
        CHECK(DCP_TopKSparseDecode(result, dense, 5) == DCP_OK);
        CHECK(dense[0] == 0.0f);
        DCP_TopKSparseDestroy(result);
    }

    CHECK(DCP_TopKSparseEncode(&result, DCP_NULL, 5, 1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TopKSparseEncode(&result, gradient, 5, 6, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TopKSparseDecode(DCP_NULL, dense, 5) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_TopKSparseDestroy(DCP_NULL);
}

static void testVectorQuantizer(void)
{
    static const char golden[] =
        "000000040000000200000002000000013fe000000000000000000000000000004025000000000000"
        "402400000000000030";
    double vectors[8];
    double readValues[8];
    double restored[8];
    double distance;
    double dx;
    double dy;
    dcpU8 storage[256];
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize rowsOut;
    dcpSize dimensionOut;
    dcpSize row;
    dcpSize index;

    vectors[0] = 0.0;
    vectors[1] = 0.0;
    vectors[2] = 1.0;
    vectors[3] = 0.0;
    vectors[4] = 10.0;
    vectors[5] = 10.0;
    vectors[6] = 11.0;
    vectors[7] = 10.0;
    output = newOutput();
    CHECK(DCP_VectorQuantizerWrite(output, vectors, 4, 2, 2, 10) == DCP_OK);
    CHECK(outputMatchesHex(output, golden));
    DCP_DestroyBitOutput(output);

    input = inputFromHex(golden, storage, sizeof(storage));
    rowsOut = 0;
    dimensionOut = 0;
    CHECK(DCP_VectorQuantizerRead(input, readValues, 8, &rowsOut, &dimensionOut) == DCP_OK);
    CHECK(rowsOut == 4);
    CHECK(dimensionOut == 2);
    for (row = 0; row < 4; row++)
    {
        dx = readValues[row * 2] - vectors[row * 2];
        dy = readValues[row * 2 + 1] - vectors[row * 2 + 1];
        distance = dx * dx + dy * dy;
        CHECK(distance < 4.0);
        CHECK(readValues[row * 2] == 0.5 || readValues[row * 2] == 10.5);
    }
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_VectorQuantizerWrite(output, vectors, 4, 2, 2, 10) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    rowsOut = 0;
    dimensionOut = 0;
    CHECK(DCP_VectorQuantizerRead(input, restored, 8, &rowsOut, &dimensionOut) == DCP_OK);
    CHECK(rowsOut == 4);
    CHECK(dimensionOut == 2);
    for (index = 0; index < 8; index++)
    {
        CHECK(closeDouble(readValues[index], restored[index], 1e-12));
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    output = newOutput();
    CHECK(DCP_VectorQuantizerWrite(output, DCP_NULL, 0, 0, 2, 1) == DCP_OK);
    CHECK(outputMatchesHex(output, "000000000000000000000001"));
    DCP_DestroyBitOutput(output);

    input = inputFromHex("000000000000000000000001", storage, sizeof(storage));
    rowsOut = 1;
    dimensionOut = 1;
    CHECK(DCP_VectorQuantizerRead(input, readValues, 8, &rowsOut, &dimensionOut) == DCP_OK);
    CHECK(rowsOut == 0);
    CHECK(dimensionOut == 0);
    DCP_DestroyBitInput(input);

    output = newOutput();
    CHECK(DCP_VectorQuantizerWrite(output, vectors, 4, 0, 2, 10) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_VectorQuantizerWrite(output, vectors, 4, 2, 0, 10) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_VectorQuantizerWrite(output, vectors, 4, 2, 257, 10) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);

    input = inputFromHex("00000004000000020000000200000000", storage, sizeof(storage));
    rowsOut = 0;
    dimensionOut = 0;
    CHECK(DCP_VectorQuantizerRead(input, readValues, 8, &rowsOut, &dimensionOut) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    input = inputFromHex(golden, storage, sizeof(storage));
    rowsOut = 0;
    dimensionOut = 0;
    CHECK(DCP_VectorQuantizerRead(input, readValues, 7, &rowsOut, &dimensionOut) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_DestroyBitInput(input);
}

static void testJohnsonLindenstrauss(void)
{
    double vector[4];
    double sketch[4];
    double expected[3];
    double seedExpected[4];
    float fvector[4];
    float fsketch[4];
    float fexpected[3];
    dcpSize index;
    dcpU64 gamma;

    vector[0] = 1.0;
    vector[1] = 0.0;
    vector[2] = -2.0;
    vector[3] = 0.5;
    expected[0] = 0.707106781187;
    expected[1] = -1.41421356237;
    expected[2] = 0.707106781187;
    seedExpected[0] = 0.707106781187;
    seedExpected[1] = -2.47487373415;
    seedExpected[2] = -0.353553390593;
    seedExpected[3] = -0.707106781187;
    fvector[0] = 1.0f;
    fvector[1] = 0.0f;
    fvector[2] = -2.0f;
    fvector[3] = 0.5f;
    fexpected[0] = -1.41421354f;
    fexpected[1] = 1.41421354f;
    fexpected[2] = 1.41421354f;
    gamma = (((dcpU64)0x9E3779B9U) << 32) | (dcpU64)0x7F4A7C15U;

    CHECK(DCP_JlSketchDoubleDefault(vector, 4, 3, sketch) == DCP_OK);
    for (index = 0; index < 3; index++)
    {
        CHECK(closeDouble(expected[index], sketch[index], 1e-9));
    }
    CHECK(DCP_JlSketchDouble(vector, 4, 4, 2, 12345, sketch) == DCP_OK);
    for (index = 0; index < 4; index++)
    {
        CHECK(closeDouble(seedExpected[index], sketch[index], 1e-9));
    }
    CHECK(DCP_JlSketchDoubleNonzeros(vector, 4, 3, 2, sketch) == DCP_OK);
    CHECK(closeDouble(expected[0], sketch[0], 1e-9));
    CHECK(DCP_JlSketchFloatDefault(fvector, 4, 3, fsketch) == DCP_OK);
    for (index = 0; index < 3; index++)
    {
        CHECK(closeFloat(fexpected[index], fsketch[index], 1e-5f));
    }
    CHECK(DCP_JlSketchFloat(fvector, 4, 3, 2, gamma, fsketch) == DCP_OK);
    CHECK(closeFloat(fexpected[0], fsketch[0], 1e-5f));
    CHECK(DCP_JlSketchFloatNonzeros(fvector, 4, 3, 2, fsketch) == DCP_OK);

    {
        double zeroSketch[4];
        CHECK(DCP_JlSketchDoubleDefault(DCP_NULL, 0, 4, zeroSketch) == DCP_OK);
        for (index = 0; index < 4; index++)
        {
            CHECK(zeroSketch[index] == 0.0);
        }
    }

    CHECK(DCP_JlSketchDoubleDefault(vector, 4, 0, sketch) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_JlSketchDouble(vector, 4, 3, 0, gamma, sketch) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_JlSketchDoubleDefault(DCP_NULL, 4, 3, sketch) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_JlSketchDoubleDefault(vector, 4, 3, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_JlSketchFloatDefault(fvector, 4, 0, fsketch) == DCP_ERROR_INVALID_ARGUMENT);
}

int main(void)
{
    testBanding();
    testBloomFilter();
    testClustering();
    testDifferential();
    testDynamicRange();
    testExponentialRange();
    testFractalAndPeriodic();
    testDimensionalSampler();
    testEigenvalueSampler();
    testScalarQuantizer();
    testRegressionAndPolynomial();
    testHyperLogLog();
    testGroupWiseQuantizer();
    testKvCacheDelta();
    testMatryoshka();
    testOrthogonalBlock();
    testTensorTrain();
    testTopKSparseDelta();
    testVectorQuantizer();
    testJohnsonLindenstrauss();

    if (gFailures != 0)
    {
        printf("%d test(s) failed\n", gFailures);
        return 1;
    }
    printf("all loss tests passed\n");
    return 0;
}
