#include "dcp/dcp.h"
#include "dcp/loss/groupq.h"
#include "dcp/loss/ttpack.h"

#include <stdio.h>
#include <string.h>

#define TT_GRID_SIZE 16
#define TT_RANK 3
#define TT_GROUP_SIZE 16
#define TT_PI 3.14159265358979323846

static void ttSinCos(double x, double *sine, double *cosine)
{
    static const double halfPi1 = 1.57079632673412561417e+00;
    static const double halfPi2 = 6.07710050650619224932e-11;
    static const double halfPi3 = 2.02226624879595063154e-21;
    double qd;
    double r;
    double r2;
    double s;
    double c;
    double resultSin;
    double resultCos;
    dcpI64 q;
    dcpI64 quadrant;

    qd = x / (halfPi1 + halfPi2 + halfPi3);
    if (qd >= 0.0)
    {
        qd = qd + 0.5;
    }
    else
    {
        qd = qd - 0.5;
    }
    q = (dcpI64)qd;
    r = x - (double)q * halfPi1;
    r = r - (double)q * halfPi2;
    r = r - (double)q * halfPi3;
    r2 = r * r;
    s = r * (1.0 +
             r2 * (-1.0 / 6.0 +
                   r2 * (1.0 / 120.0 + r2 * (-1.0 / 5040.0 +
                                             r2 * (1.0 / 362880.0 +
                                                   r2 * (-1.0 / 39916800.0 +
                                                         r2 * (1.0 / 6227020800.0 +
                                                               r2 * (-1.0 / 1307674368000.0))))))));
    c = 1.0 + r2 * (-1.0 / 2.0 +
                    r2 * (1.0 / 24.0 +
                          r2 * (-1.0 / 720.0 +
                                r2 * (1.0 / 40320.0 + r2 * (-1.0 / 3628800.0 +
                                                            r2 * (1.0 / 479001600.0 +
                                                                  r2 * (-1.0 / 87178291200.0)))))));
    quadrant = q % 4;
    if (quadrant < 0)
    {
        quadrant += 4;
    }
    if (quadrant == 0)
    {
        resultSin = s;
        resultCos = c;
    }
    else if (quadrant == 1)
    {
        resultSin = c;
        resultCos = -s;
    }
    else if (quadrant == 2)
    {
        resultSin = -s;
        resultCos = -c;
    }
    else
    {
        resultSin = -c;
        resultCos = s;
    }
    *sine = resultSin;
    *cosine = resultCos;
}

static double ttSin(double x)
{
    double s;
    double c;

    s = 0.0;
    c = 0.0;
    ttSinCos(x, &s, &c);
    return s;
}

static double ttCos(double x)
{
    double s;
    double c;

    s = 0.0;
    c = 0.0;
    ttSinCos(x, &s, &c);
    return c;
}

static double ttCoordinate(dcpSize index)
{
    return -1.0 + 2.0 * (double)index / (double)(TT_GRID_SIZE - 1);
}

static double ttCoordinateFunction(double x, double y)
{
    return 0.5 + 0.75 * x * y + 0.25 * ttSin(TT_PI * x) * ttCos(TT_PI * y);
}

