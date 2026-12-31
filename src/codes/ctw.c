#include "dcp/codes/ctw.h"

#include "internal/ctxarith.h"

#define DCP_CTW_MAX_DEPTH 12U
#define DCP_CTW_BINARY_TOTAL 65536U
#define DCP_CTW_LN2 0.693147180559945309417232121458176568
#define DCP_CTW_LOG_HALF (-DCP_CTW_LN2)
#define DCP_CTW_MAX_PATH 13U

typedef struct DCP_CtwNode
{
    dcpU32 zeroCount;
    dcpU32 oneCount;
    double logKt;
    double logPw;
    dcpI32 childZero;
    dcpI32 childOne;
} DCP_CtwNode;

typedef struct DCP_CtwModel
{
    dcpU32 depth;
    DCP_CtwNode *nodes;
    dcpU32 nodeCount;
    dcpU32 maxNodes;
    dcpI32 path[DCP_CTW_MAX_PATH];
    dcpU32 savedZero[DCP_CTW_MAX_PATH];
    dcpU32 savedOne[DCP_CTW_MAX_PATH];
    double savedLogKt[DCP_CTW_MAX_PATH];
    double savedLogPw[DCP_CTW_MAX_PATH];
} DCP_CtwModel;

static double dcpCtwLog(double x)
{
    double m;
    double y;
    double y2;
    double term;
    double sum;
    double k;
    dcpI32 exponent;
    dcpU32 iterations;

    if (!(x > 0.0))
    {
        return -1.0e308;
    }
    m = x;
    exponent = 0;
    while (m >= 2.0)
    {
        m *= 0.5;
        exponent++;
    }
    while (m < 1.0)
    {
        m *= 2.0;
        exponent--;
    }
    y = (m - 1.0) / (m + 1.0);
    y2 = y * y;
    term = y;
    sum = 0.0;
    k = 1.0;
    iterations = 0;
    while ((term > 1.0e-20 || term < -1.0e-20) && iterations < 100U)
    {
        sum += term / k;
        term *= y2;
        k += 2.0;
        iterations++;
    }
    return (double)exponent * DCP_CTW_LN2 + 2.0 * sum;
}

static double dcpCtwLog1p(double u)
{
    double y;
    double y2;
    double term;
    double sum;
    double k;
    dcpU32 iterations;

    if (u > 0.5 || u < -0.5)
    {
        return dcpCtwLog(1.0 + u);
    }
    y = u / (2.0 + u);
    y2 = y * y;
    term = y;
    sum = 0.0;
    k = 1.0;
    iterations = 0;
    while ((term > 1.0e-20 || term < -1.0e-20) && iterations < 100U)
    {
        sum += term / k;
        term *= y2;
        k += 2.0;
        iterations++;
    }
    return 2.0 * sum;
}

static double dcpCtwExp(double x)
{
    double q;
    double r;
    double term;
    double sum;
    dcpI64 n;
    dcpI64 index;

    if (x < -700.0)
    {
        return 0.0;
    }
    if (x > 700.0)
    {
        return 1.0e300;
    }
    q = x / DCP_CTW_LN2;
    if (q >= 0.0)
    {
        n = (dcpI64)(q + 0.5);
    }
    else
    {
        n = (dcpI64)(q - 0.5);
    }
    r = x - (double)n * DCP_CTW_LN2;
    sum = 1.0;
    term = 1.0;
    for (index = 1; index < 60; index++)
    {
        term *= r / (double)index;
        sum += term;
        if (term < 1.0e-19 && term > -1.0e-19)
        {
            break;
        }
    }
    if (n >= 0)
    {
        for (index = 0; index < n; index++)
        {
            sum *= 2.0;
            if (sum > 1.0e300)
            {
                break;
            }
        }
    }
    else
    {
        for (index = 0; index < -n; index++)
        {
            sum *= 0.5;
            if (sum == 0.0)
            {
                break;
            }
        }
    }
    return sum;
}

static double dcpCtwLogAddExp(double first, double second)
{
    double maximum;
    double difference;

    maximum = first > second ? first : second;
    difference = first - second;
    if (difference < 0.0)
    {
        difference = -difference;
    }
    return maximum + dcpCtwLog1p(dcpCtwExp(-difference));
}

