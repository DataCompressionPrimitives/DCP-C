#include "dcp/codes/cabac.h"

#include "internal/ctxarith.h"

#define DCP_CABAC_CONTEXT_COUNT 16U
#define DCP_CABAC_RESCALE_THRESHOLD 32768U

typedef struct DCP_CabacModel
{
    dcpU32 zeroCounts[DCP_CABAC_CONTEXT_COUNT];
    dcpU32 oneCounts[DCP_CABAC_CONTEXT_COUNT];
} DCP_CabacModel;

static void dcpCabacModelInit(DCP_CabacModel *model)
{
    dcpU32 context;

    for (context = 0; context < DCP_CABAC_CONTEXT_COUNT; context++)
    {
        model->zeroCounts[context] = 1;
        model->oneCounts[context] = 1;
    }
}

static void dcpCabacModelUpdate(DCP_CabacModel *model, dcpU32 context, dcpU32 bit)
{
    if (bit == 0)
    {
        model->zeroCounts[context]++;
    }
    else
    {
        model->oneCounts[context]++;
    }
    if (model->zeroCounts[context] + model->oneCounts[context] >= DCP_CABAC_RESCALE_THRESHOLD)
    {
        model->zeroCounts[context] = (model->zeroCounts[context] + 1U) >> 1;
        model->oneCounts[context] = (model->oneCounts[context] + 1U) >> 1;
    }
}

DCP_Status DCP_CabacEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    DCP_CabacModel model;
    DCP_CtxArithEncoder encoder;
    dcpU32 context;
    dcpU32 bit;
    dcpU32 zeroCount;
    dcpU32 total;
    dcpU32 previousBit;
    dcpI32 bitIndex;
    dcpU8 byte;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    dcpCabacModelInit(&model);
    encoder.output = output;
    encoder.low = 0;
    encoder.high = DCP_CTX_ARITH_MASK;
    encoder.pendingBits = 0;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            return status;
        }
        previousBit = 0;
        for (bitIndex = 7; bitIndex >= 0; bitIndex--)
        {
            bit = ((dcpU32)byte >> (dcpU32)bitIndex) & 1U;
            context = ((dcpU32)bitIndex << 1) | previousBit;
            zeroCount = model.zeroCounts[context];
            total = zeroCount + model.oneCounts[context];
            if (bit == 0)
            {
                status = dcpCtxArithEncode(&encoder, 0, (dcpU64)zeroCount, (dcpU64)total);
            }
            else
            {
                status =
                    dcpCtxArithEncode(&encoder, (dcpU64)zeroCount, (dcpU64)total, (dcpU64)total);
            }
            if (status != DCP_OK)
            {
                return status;
            }
            dcpCabacModelUpdate(&model, context, bit);
            previousBit = bit;
        }
    }
    status = dcpCtxArithFinish(&encoder);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteBits64(output, 32, 0);
}

DCP_Status DCP_CabacDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    DCP_CabacModel model;
    DCP_CtxArithDecoder decoder;
    dcpU32 context;
    dcpU32 bit;
    dcpU32 zeroCount;
    dcpU32 total;
    dcpU32 previousBit;
    dcpU32 byteValue;
    dcpI32 bitIndex;
    dcpU64 symbolValue;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    dcpCabacModelInit(&model);
    status = dcpCtxArithDecoderInit(&decoder, input);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < outputLength; index++)
    {
        previousBit = 0;
        byteValue = 0;
        for (bitIndex = 7; bitIndex >= 0; bitIndex--)
        {
            context = ((dcpU32)bitIndex << 1) | previousBit;
            zeroCount = model.zeroCounts[context];
            total = zeroCount + model.oneCounts[context];
            if (!dcpCtxArithDecoderValue(&decoder, (dcpU64)total, &symbolValue) ||
                symbolValue >= (dcpU64)total)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            if (symbolValue < (dcpU64)zeroCount)
            {
                bit = 0;
                status = dcpCtxArithDecoderUpdate(&decoder, 0, (dcpU64)zeroCount, (dcpU64)total);
            }
            else
            {
                bit = 1;
                status = dcpCtxArithDecoderUpdate(&decoder, (dcpU64)zeroCount, (dcpU64)total,
                                                  (dcpU64)total);
            }
            if (status != DCP_OK)
            {
                return status;
            }
            dcpCabacModelUpdate(&model, context, bit);
            previousBit = bit;
            byteValue = (byteValue << 1) | bit;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)byteValue);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