static DCP_Status ttQuantizeCore(const DCP_TTCore *core, DCP_TTCore *out)
{
    const DCP_Allocator *allocator;
    dcpSize count;
    float *floatValues;
    float *restored;
    double *values;
    DCP_GroupWiseQuantized *quantized;
    DCP_Status status;
    dcpSize index;

    allocator = DCP_DefaultAllocator();
    count = core->leftRank * core->physicalSize * core->rightRank;
    floatValues = (float *)DCP_AllocatorAllocate(allocator, count * sizeof(float));
    restored = (float *)DCP_AllocatorAllocate(allocator, count * sizeof(float));
    values = (double *)DCP_AllocatorAllocate(allocator, count * sizeof(double));
    quantized = DCP_NULL;
    if (floatValues == DCP_NULL || restored == DCP_NULL || values == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, floatValues);
        DCP_AllocatorDeallocate(allocator, restored);
        DCP_AllocatorDeallocate(allocator, values);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        floatValues[index] = (float)core->values[index];
    }
    status = DCP_GroupWiseQuantize(&quantized, floatValues, count, TT_GROUP_SIZE,
                                   DCP_GROUP_FORMAT_INT4, 0U, allocator);
    if (status == DCP_OK)
    {
        status = DCP_GroupWiseDequantize(quantized, restored, count);
    }
    if (status == DCP_OK)
    {
        for (index = 0; index < count; index++)
        {
            values[index] = (double)restored[index];
        }
        status = DCP_TensorTrainCoreInit(out, core->leftRank, core->physicalSize, core->rightRank,
                                         values, allocator);
    }
    DCP_GroupWiseQuantizedDestroy(quantized);
    DCP_AllocatorDeallocate(allocator, floatValues);
    DCP_AllocatorDeallocate(allocator, restored);
    DCP_AllocatorDeallocate(allocator, values);
    return status;
}