static DCP_Status dcpCtwModelInit(DCP_CtwModel *model, dcpU32 depth, const DCP_Allocator *allocator)
{
    dcpU32 maxNodes;
    dcpU32 index;

    model->depth = depth;
    model->nodes = DCP_NULL;
    model->nodeCount = 0;
    model->maxNodes = 0;
    maxNodes = (((dcpU32)1) << (depth + 1U)) - 1U;
    model->nodes =
        (DCP_CtwNode *)DCP_AllocatorAllocate(allocator, (dcpSize)maxNodes * sizeof(DCP_CtwNode));
    if (model->nodes == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    model->maxNodes = maxNodes;
    model->nodeCount = 1;
    model->nodes[0].zeroCount = 0;
    model->nodes[0].oneCount = 0;
    model->nodes[0].logKt = 0.0;
    model->nodes[0].logPw = 0.0;
    model->nodes[0].childZero = -1;
    model->nodes[0].childOne = -1;
    for (index = 0; index < DCP_CTW_MAX_PATH; index++)
    {
        model->path[index] = 0;
        model->savedZero[index] = 0;
        model->savedOne[index] = 0;
        model->savedLogKt[index] = 0.0;
        model->savedLogPw[index] = 0.0;
    }
    return DCP_OK;
}

static void dcpCtwModelFree(DCP_CtwModel *model, const DCP_Allocator *allocator)
{
    if (model->nodes != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, model->nodes);
    }
    model->nodes = DCP_NULL;
    model->nodeCount = 0;
    model->maxNodes = 0;
}

static DCP_Status dcpCtwPreparePath(DCP_CtwModel *model, dcpU64 history)
{
    dcpU32 depthIndex;
    dcpI32 current;
    dcpI32 child;
    dcpU32 branch;

    model->path[0] = 0;
    current = 0;
    for (depthIndex = 1; depthIndex <= model->depth; depthIndex++)
    {
        branch = (dcpU32)((history >> (depthIndex - 1U)) & 1);
        if (branch == 0)
        {
            child = model->nodes[current].childZero;
        }
        else
        {
            child = model->nodes[current].childOne;
        }
        if (child < 0)
        {
            if (model->nodeCount >= model->maxNodes)
            {
                return DCP_ERROR_INTERNAL;
            }
            child = (dcpI32)model->nodeCount;
            model->nodeCount++;
            model->nodes[child].zeroCount = 0;
            model->nodes[child].oneCount = 0;
            model->nodes[child].logKt = 0.0;
            model->nodes[child].logPw = 0.0;
            model->nodes[child].childZero = -1;
            model->nodes[child].childOne = -1;
            if (branch == 0)
            {
                model->nodes[current].childZero = child;
            }
            else
            {
                model->nodes[current].childOne = child;
            }
        }
        model->path[depthIndex] = child;
        current = child;
    }
    return DCP_OK;
}

static void dcpCtwSavePath(DCP_CtwModel *model)
{
    dcpU32 depthIndex;
    DCP_CtwNode *node;

    for (depthIndex = 0; depthIndex <= model->depth; depthIndex++)
    {
        node = &model->nodes[model->path[depthIndex]];
        model->savedZero[depthIndex] = node->zeroCount;
        model->savedOne[depthIndex] = node->oneCount;
        model->savedLogKt[depthIndex] = node->logKt;
        model->savedLogPw[depthIndex] = node->logPw;
    }
}

static void dcpCtwRestorePath(DCP_CtwModel *model)
{
    dcpU32 depthIndex;
    DCP_CtwNode *node;

    for (depthIndex = 0; depthIndex <= model->depth; depthIndex++)
    {
        node = &model->nodes[model->path[depthIndex]];
        node->zeroCount = model->savedZero[depthIndex];
        node->oneCount = model->savedOne[depthIndex];
        node->logKt = model->savedLogKt[depthIndex];
        node->logPw = model->savedLogPw[depthIndex];
    }
}

