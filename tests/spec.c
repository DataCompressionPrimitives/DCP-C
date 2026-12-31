#include "dcp/io/bytearr.h"
#include "dcp/util/zigzag.h"
#include "dcp/spec/tscodec.h"
#include "dcp/spec/predflt.h"
#include "dcp/spec/percwgt.h"
#include "dcp/spec/wavegen.h"
#include "dcp/spec/rollhash.h"
#include "dcp/spec/cdchunk.h"
#include "dcp/spec/bgfind.h"
#include "dcp/spec/colorfmt.h"
#include "dcp/spec/keydec.h"
#include "dcp/spec/shpbin.h"
#include "dcp/spec/symplec.h"
#include "dcp/spec/evquad.h"
#include "dcp/iter/zziter.h"
#include "dcp/iter/slurm.h"
#include "dcp/iter/interlv.h"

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

static int closeEnough(double expected, double actual, double tolerance)
{
    double difference;

    difference = expected - actual;
    if (difference < 0.0)
    {
        difference = -difference;
    }
    return difference <= tolerance ? 1 : 0;
}

static dcpU64 makeBits(dcpU32 high, dcpU32 low)
{
    return ((dcpU64)high << 32) | (dcpU64)low;
}

static double bitsToDouble(dcpU64 bits)
{
    double value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

static dcpU64 doubleToBits(double value)
{
    dcpU64 bits;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void testTimeSeriesCodec(void)
{
    const dcpI64 values[9] = {1000, 1100, 1210, 1330, 1450, 1700, 1800, 1800, 1950};
    const dcpI64 expected[9] = {1000, 100, 10, 10, 0, 130, -150, -100, 150};
    dcpI64 encoded[9];
    dcpI64 decoded[9];
    dcpI64 inPlace[9];
    dcpI64 *readValues;
    double xorInput[12];
    double *readDoubles;
    dcpSize count;
    dcpSize index;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_Status status;
    dcpU64 specialBits[12];
    dcpI64 dummy = 0;

    CHECK(DCP_TimeSeriesDeltaOfDelta(values, 9, encoded) == DCP_OK);
    for (index = 0; index < 9; index++)
    {
        CHECK(encoded[index] == expected[index]);
    }
    CHECK(DCP_TimeSeriesInverseDeltaOfDelta(encoded, 9, decoded) == DCP_OK);
    for (index = 0; index < 9; index++)
    {
        CHECK(decoded[index] == values[index]);
    }
    for (index = 0; index < 9; index++)
    {
        inPlace[index] = values[index];
    }
    CHECK(DCP_TimeSeriesDeltaOfDelta(inPlace, 9, inPlace) == DCP_OK);
    for (index = 0; index < 9; index++)
    {
        CHECK(inPlace[index] == expected[index]);
    }
    CHECK(DCP_TimeSeriesInverseDeltaOfDelta(inPlace, 9, inPlace) == DCP_OK);
    for (index = 0; index < 9; index++)
    {
        CHECK(inPlace[index] == values[index]);
    }
    CHECK(DCP_TimeSeriesDeltaOfDelta(DCP_NULL, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_TimeSeriesInverseDeltaOfDelta(DCP_NULL, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_TimeSeriesDeltaOfDelta(DCP_NULL, 1, encoded) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TimeSeriesDeltaOfDelta(values, 1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TimeSeriesWriteDeltaOfDelta(output, values, 9) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_TimeSeriesReadDeltaOfDelta(input, DCP_NULL, &readValues, &count);
    CHECK(status == DCP_OK);
    CHECK(count == 9);
    if (status == DCP_OK)
    {
        for (index = 0; index < 9; index++)
        {
            CHECK(readValues[index] == values[index]);
        }
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), readValues);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TimeSeriesWriteDeltaOfDelta(output, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    readValues = (dcpI64 *)1;
    count = 99;
    status = DCP_TimeSeriesReadDeltaOfDelta(input, DCP_NULL, &readValues, &count);
    CHECK(status == DCP_OK);
    CHECK(count == 0);
    CHECK(readValues == DCP_NULL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 32, (dcpU32)0x80000000U) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    readValues = (dcpI64 *)1;
    status = DCP_TimeSeriesReadDeltaOfDelta(input, DCP_NULL, &readValues, &count);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    CHECK(readValues == DCP_NULL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_TimeSeriesReadDeltaOfDelta(input, DCP_NULL, &readValues, &count);
    CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
    CHECK(readValues == DCP_NULL);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 32, (dcpU32)0x80000000U) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    readDoubles = (double *)1;
    count = 99;
    status = DCP_TimeSeriesReadXorDoubles(input, DCP_NULL, &readDoubles, &count);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    CHECK(readDoubles == DCP_NULL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TimeSeriesWriteDeltaOfDelta(output, &dummy, (dcpSize)0x80000000U) ==
          DCP_ERROR_OVERFLOW);
    DCP_DestroyBitOutput(output);

    specialBits[0] = makeBits(0, 0);
    specialBits[1] = makeBits((dcpU32)0x80000000U, 0);
    specialBits[2] = doubleToBits(1.5);
    specialBits[3] = doubleToBits(1.5);
    specialBits[4] = doubleToBits(3.14159265358979323846);
    specialBits[5] = doubleToBits(-2.71828182845904523536);
    specialBits[6] = makeBits(0, 1);
    specialBits[7] = makeBits((dcpU32)0x7FEFFFFFU, (dcpU32)0xFFFFFFFFU);
    specialBits[8] = makeBits((dcpU32)0x7FF00000U, 0);
    specialBits[9] = makeBits((dcpU32)0x7FF80000U, 0);
    specialBits[10] = doubleToBits(42.0);
    specialBits[11] = doubleToBits(42.0);
    for (index = 0; index < 12; index++)
    {
        xorInput[index] = bitsToDouble(specialBits[index]);
    }
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TimeSeriesWriteXorDoubles(output, xorInput, 12) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_TimeSeriesReadXorDoubles(input, DCP_NULL, &readDoubles, &count);
    CHECK(status == DCP_OK);
    CHECK(count == 12);
    if (status == DCP_OK)
    {
        for (index = 0; index < 12; index++)
        {
            CHECK(doubleToBits(readDoubles[index]) == specialBits[index]);
        }
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), readDoubles);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TimeSeriesWriteXorDoubles(output, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    readDoubles = (double *)1;
    count = 99;
    status = DCP_TimeSeriesReadXorDoubles(input, DCP_NULL, &readDoubles, &count);
    CHECK(status == DCP_OK);
    CHECK(count == 0);
    CHECK(readDoubles == DCP_NULL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 32, 2) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 64, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(output, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 6, 63) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 6, 63) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    readDoubles = (double *)1;
    count = 99;
    status = DCP_TimeSeriesReadXorDoubles(input, DCP_NULL, &readDoubles, &count);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    CHECK(readDoubles == DCP_NULL);
    CHECK(count == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits(output, 32, 2) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 64, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(output, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_TimeSeriesReadXorDoubles(input, DCP_NULL, &readDoubles, &count);
    CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
    CHECK(readDoubles == DCP_NULL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_TimeSeriesReadDeltaOfDelta(DCP_NULL, DCP_NULL, &readValues, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TimeSeriesReadXorDoubles(DCP_NULL, DCP_NULL, &readDoubles, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testPredictiveFilter(void)
{
    dcpI32 prediction;
    dcpU8 encoded;
    dcpU8 decoded;
    dcpI32 value;
    dcpI32 filter;

    CHECK(DCP_PredictiveFilterPaeth(10, 10, 0, &prediction) == DCP_OK);
    CHECK(prediction == 10);
    CHECK(DCP_PredictiveFilterPaeth(0, 10, 0, &prediction) == DCP_OK);
    CHECK(prediction == 10);
    CHECK(DCP_PredictiveFilterPaeth(10, 20, 12, &prediction) == DCP_OK);
    CHECK(prediction == 20);
    CHECK(DCP_PredictiveFilterPaeth(10, 20, 15, &prediction) == DCP_OK);
    CHECK(prediction == 15);
    CHECK(DCP_PredictiveFilterPaeth(0, 0, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_PredictiveFilterPredict(DCP_PREDICTIVE_FILTER_NONE, 4, 6, 2, &prediction) == DCP_OK);
    CHECK(prediction == 0);
    CHECK(DCP_PredictiveFilterPredict(DCP_PREDICTIVE_FILTER_SUB, 4, 6, 2, &prediction) == DCP_OK);
    CHECK(prediction == 4);
    CHECK(DCP_PredictiveFilterPredict(DCP_PREDICTIVE_FILTER_UP, 4, 6, 2, &prediction) == DCP_OK);
    CHECK(prediction == 6);
    CHECK(DCP_PredictiveFilterPredict(DCP_PREDICTIVE_FILTER_AVERAGE, 4, 6, 2, &prediction) ==
          DCP_OK);
    CHECK(prediction == 5);
    CHECK(DCP_PredictiveFilterPredict(DCP_PREDICTIVE_FILTER_AVERAGE, 3, 4, 0, &prediction) ==
          DCP_OK);
    CHECK(prediction == 3);
    CHECK(DCP_PredictiveFilterPredict(DCP_PREDICTIVE_FILTER_AVERAGE, 255, 255, 0, &prediction) ==
          DCP_OK);
    CHECK(prediction == 255);
    CHECK(DCP_PredictiveFilterPredict(DCP_PREDICTIVE_FILTER_PAETH, 10, 20, 12, &prediction) ==
          DCP_OK);
    CHECK(prediction == 20);
    CHECK(DCP_PredictiveFilterPredict(99, 1, 2, 3, &prediction) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PredictiveFilterPredict(DCP_PREDICTIVE_FILTER_NONE, 1, 2, 3, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);

    for (filter = 0; filter <= 4; filter++)
    {
        for (value = 0; value <= 255; value += 17)
        {
            CHECK(DCP_PredictiveFilterEncode(filter, value, 10, 20, 5, &encoded) == DCP_OK);
            CHECK(DCP_PredictiveFilterDecode(filter, encoded, 10, 20, 5, &decoded) == DCP_OK);
            CHECK(decoded == (dcpU8)value);
        }
    }
    CHECK(DCP_PredictiveFilterEncode(5, 10, 1, 2, 3, &encoded) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PredictiveFilterDecode(5, 10, 1, 2, 3, &decoded) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PredictiveFilterEncode(0, 10, 1, 2, 3, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PredictiveFilterDecode(0, 10, 1, 2, 3, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testPerceptualWeights(void)
{
    DCP_PerceptualWeights *weights;
    DCP_PerceptualWeights *single;
    double coefficients[4] = {10.0, 5.0, -2.0, 1.0};
    double weighted[4];
    double restored[4];
    double value;
    double threshold;
    double invalidWeights[2] = {1.0, 0.0};
    double nanWeights[1];
    double infWeights[1];
    dcpSize size;
    dcpSize index;

    nanWeights[0] = bitsToDouble(makeBits((dcpU32)0x7FF80000U, 0));
    infWeights[0] = bitsToDouble(makeBits((dcpU32)0x7FF00000U, 0));
    CHECK(DCP_PerceptualWeightsCreateLinear(&weights, 4, 1.0, 4.0, DCP_NULL) == DCP_OK);
    CHECK(weights != DCP_NULL);
    CHECK(DCP_PerceptualWeightsSize(weights, &size) == DCP_OK);
    CHECK(size == 4);
    for (index = 0; index < 4; index++)
    {
        CHECK(DCP_PerceptualWeightsWeight(weights, index, &value) == DCP_OK);
        CHECK(closeEnough(1.0 + (double)index, value, 1.0e-9));
    }
    CHECK(DCP_PerceptualWeightsWeight(weights, 0, &value) == DCP_OK);
    CHECK(closeEnough(1.0, value, 1.0e-9));
    CHECK(DCP_PerceptualWeightsWeight(weights, 3, &value) == DCP_OK);
    CHECK(closeEnough(4.0, value, 1.0e-9));
    CHECK(DCP_PerceptualWeightsApply(weights, coefficients, 4, weighted) == DCP_OK);
    CHECK(closeEnough(10.0, weighted[0], 1.0e-9));
    CHECK(closeEnough(10.0, weighted[1], 1.0e-9));
    CHECK(closeEnough(-6.0, weighted[2], 1.0e-9));
    CHECK(closeEnough(4.0, weighted[3], 1.0e-9));
    CHECK(DCP_PerceptualWeightsInverse(weights, weighted, 4, restored) == DCP_OK);
    for (index = 0; index < 4; index++)
    {
        CHECK(closeEnough(coefficients[index], restored[index], 1.0e-9));
    }
    CHECK(DCP_PerceptualWeightsMaskingThreshold(weights, 3, 8.0, &threshold) == DCP_OK);
    CHECK(closeEnough(2.0, threshold, 1.0e-9));
    CHECK(DCP_PerceptualWeightsMaskingThreshold(weights, 0, 8.0, &threshold) == DCP_OK);
    CHECK(closeEnough(8.0, threshold, 1.0e-9));
    CHECK(DCP_PerceptualWeightsWeight(weights, 4, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsMaskingThreshold(weights, 4, 8.0, &threshold) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsApply(weights, coefficients, 3, weighted) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsInverse(weights, coefficients, 5, restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsApply(weights, DCP_NULL, 4, weighted) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsSize(weights, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsWeight(DCP_NULL, 0, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_PerceptualWeightsDestroy(weights);
    DCP_PerceptualWeightsDestroy(DCP_NULL);

    CHECK(DCP_PerceptualWeightsCreateLinear(&single, 1, 1.0, 4.0, DCP_NULL) == DCP_OK);
    CHECK(single != DCP_NULL);
    if (single != DCP_NULL)
    {
        CHECK(DCP_PerceptualWeightsWeight(single, 0, &value) == DCP_OK);
        CHECK(closeEnough(1.0, value, 1.0e-9));
        DCP_PerceptualWeightsDestroy(single);
    }

    weights = (DCP_PerceptualWeights *)1;
    CHECK(DCP_PerceptualWeightsCreateLinear(&weights, 0, 1.0, 4.0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(weights == DCP_NULL);
    CHECK(DCP_PerceptualWeightsCreateLinear(&weights, 2, 0.0, 4.0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreateLinear(&weights, 2, 1.0, -1.0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreateLinear(&weights, 2, 1.0,
                                            bitsToDouble(makeBits((dcpU32)0x7FF00000U, 0)),
                                            DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreateLinear(DCP_NULL, 2, 1.0, 4.0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreate(&weights, invalidWeights, 2, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreate(&weights, nanWeights, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreate(&weights, infWeights, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreate(&weights, invalidWeights, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreate(&weights, DCP_NULL, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PerceptualWeightsCreate(DCP_NULL, invalidWeights, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testWaveGenerator(void)
{
    double sine[8];
    double square[8];
    double triangle[8];
    double expectedTriangle[8] = {-1.0, -0.5, 0.0, 0.5, 1.0, 0.5, 0.0, -0.5};
    double rootHalf;
    double nanValue;
    double infValue;
    dcpSize index;

    rootHalf = 0.70710678118654752440;
    nanValue = bitsToDouble(makeBits((dcpU32)0x7FF80000U, 0));
    infValue = bitsToDouble(makeBits((dcpU32)0x7FF00000U, 0));

    CHECK(DCP_WaveGeneratorSine(8, 1.0, 8.0, 1.0, sine) == DCP_OK);
    CHECK(closeEnough(0.0, sine[0], 1.0e-9));
    CHECK(closeEnough(rootHalf, sine[1], 1.0e-9));
    CHECK(closeEnough(1.0, sine[2], 1.0e-9));
    CHECK(closeEnough(rootHalf, sine[3], 1.0e-9));
    CHECK(closeEnough(0.0, sine[4], 1.0e-9));
    CHECK(closeEnough(-rootHalf, sine[5], 1.0e-9));
    CHECK(closeEnough(-1.0, sine[6], 1.0e-9));
    CHECK(closeEnough(-rootHalf, sine[7], 1.0e-9));

    CHECK(DCP_WaveGeneratorSquare(8, 1.0, 8.0, 1.0, square) == DCP_OK);
    for (index = 0; index < 4; index++)
    {
        CHECK(square[index] == 1.0);
    }
    for (index = 4; index < 8; index++)
    {
        CHECK(square[index] == -1.0);
    }

    CHECK(DCP_WaveGeneratorTriangle(8, 1.0, 8.0, 1.0, triangle) == DCP_OK);
    for (index = 0; index < 8; index++)
    {
        CHECK(closeEnough(expectedTriangle[index], triangle[index], 1.0e-9));
    }
    CHECK(DCP_WaveGeneratorSine(8, 1.0, 8.0, 2.0, sine) == DCP_OK);
    CHECK(closeEnough(2.0, sine[2], 1.0e-9));
    CHECK(DCP_WaveGeneratorSine(0, 1.0, 8.0, 1.0, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveGeneratorSquare(0, 1.0, 8.0, 1.0, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveGeneratorTriangle(0, 1.0, 8.0, 1.0, DCP_NULL) == DCP_OK);

    CHECK(DCP_WaveGeneratorSine(8, 1.0, 8.0, 1.0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveGeneratorSine(8, 1.0, 0.0, 1.0, sine) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveGeneratorSine(8, 1.0, -1.0, 1.0, sine) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveGeneratorSine(8, 1.0, nanValue, 1.0, sine) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveGeneratorSine(8, 1.0, infValue, 1.0, sine) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveGeneratorSquare(8, nanValue, 8.0, 1.0, square) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveGeneratorTriangle(8, infValue, 8.0, 1.0, triangle) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testRollingHash(void)
{
    DCP_RollingHash *hash;
    DCP_RollingHash *reference;
    dcpU64 expected;
    dcpU64 hashValue;
    dcpI64 signedValue;
    dcpI64 referenceValue;
    dcpSize window;
    dcpSize index;

    CHECK(DCP_RollingHashCreate(&hash, 4, 257, DCP_NULL) == DCP_OK);
    CHECK(DCP_RollingHashWindowSize(hash, &window) == DCP_OK);
    CHECK(window == 4);
    expected = 0;
    for (index = 1; index <= 4; index++)
    {
        expected = expected * (dcpU64)257 + (dcpU64)index;
        CHECK(DCP_RollingHashAppend(hash, (dcpU8)index, &signedValue) == DCP_OK);
        CHECK((dcpU64)signedValue == expected);
    }
    CHECK(DCP_RollingHashValue(hash, &signedValue) == DCP_OK);
    CHECK((dcpU64)signedValue == expected);

    CHECK(DCP_RollingHashCreate(&reference, 4, 257, DCP_NULL) == DCP_OK);
    for (index = 2; index <= 5; index++)
    {
        CHECK(DCP_RollingHashAppend(reference, (dcpU8)index, DCP_NULL) == DCP_OK);
    }
    CHECK(DCP_RollingHashSlide(hash, 1, 5, &signedValue) == DCP_OK);
    CHECK(DCP_RollingHashValue(reference, &referenceValue) == DCP_OK);
    CHECK(signedValue == referenceValue);
    CHECK(DCP_RollingHashSlide(hash, 2, 6, &signedValue) == DCP_OK);
    DCP_RollingHashReset(hash);
    CHECK(DCP_RollingHashValue(hash, &signedValue) == DCP_OK);
    CHECK(signedValue == 0);

    expected = 0;
    for (index = 1; index <= 32; index++)
    {
        expected = expected * (dcpU64)257 + (dcpU64)(dcpU8)(index * 7);
        CHECK(DCP_RollingHashAppend(hash, (dcpU8)(index * 7), &signedValue) == DCP_OK);
    }
    CHECK((dcpU64)signedValue == expected);
    hashValue = (dcpU64)signedValue;
    CHECK(DCP_RollingHashSlide(hash, (dcpU8)7, (dcpU8)99, &signedValue) == DCP_OK);
    CHECK((dcpU64)signedValue != hashValue);

    DCP_RollingHashDestroy(hash);
    DCP_RollingHashDestroy(reference);
    DCP_RollingHashDestroy(DCP_NULL);

    hash = (DCP_RollingHash *)1;
    CHECK(DCP_RollingHashCreate(&hash, 0, 257, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(hash == DCP_NULL);
    CHECK(DCP_RollingHashCreate(&hash, 4, 1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RollingHashCreate(&hash, 4, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RollingHashCreate(&hash, 4, -7, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RollingHashCreate(DCP_NULL, 4, 257, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RollingHashAppend(DCP_NULL, 1, &signedValue) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RollingHashSlide(DCP_NULL, 1, 2, &signedValue) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RollingHashValue(DCP_NULL, &signedValue) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RollingHashWindowSize(DCP_NULL, &window) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_RollingHashReset(DCP_NULL);
}

static void testContentDefinedChunker(void)
{
    static dcpU8 data[5000];
    static dcpU8 tiny[12];
    DCP_ContentChunk *chunks;
    DCP_ContentChunk *duplicate;
    dcpSize chunkCount;
    dcpSize duplicateCount;
    dcpSize index;
    dcpSize position;
    dcpSize offset;
    dcpU32 seed;
    DCP_Status status;

    seed = 11;
    for (index = 0; index < 5000; index++)
    {
        seed = (seed * (dcpU32)1103515245U + (dcpU32)12345U) & (dcpU32)0x7FFFFFFFU;
        data[index] = (dcpU8)((seed >> 16) & 0xFF);
    }
    CHECK(DCP_ContentDefinedChunkerChunk(data, 5000, 64, 512, 128, 257, DCP_NULL, &chunks,
                                         &chunkCount) == DCP_OK);
    CHECK(chunkCount > 5);
    position = 0;
    for (index = 0; index < chunkCount; index++)
    {
        CHECK(chunks[index].offset == position);
        CHECK(chunks[index].length >= 1);
        CHECK(chunks[index].length <= 512);
        if (index + 1 < chunkCount)
        {
            CHECK(chunks[index].length >= 64);
        }
        position += chunks[index].length;
    }
    CHECK(position == 5000);
    CHECK(DCP_ContentDefinedChunkerChunk(data, 5000, 64, 512, 128, 257, DCP_NULL, &duplicate,
                                         &duplicateCount) == DCP_OK);
    CHECK(duplicateCount == chunkCount);
    for (index = 0; index < chunkCount && index < duplicateCount; index++)
    {
        CHECK(chunks[index].offset == duplicate[index].offset);
        CHECK(chunks[index].length == duplicate[index].length);
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), chunks);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), duplicate);

    chunks = (DCP_ContentChunk *)1;
    chunkCount = 99;
    CHECK(DCP_ContentDefinedChunkerChunk(data, 0, 64, 512, 128, 1, DCP_NULL, &chunks,
                                         &chunkCount) == DCP_OK);
    CHECK(chunkCount == 0);
    CHECK(chunks == DCP_NULL);

    CHECK(DCP_ContentDefinedChunkerChunk(data, 1, 64, 512, 128, 257, DCP_NULL, &chunks,
                                         &chunkCount) == DCP_OK);
    CHECK(chunkCount == 1);
    CHECK(chunks[0].offset == 0);
    CHECK(chunks[0].length == 1);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), chunks);

    for (index = 0; index < 12; index++)
    {
        tiny[index] = 0;
    }
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 10, 4, 8, 4, 257, DCP_NULL, &chunks, &chunkCount) ==
          DCP_OK);
    CHECK(chunkCount == 3);
    CHECK(chunks[0].offset == 0 && chunks[0].length == 4);
    CHECK(chunks[1].offset == 4 && chunks[1].length == 4);
    CHECK(chunks[2].offset == 8 && chunks[2].length == 2);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), chunks);

    for (index = 0; index < 12; index++)
    {
        tiny[index] = 1;
    }
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 12, 5, 5, 8, 257, DCP_NULL, &chunks, &chunkCount) ==
          DCP_OK);
    CHECK(chunkCount == 3);
    CHECK(chunks[0].offset == 0 && chunks[0].length == 5);
    CHECK(chunks[1].offset == 5 && chunks[1].length == 5);
    CHECK(chunks[2].offset == 10 && chunks[2].length == 2);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), chunks);

    chunks = (DCP_ContentChunk *)1;
    chunkCount = 99;
    CHECK(DCP_ContentDefinedChunkerChunk(DCP_NULL, 10, 4, 8, 4, 257, DCP_NULL, &chunks,
                                         &chunkCount) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(chunks == DCP_NULL && chunkCount == 0);
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 10, 0, 8, 4, 257, DCP_NULL, &chunks, &chunkCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 10, 6, 4, 4, 257, DCP_NULL, &chunks, &chunkCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 10, 4, 8, 0, 257, DCP_NULL, &chunks, &chunkCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 10, 4, 8, 6, 257, DCP_NULL, &chunks, &chunkCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 10, 4, 8, 4, 1, DCP_NULL, &chunks, &chunkCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 10, 4, 8, 4, 257, DCP_NULL, DCP_NULL, &chunkCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ContentDefinedChunkerChunk(tiny, 10, 4, 8, 4, 257, DCP_NULL, &chunks, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    offset = 0;
    (void)offset;
    (void)status;
}

static void testBackgroundValueFinder(void)
{
    dcpU8 frame[100];
    dcpU8 background;
    dcpU8 tieData[2];
    dcpU8 pairData[4];
    dcpSize count;
    dcpSize *indices;
    dcpSize index;

    for (index = 0; index < 100; index++)
    {
        frame[index] = 0;
    }
    frame[10] = 1;
    frame[20] = 2;
    frame[30] = 2;
    CHECK(DCP_BackgroundValueFinderFind(frame, 100, &background) == DCP_OK);
    CHECK(background == 0);
    CHECK(DCP_BackgroundValueFinderCount(frame, 100, 0, &count) == DCP_OK);
    CHECK(count == 97);
    CHECK(DCP_BackgroundValueFinderCount(frame, 100, 2, &count) == DCP_OK);
    CHECK(count == 2);
    CHECK(DCP_BackgroundValueFinderForeground(frame, 100, 0, DCP_NULL, &indices, &count) == DCP_OK);
    CHECK(count == 3);
    if (count == 3 && indices != DCP_NULL)
    {
        CHECK(indices[0] == 10);
        CHECK(indices[1] == 20);
        CHECK(indices[2] == 30);
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), indices);

    CHECK(DCP_BackgroundValueFinderForeground(frame, 100, 1, DCP_NULL, &indices, &count) == DCP_OK);
    CHECK(count == 99);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), indices);

    CHECK(DCP_BackgroundValueFinderForeground(frame, 0, 0, DCP_NULL, &indices, &count) == DCP_OK);
    CHECK(count == 0);
    CHECK(indices == DCP_NULL);

    tieData[0] = 1;
    tieData[1] = 2;
    CHECK(DCP_BackgroundValueFinderFind(tieData, 2, &background) == DCP_OK);
    CHECK(background == 1);
    pairData[0] = 5;
    pairData[1] = 9;
    pairData[2] = 9;
    pairData[3] = 5;
    CHECK(DCP_BackgroundValueFinderFind(pairData, 4, &background) == DCP_OK);
    CHECK(background == 5);
    CHECK(DCP_BackgroundValueFinderFind(pairData, 1, &background) == DCP_OK);
    CHECK(background == 5);

    CHECK(DCP_BackgroundValueFinderFind(frame, 0, &background) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BackgroundValueFinderFind(DCP_NULL, 1, &background) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BackgroundValueFinderFind(frame, 1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BackgroundValueFinderCount(DCP_NULL, 1, 0, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BackgroundValueFinderCount(frame, 1, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BackgroundValueFinderForeground(DCP_NULL, 1, 0, DCP_NULL, &indices, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BackgroundValueFinderForeground(frame, 1, 0, DCP_NULL, DCP_NULL, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BackgroundValueFinderForeground(frame, 1, 0, DCP_NULL, &indices, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testColorFormatConvertor(void)
{
    const dcpU8 rgb[18] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 123, 45, 200};
    const dcpU8 expectedGray[6] = {76, 150, 29, 255, 0, 86};
    const dcpU8 expectedYcbcr[18] = {76,  85,  255, 150, 44,  21,  29, 255, 107,
                                     255, 128, 128, 0,   128, 128, 86, 192, 154};
    dcpU8 ycbcr[18];
    dcpU8 roundTrip[18];
    dcpU8 gray[6];
    dcpU8 empty[1];
    dcpSize index;
    int difference;

    CHECK(DCP_ColorFormatConvertorRgbToYcbcr(rgb, 18, ycbcr) == DCP_OK);
    for (index = 0; index < 18; index++)
    {
        CHECK(ycbcr[index] == expectedYcbcr[index]);
    }
    CHECK(DCP_ColorFormatConvertorYcbcrToRgb(ycbcr, 18, roundTrip) == DCP_OK);
    for (index = 0; index < 18; index++)
    {
        difference = (int)rgb[index] - (int)roundTrip[index];
        if (difference < 0)
        {
            difference = -difference;
        }
        CHECK(difference <= 3);
    }
    CHECK(DCP_ColorFormatConvertorRgbToGrayscale(rgb, 18, gray) == DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(gray[index] == expectedGray[index]);
    }
    CHECK(DCP_ColorFormatConvertorRgbToYcbcr(empty, 0, empty) == DCP_OK);
    CHECK(DCP_ColorFormatConvertorYcbcrToRgb(empty, 0, empty) == DCP_OK);
    CHECK(DCP_ColorFormatConvertorRgbToGrayscale(empty, 0, empty) == DCP_OK);

    CHECK(DCP_ColorFormatConvertorRgbToYcbcr(rgb, 2, ycbcr) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ColorFormatConvertorYcbcrToRgb(rgb, 4, roundTrip) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ColorFormatConvertorRgbToGrayscale(rgb, 5, gray) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ColorFormatConvertorRgbToYcbcr(DCP_NULL, 3, ycbcr) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ColorFormatConvertorYcbcrToRgb(ycbcr, 3, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ColorFormatConvertorRgbToGrayscale(rgb, 3, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testKeyframeDecimator(void)
{
    const double times[6] = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0};
    const double linearValues[6] = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0};
    const double curvedValues[12] = {0.0, 0.0, 1.0, 1.0, 2.0, 2.0, 3.0, 10.0, 4.0, 4.0, 5.0, 5.0};
    const double singleValue[2] = {1.0, 2.0};
    const double singleTime[1] = {0.0};
    double restored[12];
    double singleRestored[2];
    double nanValue;
    double infValue;
    dcpSize *keys;
    dcpSize keyCount;
    dcpSize index;
    dcpSize dimension;
    double squared;
    double error;
    dcpSize badKeys[2];
    dcpSize emptyKeys[1];
    const double decreasingTimes[2] = {1.0, 0.0};
    const double twoValues[2] = {1.0, 2.0};

    nanValue = bitsToDouble(makeBits((dcpU32)0x7FF80000U, 0));
    infValue = bitsToDouble(makeBits((dcpU32)0x7FF00000U, 0));

    CHECK(DCP_KeyframeDecimatorSelect(times, linearValues, 6, 1, 0.0, DCP_NULL, &keys, &keyCount) ==
          DCP_OK);
    CHECK(keyCount == 2);
    if (keyCount == 2)
    {
        CHECK(keys[0] == 0 && keys[1] == 5);
    }
    CHECK(DCP_KeyframeDecimatorReconstruct(times, linearValues, 6, 1, keys, keyCount, restored) ==
          DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(closeEnough(linearValues[index], restored[index], 1.0e-12));
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), keys);

    CHECK(DCP_KeyframeDecimatorSelect(times, curvedValues, 6, 2, 0.5, DCP_NULL, &keys, &keyCount) ==
          DCP_OK);
    CHECK(keyCount == 5);
    if (keyCount == 5)
    {
        CHECK(keys[0] == 0);
        CHECK(keys[1] == 2);
        CHECK(keys[2] == 3);
        CHECK(keys[3] == 4);
        CHECK(keys[4] == 5);
    }
    CHECK(DCP_KeyframeDecimatorReconstruct(times, curvedValues, 6, 2, keys, keyCount, restored) ==
          DCP_OK);
    for (index = 0; index < 6; index++)
    {
        squared = 0.0;
        for (dimension = 0; dimension < 2; dimension++)
        {
            error = curvedValues[index * 2 + dimension] - restored[index * 2 + dimension];
            squared += error * error;
        }
        CHECK(squared <= 0.25 + 1.0e-9);
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), keys);

    CHECK(DCP_KeyframeDecimatorSelect(times, linearValues, 0, 1, 0.1, DCP_NULL, &keys, &keyCount) ==
          DCP_OK);
    CHECK(keyCount == 0);
    CHECK(keys == DCP_NULL);
    emptyKeys[0] = 0;
    CHECK(DCP_KeyframeDecimatorReconstruct(times, linearValues, 0, 1, emptyKeys, 0, DCP_NULL) ==
          DCP_OK);

    CHECK(DCP_KeyframeDecimatorSelect(singleTime, singleValue, 1, 2, 0.1, DCP_NULL, &keys,
                                      &keyCount) == DCP_OK);
    CHECK(keyCount == 1);
    if (keyCount == 1)
    {
        CHECK(keys[0] == 0);
    }
    CHECK(DCP_KeyframeDecimatorReconstruct(singleTime, singleValue, 1, 2, keys, keyCount,
                                           singleRestored) == DCP_OK);
    CHECK(singleRestored[0] == 1.0);
    CHECK(singleRestored[1] == 2.0);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), keys);

    CHECK(DCP_KeyframeDecimatorSelect(DCP_NULL, linearValues, 6, 1, 0.1, DCP_NULL, &keys,
                                      &keyCount) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KeyframeDecimatorSelect(times, DCP_NULL, 6, 1, 0.1, DCP_NULL, &keys, &keyCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KeyframeDecimatorSelect(decreasingTimes, twoValues, 2, 1, 0.1, DCP_NULL, &keys,
                                      &keyCount) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KeyframeDecimatorSelect(times, linearValues, 6, 1, -0.1, DCP_NULL, &keys,
                                      &keyCount) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KeyframeDecimatorSelect(times, linearValues, 6, 1, nanValue, DCP_NULL, &keys,
                                      &keyCount) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KeyframeDecimatorSelect(times, linearValues, 6, 1, infValue, DCP_NULL, &keys,
                                      &keyCount) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KeyframeDecimatorSelect(DCP_NULL, linearValues, 0, 1, 0.1, DCP_NULL, &keys,
                                      &keyCount) == DCP_ERROR_INVALID_ARGUMENT);

    badKeys[0] = 0;
    badKeys[1] = 2;
    CHECK(DCP_KeyframeDecimatorReconstruct(times, twoValues, 2, 1, badKeys, 2, restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    badKeys[0] = 1;
    badKeys[1] = 0;
    CHECK(DCP_KeyframeDecimatorReconstruct(times, twoValues, 2, 1, badKeys, 2, restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KeyframeDecimatorReconstruct(times, twoValues, 2, 1, badKeys, 0, restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_KeyframeDecimatorReconstruct(times, twoValues, 2, 1, DCP_NULL, 0, restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    badKeys[0] = 0;
    badKeys[1] = 1;
    CHECK(DCP_KeyframeDecimatorReconstruct(times, twoValues, 2, 1, badKeys, 2, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testShapeBinner(void)
{
    const dcpI32 values[8] = {0, 5, 9, 10, 15, 20, -5, 25};
    const dcpI32 edgeValues[3] = {4, 5, 6};
    dcpSize histogram[4];
    dcpSize edgeHistogram[3];
    dcpSize index;

    CHECK(DCP_ShapeBinnerBin(values, 8, 0, 20, 4, histogram) == DCP_OK);
    CHECK(histogram[0] == 3);
    CHECK(histogram[1] == 2);
    CHECK(histogram[2] == 1);
    CHECK(histogram[3] == 2);

    for (index = 0; index < 4; index++)
    {
        histogram[index] = 99;
    }
    CHECK(DCP_ShapeBinnerBin(DCP_NULL, 0, 0, 20, 4, histogram) == DCP_OK);
    for (index = 0; index < 4; index++)
    {
        CHECK(histogram[index] == 0);
    }

    CHECK(DCP_ShapeBinnerBin(edgeValues, 3, 5, 5, 3, edgeHistogram) == DCP_OK);
    CHECK(edgeHistogram[0] == 3);
    CHECK(edgeHistogram[1] == 0);
    CHECK(edgeHistogram[2] == 0);

    CHECK(DCP_ShapeBinnerBin(DCP_NULL, 1, 0, 20, 4, histogram) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ShapeBinnerBin(values, 8, 10, 0, 4, histogram) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ShapeBinnerBin(values, 8, 0, 20, 0, histogram) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ShapeBinnerBin(values, 8, 0, 20, 4, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

static double harmonicAcceleration(void *userData, dcpSize step, dcpSize dimension,
                                   const double *positions)
{
    (void)userData;
    (void)step;
    return -positions[dimension];
}

static double freeAcceleration(void *userData, dcpSize step, dcpSize dimension,
                               const double *positions)
{
    (void)userData;
    (void)step;
    (void)dimension;
    (void)positions;
    return 0.0;
}

static void testSymplecticIntegrator(void)
{
    static const double harmonicPositions[2] = {1.0, 0.0};
    static const double harmonicVelocities[2] = {0.0, 1.0};
    static const double freePositions[2] = {0.0, 0.0};
    static const double freeVelocities[2] = {1.0, 2.0};
    static const double zeroStepPositions[2] = {2.0, 3.0};
    static const double zeroStepVelocities[2] = {1.0, -1.0};
    static const double emptyPositions[1] = {1.0};
    static const double emptyVelocities[1] = {2.0};
    DCP_SymplecticResult *result;
    double positions[2];
    double velocities[2];
    double initialEnergy;
    double finalEnergy;
    double initialMomentum;
    double finalMomentum;
    double zeroStepEnergy;
    double zeroStepMomentum;
    dcpSize dimensions;
    double nanValue;
    double infValue;

    nanValue = bitsToDouble(makeBits((dcpU32)0x7FF80000U, 0));
    infValue = bitsToDouble(makeBits((dcpU32)0x7FF00000U, 0));

    CHECK(DCP_SymplecticIntegratorSimulate(harmonicPositions, harmonicVelocities, 2, 2000, 0.01,
                                           harmonicAcceleration, DCP_NULL, DCP_NULL,
                                           &result) == DCP_OK);
    CHECK(result != DCP_NULL);
    CHECK(DCP_SymplecticResultDimensions(result, &dimensions) == DCP_OK);
    CHECK(dimensions == 2);
    CHECK(DCP_SymplecticResultInitialEnergy(result, &initialEnergy) == DCP_OK);
    CHECK(DCP_SymplecticResultFinalEnergy(result, &finalEnergy) == DCP_OK);
    CHECK(initialEnergy > 0.0);
    CHECK(closeEnough(1.0, initialEnergy, 1.0e-9));
    CHECK(closeEnough(0.0, (finalEnergy - initialEnergy) / initialEnergy, 0.05));
    CHECK(DCP_SymplecticResultPositions(result, positions) == DCP_OK);
    CHECK(DCP_SymplecticResultVelocities(result, velocities) == DCP_OK);
    CHECK(DCP_SymplecticResultInitialMomentum(result, &initialMomentum) == DCP_OK);
    CHECK(DCP_SymplecticResultFinalMomentum(result, &finalMomentum) == DCP_OK);
    DCP_SymplecticResultDestroy(result);

    CHECK(DCP_SymplecticIntegratorSimulate(freePositions, freeVelocities, 2, 100, 0.1,
                                           freeAcceleration, DCP_NULL, DCP_NULL,
                                           &result) == DCP_OK);
    CHECK(DCP_SymplecticResultInitialMomentum(result, &initialMomentum) == DCP_OK);
    CHECK(DCP_SymplecticResultFinalMomentum(result, &finalMomentum) == DCP_OK);
    CHECK(closeEnough(3.0, initialMomentum, 1.0e-12));
    CHECK(closeEnough(initialMomentum, finalMomentum, 1.0e-12));
    CHECK(DCP_SymplecticResultPositions(result, positions) == DCP_OK);
    CHECK(closeEnough(10.0, positions[0], 1.0e-9));
    CHECK(closeEnough(20.0, positions[1], 1.0e-9));
    DCP_SymplecticResultDestroy(result);

    CHECK(DCP_SymplecticIntegratorSimulate(zeroStepPositions, zeroStepVelocities, 2, 0, 0.1,
                                           harmonicAcceleration, DCP_NULL, DCP_NULL,
                                           &result) == DCP_OK);
    CHECK(DCP_SymplecticResultInitialEnergy(result, &initialEnergy) == DCP_OK);
    CHECK(DCP_SymplecticResultFinalEnergy(result, &zeroStepEnergy) == DCP_OK);
    CHECK(DCP_SymplecticResultInitialMomentum(result, &initialMomentum) == DCP_OK);
    CHECK(DCP_SymplecticResultFinalMomentum(result, &zeroStepMomentum) == DCP_OK);
    CHECK(initialEnergy == zeroStepEnergy);
    CHECK(initialMomentum == zeroStepMomentum);
    CHECK(DCP_SymplecticResultPositions(result, positions) == DCP_OK);
    CHECK(positions[0] == 2.0 && positions[1] == 3.0);
    DCP_SymplecticResultDestroy(result);

    CHECK(DCP_SymplecticIntegratorSimulate(emptyPositions, emptyVelocities, 0, 5, 0.1,
                                           harmonicAcceleration, DCP_NULL, DCP_NULL,
                                           &result) == DCP_OK);
    CHECK(DCP_SymplecticResultDimensions(result, &dimensions) == DCP_OK);
    CHECK(dimensions == 0);
    CHECK(DCP_SymplecticResultInitialEnergy(result, &initialEnergy) == DCP_OK);
    CHECK(initialEnergy == 0.0);
    CHECK(DCP_SymplecticResultPositions(result, DCP_NULL) == DCP_OK);
    DCP_SymplecticResultDestroy(result);

    result = (DCP_SymplecticResult *)1;
    CHECK(DCP_SymplecticIntegratorSimulate(DCP_NULL, positions, 2, 1, 0.1, freeAcceleration,
                                           DCP_NULL, DCP_NULL,
                                           &result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(result == DCP_NULL);
    CHECK(DCP_SymplecticIntegratorSimulate(positions, DCP_NULL, 2, 1, 0.1, freeAcceleration,
                                           DCP_NULL, DCP_NULL,
                                           &result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymplecticIntegratorSimulate(positions, velocities, 2, 1, 0.0, freeAcceleration,
                                           DCP_NULL, DCP_NULL,
                                           &result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymplecticIntegratorSimulate(positions, velocities, 2, 1, -1.0, freeAcceleration,
                                           DCP_NULL, DCP_NULL,
                                           &result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymplecticIntegratorSimulate(positions, velocities, 2, 1, nanValue, freeAcceleration,
                                           DCP_NULL, DCP_NULL,
                                           &result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymplecticIntegratorSimulate(positions, velocities, 2, 1, infValue, freeAcceleration,
                                           DCP_NULL, DCP_NULL,
                                           &result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymplecticIntegratorSimulate(positions, velocities, 2, 1, 0.1, DCP_NULL, DCP_NULL,
                                           DCP_NULL, &result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymplecticIntegratorSimulate(positions, velocities, 2, 1, 0.1, freeAcceleration,
                                           DCP_NULL, DCP_NULL,
                                           DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_SymplecticResultDestroy(DCP_NULL);
    CHECK(DCP_SymplecticResultDimensions(DCP_NULL, &dimensions) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymplecticResultPositions(DCP_NULL, positions) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymplecticResultInitialEnergy(DCP_NULL, &initialEnergy) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testEventCameraQuadtree(void)
{
    DCP_CameraEvent events[4];
    DCP_CameraEvent *decoded;
    DCP_CameraEvent stableEvents[2];
    DCP_CameraEvent emptyEvents[1];
    DCP_CameraEvent *emptyDecoded;
    DCP_EventQuadtreeResult *result;
    dcpI32 width;
    dcpI32 height;
    dcpI32 minSize;
    dcpI32 maxSize;
    dcpI32 blockX[16];
    dcpI32 blockY[16];
    dcpI32 blockSize[16];
    dcpI32 blockCounts[16];
    dcpI64 blockFirst[16];
    dcpI32 eventX[4];
    dcpI32 eventY[4];
    dcpI64 deltas[4];
    dcpU8 polarity[4];
    dcpSize blockCount;
    dcpSize eventCount;
    dcpSize index;

    events[0].x = 7;
    events[0].y = 7;
    events[0].timestamp = 100;
    events[0].polarity = 1;
    events[1].x = 1;
    events[1].y = 2;
    events[1].timestamp = 50;
    events[1].polarity = 0;
    events[2].x = 2;
    events[2].y = 3;
    events[2].timestamp = 75;
    events[2].polarity = 1;
    events[3].x = 7;
    events[3].y = 6;
    events[3].timestamp = 40;
    events[3].polarity = 0;

    CHECK(DCP_EventCameraQuadtreeEncode(events, 4, 8, 8, 2, 4, DCP_NULL, &result) == DCP_OK);
    CHECK(result != DCP_NULL);
    CHECK(DCP_EventCameraQuadtreeWidth(result, &width) == DCP_OK);
    CHECK(width == 8);
    CHECK(DCP_EventCameraQuadtreeHeight(result, &height) == DCP_OK);
    CHECK(height == 8);
    CHECK(DCP_EventCameraQuadtreeMinimumBlockSize(result, &minSize) == DCP_OK);
    CHECK(minSize == 2);
    CHECK(DCP_EventCameraQuadtreeMaximumBlockSize(result, &maxSize) == DCP_OK);
    CHECK(maxSize == 4);
    CHECK(DCP_EventCameraQuadtreeBlockCount(result, &blockCount) == DCP_OK);
    CHECK(blockCount == 10);
    CHECK(DCP_EventCameraQuadtreeEventCount(result, &eventCount) == DCP_OK);
    CHECK(eventCount == 4);
    CHECK(DCP_EventCameraQuadtreeBlockX(result, blockX) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreeBlockY(result, blockY) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreeBlockSize(result, blockSize) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreeBlockEventCounts(result, blockCounts) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreeBlockFirstTimestamp(result, blockFirst) == DCP_OK);
    CHECK(blockCounts[2] == 1);
    CHECK(blockCounts[3] == 1);
    CHECK(blockCounts[9] == 2);
    CHECK(blockFirst[2] == 50);
    CHECK(blockFirst[3] == 75);
    CHECK(blockFirst[9] == 40);
    CHECK(DCP_EventCameraQuadtreeEventX(result, eventX) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreeEventY(result, eventY) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreeTimestampDeltas(result, deltas) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreePolarity(result, polarity) == DCP_OK);
    CHECK(eventX[0] == 1 && eventY[0] == 2);
    CHECK(eventX[1] == 2 && eventY[1] == 3);
    CHECK(eventX[2] == 7 && eventY[2] == 6);
    CHECK(eventX[3] == 7 && eventY[3] == 7);
    CHECK(deltas[0] == 50);
    CHECK(deltas[1] == 75);
    CHECK(deltas[2] == 40);
    CHECK(deltas[3] == 60);
    CHECK(polarity[0] == 0);
    CHECK(polarity[1] == 1);
    CHECK(polarity[2] == 0);
    CHECK(polarity[3] == 1);

    CHECK(DCP_EventCameraQuadtreeDecode(result, DCP_NULL, &decoded, &eventCount) == DCP_OK);
    CHECK(eventCount == 4);
    if (eventCount == 4 && decoded != DCP_NULL)
    {
        CHECK(decoded[0].x == 1 && decoded[0].y == 2 && decoded[0].timestamp == 50);
        CHECK(decoded[0].polarity == 0);
        CHECK(decoded[1].x == 2 && decoded[1].y == 3 && decoded[1].timestamp == 75);
        CHECK(decoded[1].polarity == 1);
        CHECK(decoded[2].x == 7 && decoded[2].y == 6 && decoded[2].timestamp == 40);
        CHECK(decoded[2].polarity == 0);
        CHECK(decoded[3].x == 7 && decoded[3].y == 7 && decoded[3].timestamp == 100);
        CHECK(decoded[3].polarity == 1);
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
    }
    DCP_EventCameraQuadtreeResultDestroy(result);

    stableEvents[0].x = 1;
    stableEvents[0].y = 1;
    stableEvents[0].timestamp = 10;
    stableEvents[0].polarity = 1;
    stableEvents[1].x = 0;
    stableEvents[1].y = 0;
    stableEvents[1].timestamp = 10;
    stableEvents[1].polarity = 5;
    CHECK(DCP_EventCameraQuadtreeEncode(stableEvents, 2, 4, 4, 2, 2, DCP_NULL, &result) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreeDecode(result, DCP_NULL, &decoded, &eventCount) == DCP_OK);
    CHECK(eventCount == 2);
    if (eventCount == 2 && decoded != DCP_NULL)
    {
        CHECK(decoded[0].x == 1 && decoded[0].y == 1);
        CHECK(decoded[1].x == 0 && decoded[1].y == 0);
        CHECK(decoded[1].polarity == 1);
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
    }
    DCP_EventCameraQuadtreeResultDestroy(result);

    emptyEvents[0].x = 0;
    emptyEvents[0].y = 0;
    emptyEvents[0].timestamp = 0;
    emptyEvents[0].polarity = 0;
    CHECK(DCP_EventCameraQuadtreeEncode(emptyEvents, 0, 8, 8, 2, 4, DCP_NULL, &result) == DCP_OK);
    CHECK(DCP_EventCameraQuadtreeBlockCount(result, &blockCount) == DCP_OK);
    CHECK(blockCount == 4);
    CHECK(DCP_EventCameraQuadtreeEventCount(result, &eventCount) == DCP_OK);
    CHECK(eventCount == 0);
    CHECK(DCP_EventCameraQuadtreeDecode(result, DCP_NULL, &emptyDecoded, &eventCount) == DCP_OK);
    CHECK(eventCount == 0);
    CHECK(emptyDecoded == DCP_NULL);
    DCP_EventCameraQuadtreeResultDestroy(result);

    result = (DCP_EventQuadtreeResult *)1;
    CHECK(DCP_EventCameraQuadtreeEncode(DCP_NULL, 0, 8, 8, 2, 4, DCP_NULL, &result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(result == DCP_NULL);
    events[0].x = 9;
    events[0].y = 0;
    CHECK(DCP_EventCameraQuadtreeEncode(events, 1, 8, 8, 2, 4, DCP_NULL, &result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    events[0].x = -1;
    events[0].y = 0;
    CHECK(DCP_EventCameraQuadtreeEncode(events, 1, 8, 8, 2, 4, DCP_NULL, &result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    events[0].x = 0;
    events[0].y = 0;
    CHECK(DCP_EventCameraQuadtreeEncode(events, 1, 8, 8, 3, 6, DCP_NULL, &result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_EventCameraQuadtreeEncode(events, 1, 8, 8, 3, 2, DCP_NULL, &result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_EventCameraQuadtreeEncode(events, 1, 10, 8, 2, 4, DCP_NULL, &result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_EventCameraQuadtreeEncode(events, 1, 0, 8, 2, 4, DCP_NULL, &result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_EventCameraQuadtreeEncode(events, 1, 8, 8, 2, 4, DCP_NULL, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_EventCameraQuadtreeDecode(DCP_NULL, DCP_NULL, &decoded, &eventCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_EventCameraQuadtreeResultDestroy(DCP_NULL);
    CHECK(DCP_EventCameraQuadtreeWidth(DCP_NULL, &width) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_EventCameraQuadtreeBlockCount(DCP_NULL, &blockCount) == DCP_ERROR_INVALID_ARGUMENT);
    (void)blockX;
    (void)blockY;
    (void)blockSize;
    (void)index;
}

static void testZigZagIterator(void)
{
    const dcpI64 expected[8] = {0, -1, 1, -2, 2, -3, 3, -4};
    DCP_ZigZagIterator *iterator;
    dcpI64 value;
    dcpBool hasNext;
    dcpSize index;
    dcpI64 roundTripValues[9];

    CHECK(DCP_ZigZagIteratorCreate(&iterator, 8, DCP_NULL) == DCP_OK);
    for (index = 0; index < 8; index++)
    {
        CHECK(DCP_ZigZagIteratorHasNext(iterator, &hasNext) == DCP_OK);
        CHECK(hasNext != 0);
        CHECK(DCP_ZigZagIteratorNext(iterator, &value) == DCP_OK);
        CHECK(value == expected[index]);
    }
    CHECK(DCP_ZigZagIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    CHECK(DCP_ZigZagIteratorNext(iterator, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_ZigZagIteratorDestroy(iterator);

    CHECK(DCP_ZigZagIteratorCreate(&iterator, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_ZigZagIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    CHECK(DCP_ZigZagIteratorNext(iterator, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_ZigZagIteratorDestroy(iterator);

    CHECK(DCP_ZigZagIteratorCreate(&iterator, 1, DCP_NULL) == DCP_OK);
    CHECK(DCP_ZigZagIteratorNext(iterator, &value) == DCP_OK);
    CHECK(value == 0);
    DCP_ZigZagIteratorDestroy(iterator);

    CHECK(DCP_ZigZagIteratorCreateDefault(&iterator, DCP_NULL) == DCP_OK);
    CHECK(DCP_ZigZagIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext != 0);
    CHECK(DCP_ZigZagIteratorNext(iterator, &value) == DCP_OK);
    CHECK(value == 0);
    CHECK(DCP_ZigZagIteratorNext(iterator, &value) == DCP_OK);
    CHECK(value == -1);
    DCP_ZigZagIteratorDestroy(iterator);

    iterator = (DCP_ZigZagIterator *)1;
    CHECK(DCP_ZigZagIteratorCreate(&iterator, -1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(iterator == DCP_NULL);
    CHECK(DCP_ZigZagIteratorCreate(DCP_NULL, 5, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ZigZagIteratorCreateDefault(DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ZigZagIteratorHasNext(DCP_NULL, &hasNext) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ZigZagIteratorNext(DCP_NULL, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_ZigZagIteratorDestroy(DCP_NULL);

    roundTripValues[0] = 0;
    roundTripValues[1] = 1;
    roundTripValues[2] = -1;
    roundTripValues[3] = 2;
    roundTripValues[4] = -2;
    roundTripValues[5] = DCP_I64_MAX;
    roundTripValues[6] = DCP_I64_MIN;
    roundTripValues[7] = 123456789;
    roundTripValues[8] = -123456789;
    for (index = 0; index < 9; index++)
    {
        CHECK(DCP_ZigZagDecode64(DCP_ZigZagEncode64(roundTripValues[index])) ==
              roundTripValues[index]);
    }
    CHECK(DCP_ZigZagEncode64(0) == 0);
    CHECK(DCP_ZigZagEncode64(-1) == 1);
    CHECK(DCP_ZigZagEncode64(1) == 2);
    CHECK(DCP_ZigZagEncode64(-2) == 3);
}

static void testSlurmIterator(void)
{
    DCP_SlurmIterator *iterator;
    const dcpI32 expected[10] = {0, 3, 6, 9, 2, 5, 8, 1, 4, 7};
    const dcpI32 expectedDefault[10] = {0, 7, 4, 1, 8, 5, 2, 9, 6, 3};
    dcpI32 value;
    dcpBool hasNext;
    dcpSize index;
    dcpSize count;
    dcpBool seen[10];

    for (index = 0; index < 10; index++)
    {
        seen[index] = 0;
    }
    CHECK(DCP_SlurmIteratorCreate(&iterator, 10, DCP_NULL) == DCP_OK);
    count = 0;
    while (1)
    {
        CHECK(DCP_SlurmIteratorHasNext(iterator, &hasNext) == DCP_OK);
        if (!hasNext)
        {
            break;
        }
        CHECK(DCP_SlurmIteratorNext(iterator, &value) == DCP_OK);
        CHECK(value == expectedDefault[count]);
        CHECK(value >= 0 && value < 10);
        CHECK(seen[value] == 0);
        seen[value] = 1;
        count++;
    }
    CHECK(count == 10);
    CHECK(DCP_SlurmIteratorNext(iterator, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_SlurmIteratorDestroy(iterator);

    CHECK(DCP_SlurmIteratorCreateWithStride(&iterator, 10, 3, DCP_NULL) == DCP_OK);
    for (index = 0; index < 10; index++)
    {
        CHECK(DCP_SlurmIteratorNext(iterator, &value) == DCP_OK);
        CHECK(value == expected[index]);
    }
    CHECK(DCP_SlurmIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    DCP_SlurmIteratorDestroy(iterator);

    CHECK(DCP_SlurmIteratorCreate(&iterator, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_SlurmIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    CHECK(DCP_SlurmIteratorNext(iterator, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_SlurmIteratorDestroy(iterator);

    CHECK(DCP_SlurmIteratorCreateWithStride(&iterator, 0, 5, DCP_NULL) == DCP_OK);
    CHECK(DCP_SlurmIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    DCP_SlurmIteratorDestroy(iterator);

    CHECK(DCP_SlurmIteratorCreate(&iterator, 1, DCP_NULL) == DCP_OK);
    CHECK(DCP_SlurmIteratorNext(iterator, &value) == DCP_OK);
    CHECK(value == 0);
    CHECK(DCP_SlurmIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    DCP_SlurmIteratorDestroy(iterator);

    iterator = (DCP_SlurmIterator *)1;
    CHECK(DCP_SlurmIteratorCreate(&iterator, -1, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(iterator == DCP_NULL);
    CHECK(DCP_SlurmIteratorCreateWithStride(&iterator, 10, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SlurmIteratorCreateWithStride(&iterator, 10, 2, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SlurmIteratorCreate(DCP_NULL, 10, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SlurmIteratorHasNext(DCP_NULL, &hasNext) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SlurmIteratorNext(DCP_NULL, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_SlurmIteratorDestroy(DCP_NULL);
}

static dcpI64 drainInterleaving(DCP_InterleavingIterator *iterator, dcpI64 *values,
                                dcpSize capacity)
{
    dcpI64 value;
    dcpI64 count;
    dcpBool hasNext;

    count = 0;
    while (count < (dcpI64)capacity)
    {
        if (DCP_InterleavingIteratorHasNext(iterator, &hasNext) != DCP_OK || !hasNext)
        {
            break;
        }
        if (DCP_InterleavingIteratorNext(iterator, &value) != DCP_OK)
        {
            break;
        }
        values[count] = value;
        count++;
    }
    return count;
}

static void testInterleavingIterator(void)
{
    const dcpI64 first[3] = {1, 2, 3};
    const dcpI64 second[4] = {4, 5, 6, 7};
    const dcpI64 third[3] = {8, 9, 10};
    const dcpI64 empty[1] = {0};
    DCP_InterleaveSource sources[3];
    DCP_InterleavingIterator *iterator;
    dcpI64 output[16];
    dcpI64 value;
    dcpI64 count;
    dcpBool hasNext;
    const dcpI64 expected1[7] = {1, 4, 2, 5, 3, 6, 7};
    const dcpI64 expected2[6] = {1, 2, 8, 9, 3, 10};
    const dcpI64 expected3[3] = {1, 2, 3};
    dcpSize index;

    sources[0].items = first;
    sources[0].count = 3;
    sources[1].items = second;
    sources[1].count = 4;
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 1, sizeof(dcpI64), sources, 2, DCP_NULL) ==
          DCP_OK);
    count = drainInterleaving(iterator, output, 16);
    CHECK(count == 7);
    for (index = 0; index < 7; index++)
    {
        CHECK(output[index] == expected1[index]);
    }
    CHECK(DCP_InterleavingIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    CHECK(DCP_InterleavingIteratorNext(iterator, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_InterleavingIteratorDestroy(iterator);

    sources[0].items = first;
    sources[0].count = 3;
    sources[1].items = third;
    sources[1].count = 3;
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 2, sizeof(dcpI64), sources, 2, DCP_NULL) ==
          DCP_OK);
    count = drainInterleaving(iterator, output, 16);
    CHECK(count == 6);
    for (index = 0; index < 6; index++)
    {
        CHECK(output[index] == expected2[index]);
    }
    DCP_InterleavingIteratorDestroy(iterator);

    sources[0].items = first;
    sources[0].count = 3;
    sources[1].items = DCP_NULL;
    sources[1].count = 0;
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 2, sizeof(dcpI64), sources, 2, DCP_NULL) ==
          DCP_OK);
    count = drainInterleaving(iterator, output, 16);
    CHECK(count == 3);
    for (index = 0; index < 3; index++)
    {
        CHECK(output[index] == expected3[index]);
    }
    DCP_InterleavingIteratorDestroy(iterator);

    sources[0].items = first;
    sources[0].count = 3;
    sources[1].items = second;
    sources[1].count = 4;
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 2, sizeof(dcpI64), sources, 2, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_InterleavingIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext != 0);
    CHECK(DCP_InterleavingIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext != 0);
    CHECK(DCP_InterleavingIteratorNext(iterator, &value) == DCP_OK);
    CHECK(value == 1);
    CHECK(DCP_InterleavingIteratorNext(iterator, &value) == DCP_OK);
    CHECK(value == 2);
    CHECK(DCP_InterleavingIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext != 0);
    CHECK(DCP_InterleavingIteratorNext(iterator, &value) == DCP_OK);
    CHECK(value == 4);
    DCP_InterleavingIteratorDestroy(iterator);

    sources[0].items = first;
    sources[0].count = 3;
    sources[1].items = second;
    sources[1].count = 2;
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 5, sizeof(dcpI64), sources, 2, DCP_NULL) ==
          DCP_OK);
    count = drainInterleaving(iterator, output, 16);
    CHECK(count == 5);
    if (count == 5)
    {
        CHECK(output[0] == 1 && output[1] == 2 && output[2] == 3);
        CHECK(output[3] == 4 && output[4] == 5);
    }
    DCP_InterleavingIteratorDestroy(iterator);

    sources[0].items = empty;
    sources[0].count = 0;
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 1, sizeof(dcpI64), sources, 1, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_InterleavingIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    CHECK(DCP_InterleavingIteratorNext(iterator, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_InterleavingIteratorDestroy(iterator);

    CHECK(DCP_InterleavingIteratorCreate(&iterator, 1, sizeof(dcpI64), DCP_NULL, 0, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_InterleavingIteratorHasNext(iterator, &hasNext) == DCP_OK);
    CHECK(hasNext == 0);
    CHECK(DCP_InterleavingIteratorNext(iterator, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_InterleavingIteratorDestroy(iterator);

    iterator = (DCP_InterleavingIterator *)1;
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 0, sizeof(dcpI64), sources, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(iterator == DCP_NULL);
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 1, 0, sources, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 1, sizeof(dcpI64), DCP_NULL, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    sources[0].items = DCP_NULL;
    sources[0].count = 2;
    CHECK(DCP_InterleavingIteratorCreate(&iterator, 1, sizeof(dcpI64), sources, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    sources[0].items = first;
    sources[0].count = 3;
    CHECK(DCP_InterleavingIteratorCreate(DCP_NULL, 1, sizeof(dcpI64), sources, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavingIteratorHasNext(DCP_NULL, &hasNext) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_InterleavingIteratorNext(DCP_NULL, &value) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_InterleavingIteratorDestroy(DCP_NULL);
}

int main(void)
{
    testTimeSeriesCodec();
    testPredictiveFilter();
    testPerceptualWeights();
    testWaveGenerator();
    testRollingHash();
    testContentDefinedChunker();
    testBackgroundValueFinder();
    testColorFormatConvertor();
    testKeyframeDecimator();
    testShapeBinner();
    testSymplecticIntegrator();
    testEventCameraQuadtree();
    testZigZagIterator();
    testSlurmIterator();
    testInterleavingIterator();

    if (gFailures == 0)
    {
        printf("all specialized/iterator tests passed\n");
        return 0;
    }
    printf("%d specialized/iterator test(s) failed\n", gFailures);
    return 1;
}