int main(void)
{
    static const dcpSize queryX[6] = {0, 3, 8, 12, 15, 5};
    static const dcpSize queryY[6] = {0, 7, 8, 4, 15, 11};
    double firstValues[TT_GRID_SIZE * TT_RANK];
    double secondValues[TT_RANK * TT_GRID_SIZE];
    DCP_TTCore firstCore;
    DCP_TTCore secondCore;
    DCP_TTCore quantized[2];
    DCP_TTCore *unpacked;
    dcpSize unpackedCount;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    const dcpU8 *packedData;
    dcpSize packedBytes;
    int packRoundTrip;
    double dense[TT_GRID_SIZE * TT_GRID_SIZE];
    dcpSize contractedCount;
    double maxAbsError;
    double coreVersusDenseError;
    double expected;
    double viaCore;
    double viaDense;
    double difference;
    dcpSize coordinates[2];
    dcpSize query;
    dcpSize xIndex;
    dcpSize yIndex;
    dcpSize index;
    dcpSize count;
    dcpSize parameterCount;
    double x;
    double y;
    DCP_Status status;

    for (xIndex = 0; xIndex < (dcpSize)TT_GRID_SIZE; xIndex++)
    {
        x = ttCoordinate(xIndex);
        firstValues[xIndex * TT_RANK] = 0.5;
        firstValues[xIndex * TT_RANK + 1U] = x;
        firstValues[xIndex * TT_RANK + 2U] = 0.25 * ttSin(TT_PI * x);
    }
    for (yIndex = 0; yIndex < (dcpSize)TT_GRID_SIZE; yIndex++)
    {
        y = ttCoordinate(yIndex);
        secondValues[yIndex] = 1.0;
        secondValues[TT_GRID_SIZE + yIndex] = 0.75 * y;
        secondValues[2U * TT_GRID_SIZE + yIndex] = ttCos(TT_PI * y);
    }
    memset(quantized, 0, sizeof(quantized));
    memset(&firstCore, 0, sizeof(firstCore));
    memset(&secondCore, 0, sizeof(secondCore));
    status = DCP_TensorTrainCoreInit(&firstCore, 1U, TT_GRID_SIZE, TT_RANK, firstValues, DCP_NULL);
    if (status == DCP_OK)
    {
        status =
            DCP_TensorTrainCoreInit(&secondCore, TT_RANK, TT_GRID_SIZE, 1U, secondValues, DCP_NULL);
    }
    if (status == DCP_OK)
    {
        status = ttQuantizeCore(&firstCore, &quantized[0]);
    }
    if (status == DCP_OK)
    {
        status = ttQuantizeCore(&secondCore, &quantized[1]);
    }
    DCP_TensorTrainCoreDestroy(&firstCore);
    DCP_TensorTrainCoreDestroy(&secondCore);
    if (status != DCP_OK)
    {
        DCP_TensorTrainCoreDestroy(&quantized[0]);
        DCP_TensorTrainCoreDestroy(&quantized[1]);
        return 1;
    }
    output = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
    if (status == DCP_OK)
    {
        status = DCP_TensorTrainPack(output, quantized, 2U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        DCP_TensorTrainCoreDestroy(&quantized[0]);
        DCP_TensorTrainCoreDestroy(&quantized[1]);
        return 1;
    }
    packedData = DCP_BitOutputData(output);
    packedBytes = DCP_BitOutputSize(output);
    input = DCP_NULL;
    unpacked = DCP_NULL;
    unpackedCount = 0;
    status = DCP_CreateByteArrayBitInput(&input, packedData, packedBytes);
    if (status == DCP_OK)
    {
        status = DCP_TensorTrainUnpack(input, &unpacked, &unpackedCount, DCP_NULL);
    }
    DCP_DestroyBitInput(input);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        DCP_TensorTrainCoreDestroy(&quantized[0]);
        DCP_TensorTrainCoreDestroy(&quantized[1]);
        return 1;
    }
    packRoundTrip = unpackedCount == 2U ? 1 : 0;
    for (index = 0; packRoundTrip != 0 && index < 2U; index++)
    {
        count =
            quantized[index].leftRank * quantized[index].physicalSize * quantized[index].rightRank;
        if (quantized[index].leftRank != unpacked[index].leftRank ||
            quantized[index].physicalSize != unpacked[index].physicalSize ||
            quantized[index].rightRank != unpacked[index].rightRank ||
            memcmp(quantized[index].values, unpacked[index].values, count * sizeof(double)) != 0)
        {
            packRoundTrip = 0;
        }
    }
    contractedCount = 0;
    status = DCP_TensorTrainContract(unpacked, unpackedCount, dense, TT_GRID_SIZE * TT_GRID_SIZE,
                                     &contractedCount);
    if (status != DCP_OK || contractedCount != (dcpSize)(TT_GRID_SIZE * TT_GRID_SIZE))
    {
        DCP_TensorTrainCoresDestroy(unpacked, unpackedCount);
        DCP_DestroyBitOutput(output);
        DCP_TensorTrainCoreDestroy(&quantized[0]);
        DCP_TensorTrainCoreDestroy(&quantized[1]);
        return 1;
    }
    maxAbsError = 0.0;
    coreVersusDenseError = 0.0;
    for (query = 0; query < 6U; query++)
    {
        x = ttCoordinate(queryX[query]);
        y = ttCoordinate(queryY[query]);
        expected = ttCoordinateFunction(x, y);
        coordinates[0] = queryX[query];
        coordinates[1] = queryY[query];
        viaCore = 0.0;
        status = DCP_TensorTrainContractAt(unpacked, unpackedCount, coordinates, &viaCore);
        if (status != DCP_OK)
        {
            return 1;
        }
        viaDense = dense[queryX[query] * TT_GRID_SIZE + queryY[query]];
        difference = expected - viaCore;
        if (difference < 0.0)
        {
            difference = -difference;
        }
        if (difference > maxAbsError)
        {
            maxAbsError = difference;
        }
        difference = viaCore - viaDense;
        if (difference < 0.0)
        {
            difference = -difference;
        }
        if (difference > coreVersusDenseError)
        {
            coreVersusDenseError = difference;
        }
    }
    parameterCount = quantized[0].leftRank * quantized[0].physicalSize * quantized[0].rightRank +
                     quantized[1].leftRank * quantized[1].physicalSize * quantized[1].rightRank;
    printf("Tensor-train coordinate: grid=%dx%d params=%lu packed=%lu bytes queries=6 "
           "maxErr=%.4f denseErr=%.6f exactPack=%s\n",
           TT_GRID_SIZE, TT_GRID_SIZE, (unsigned long)parameterCount, (unsigned long)packedBytes,
           maxAbsError, coreVersusDenseError, packRoundTrip != 0 ? "true" : "false");
    DCP_TensorTrainCoresDestroy(unpacked, unpackedCount);
    DCP_DestroyBitOutput(output);
    DCP_TensorTrainCoreDestroy(&quantized[0]);
    DCP_TensorTrainCoreDestroy(&quantized[1]);
    return packRoundTrip != 0 ? 0 : 1;
}