static void dcpCtwApplyUpdate(DCP_CtwModel *model, dcpU32 bit)
{
    dcpU32 depthIndex;
    dcpI32 childIndex;
    dcpU32 total;
    dcpU32 oldCount;
    double childZeroLogPw;
    double childOneLogPw;
    DCP_CtwNode *node;

    for (depthIndex = 0; depthIndex <= model->depth; depthIndex++)
    {
        node = &model->nodes[model->path[depthIndex]];
        total = node->zeroCount + node->oneCount;
        oldCount = bit == 0 ? node->zeroCount : node->oneCount;
        node->logKt += dcpCtwLog((double)oldCount + 0.5) - dcpCtwLog((double)total + 1.0);
        if (bit == 0)
        {
            node->zeroCount++;
        }
        else
        {
            node->oneCount++;
        }
    }
    for (childIndex = (dcpI32)model->depth; childIndex >= 0; childIndex--)
    {
        node = &model->nodes[model->path[childIndex]];
        if ((dcpU32)childIndex == model->depth)
        {
            node->logPw = node->logKt;
        }
        else
        {
            if (node->childZero < 0)
            {
                childZeroLogPw = 0.0;
            }
            else
            {
                childZeroLogPw = model->nodes[node->childZero].logPw;
            }
            if (node->childOne < 0)
            {
                childOneLogPw = 0.0;
            }
            else
            {
                childOneLogPw = model->nodes[node->childOne].logPw;
            }
            node->logPw = dcpCtwLogAddExp(DCP_CTW_LOG_HALF + node->logKt,
                                          DCP_CTW_LOG_HALF + childZeroLogPw + childOneLogPw);
        }
    }
}

static double dcpCtwCandidateLogPw(DCP_CtwModel *model, dcpU32 bit)
{
    double result;

    dcpCtwSavePath(model);
    dcpCtwApplyUpdate(model, bit);
    result = model->nodes[model->path[0]].logPw;
    dcpCtwRestorePath(model);
    return result;
}

static dcpU64 dcpCtwScaledZeroProbability(double beforeLogPw, double zeroLogPw)
{
    double probabilityZero;
    dcpU64 scaled;

    probabilityZero = dcpCtwExp(zeroLogPw - beforeLogPw);
    if (probabilityZero != probabilityZero || probabilityZero <= 0.0)
    {
        probabilityZero = 1.0 / (double)DCP_CTW_BINARY_TOTAL;
    }
    else if (probabilityZero >= 1.0)
    {
        probabilityZero = 1.0 - (1.0 / (double)DCP_CTW_BINARY_TOTAL);
    }
    scaled = (dcpU64)(probabilityZero * (double)DCP_CTW_BINARY_TOTAL + 0.5);
    if (scaled < 1U)
    {
        scaled = 1U;
    }
    if (scaled >= (dcpU64)DCP_CTW_BINARY_TOTAL)
    {
        scaled = (dcpU64)DCP_CTW_BINARY_TOTAL - 1U;
    }
    return scaled;
}

DCP_Status DCP_CtwEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              dcpU32 depth, const DCP_Allocator *allocator)
{
    DCP_CtwModel model;
    DCP_CtxArithEncoder encoder;
    dcpU64 history;
    dcpU64 historyMask;
    dcpU64 zeroWeight;
    double beforeLogPw;
    double zeroLogPw;
    dcpU32 bit;
    dcpI32 bitIndex;
    dcpU8 byte;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (depth < 1U || depth > DCP_CTW_MAX_DEPTH)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)depth);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpCtwModelInit(&model, depth, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    encoder.output = output;
    encoder.low = 0;
    encoder.high = DCP_CTX_ARITH_MASK;
    encoder.pendingBits = 0;
    historyMask = (((dcpU64)1) << depth) - 1U;
    history = 0;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            dcpCtwModelFree(&model, allocator);
            return status;
        }
        for (bitIndex = 7; bitIndex >= 0; bitIndex--)
        {
            bit = ((dcpU32)byte >> (dcpU32)bitIndex) & 1U;
            status = dcpCtwPreparePath(&model, history);
            if (status != DCP_OK)
            {
                dcpCtwModelFree(&model, allocator);
                return status;
            }
            beforeLogPw = model.nodes[0].logPw;
            zeroLogPw = dcpCtwCandidateLogPw(&model, 0);
            zeroWeight = dcpCtwScaledZeroProbability(beforeLogPw, zeroLogPw);
            if (bit == 0)
            {
                status = dcpCtxArithEncode(&encoder, 0, zeroWeight, (dcpU64)DCP_CTW_BINARY_TOTAL);
            }
            else
            {
                status = dcpCtxArithEncode(&encoder, zeroWeight, (dcpU64)DCP_CTW_BINARY_TOTAL,
                                           (dcpU64)DCP_CTW_BINARY_TOTAL);
            }
            if (status != DCP_OK)
            {
                dcpCtwModelFree(&model, allocator);
                return status;
            }
            dcpCtwApplyUpdate(&model, bit);
            history = ((history << 1) | (dcpU64)bit) & historyMask;
        }
    }
    status = dcpCtxArithFinish(&encoder);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits64(output, 32, 0);
    }
    dcpCtwModelFree(&model, allocator);
    return status;
}

DCP_Status DCP_CtwEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                         dcpU32 depth)
{
    return DCP_CtwEncodeAlloc(output, input, inputLength, depth, DCP_DefaultAllocator());
}

DCP_Status DCP_CtwDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator)
{
    DCP_CtwModel model;
    DCP_CtxArithDecoder decoder;
    dcpU64 readValue;
    dcpU64 history;
    dcpU64 historyMask;
    dcpU64 zeroWeight;
    dcpU64 symbolValue;
    double beforeLogPw;
    double zeroLogPw;
    dcpU32 streamDepth;
    dcpU32 bit;
    dcpU32 byteValue;
    dcpI32 bitIndex;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    status = DCP_BitInputReadBits64(input, 8, &readValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (readValue < 1U || readValue > DCP_CTW_MAX_DEPTH)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    streamDepth = (dcpU32)readValue;
    status = dcpCtwModelInit(&model, streamDepth, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpCtxArithDecoderInit(&decoder, input);
    if (status != DCP_OK)
    {
        dcpCtwModelFree(&model, allocator);
        return status;
    }
    historyMask = (((dcpU64)1) << streamDepth) - 1U;
    history = 0;
    for (index = 0; index < outputLength; index++)
    {
        byteValue = 0;
        for (bitIndex = 7; bitIndex >= 0; bitIndex--)
        {
            status = dcpCtwPreparePath(&model, history);
            if (status != DCP_OK)
            {
                dcpCtwModelFree(&model, allocator);
                return status;
            }
            beforeLogPw = model.nodes[0].logPw;
            zeroLogPw = dcpCtwCandidateLogPw(&model, 0);
            zeroWeight = dcpCtwScaledZeroProbability(beforeLogPw, zeroLogPw);
            if (!dcpCtxArithDecoderValue(&decoder, (dcpU64)DCP_CTW_BINARY_TOTAL, &symbolValue) ||
                symbolValue >= (dcpU64)DCP_CTW_BINARY_TOTAL)
            {
                dcpCtwModelFree(&model, allocator);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            if (symbolValue < zeroWeight)
            {
                bit = 0;
                status =
                    dcpCtxArithDecoderUpdate(&decoder, 0, zeroWeight, (dcpU64)DCP_CTW_BINARY_TOTAL);
            }
            else
            {
                bit = 1;
                status =
                    dcpCtxArithDecoderUpdate(&decoder, zeroWeight, (dcpU64)DCP_CTW_BINARY_TOTAL,
                                             (dcpU64)DCP_CTW_BINARY_TOTAL);
            }
            if (status != DCP_OK)
            {
                dcpCtwModelFree(&model, allocator);
                return status;
            }
            dcpCtwApplyUpdate(&model, bit);
            history = ((history << 1) | (dcpU64)bit) & historyMask;
            byteValue = (byteValue << 1) | bit;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)byteValue);
        if (status != DCP_OK)
        {
            dcpCtwModelFree(&model, allocator);
            return status;
        }
    }
    dcpCtwModelFree(&model, allocator);
    return DCP_OK;
}

DCP_Status DCP_CtwDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    return DCP_CtwDecodeAlloc(input, output, outputLength, DCP_DefaultAllocator());
}
