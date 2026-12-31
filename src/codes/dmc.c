#include "dcp/codes/dmc.h"

#include "internal/ctxarith.h"

#define DCP_DMC_CLONE_THRESHOLD 512U
#define DCP_DMC_MAXIMUM_STATES 65536U
#define DCP_DMC_INITIAL_CAPACITY 64U

typedef struct DCP_DmcState
{
    dcpU32 zeroCount;
    dcpU32 oneCount;
    dcpU32 nextZero;
    dcpU32 nextOne;
} DCP_DmcState;

typedef struct DCP_DmcModel
{
    const DCP_Allocator *allocator;
    DCP_DmcState *states;
    dcpU32 capacity;
    dcpU32 totalStates;
    dcpU32 currentState;
} DCP_DmcModel;

static DCP_Status dcpDmcModelInit(DCP_DmcModel *model, const DCP_Allocator *allocator)
{
    dcpSize bytes;

    model->allocator = allocator;
    model->states = DCP_NULL;
    model->capacity = 0;
    model->totalStates = 0;
    model->currentState = 0;
    if ((dcpSize)DCP_DMC_INITIAL_CAPACITY > ((dcpSize)-1) / sizeof(DCP_DmcState))
    {
        return DCP_ERROR_OVERFLOW;
    }
    bytes = (dcpSize)DCP_DMC_INITIAL_CAPACITY * sizeof(DCP_DmcState);
    model->states = (DCP_DmcState *)DCP_AllocatorAllocate(allocator, bytes);
    if (model->states == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    model->capacity = DCP_DMC_INITIAL_CAPACITY;
    model->totalStates = 1;
    model->currentState = 0;
    model->states[0].zeroCount = 1;
    model->states[0].oneCount = 1;
    model->states[0].nextZero = 0;
    model->states[0].nextOne = 0;
    return DCP_OK;
}

static void dcpDmcModelFree(DCP_DmcModel *model)
{
    if (model->states != DCP_NULL)
    {
        DCP_AllocatorDeallocate(model->allocator, model->states);
    }
    model->states = DCP_NULL;
    model->capacity = 0;
    model->totalStates = 0;
}

static DCP_Status dcpDmcModelEnsureCapacity(DCP_DmcModel *model)
{
    dcpU32 newCapacity;
    DCP_DmcState *next;
    dcpU32 index;

    if (model->totalStates < model->capacity)
    {
        return DCP_OK;
    }
    newCapacity = model->capacity * 2;
    if (newCapacity > DCP_DMC_MAXIMUM_STATES)
    {
        newCapacity = DCP_DMC_MAXIMUM_STATES;
    }
    next = (DCP_DmcState *)DCP_AllocatorAllocate(model->allocator,
                                                 (dcpSize)newCapacity * sizeof(DCP_DmcState));
    if (next == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < model->totalStates; index++)
    {
        next[index] = model->states[index];
    }
    DCP_AllocatorDeallocate(model->allocator, model->states);
    model->states = next;
    model->capacity = newCapacity;
    return DCP_OK;
}

static DCP_Status dcpDmcAfterBit(DCP_DmcModel *model, dcpU32 bit)
{
    dcpU32 previousState;
    dcpU32 nextStateIndex;
    dcpU32 cloneIndex;
    dcpU32 oldZero;
    dcpU32 oldOne;
    dcpU32 cloneZero;
    dcpU32 cloneOne;
    dcpU32 remainingZero;
    dcpU32 remainingOne;
    DCP_Status status;

    previousState = model->currentState;
    if (bit == 0)
    {
        model->states[previousState].zeroCount++;
    }
    else
    {
        model->states[previousState].oneCount++;
    }
    nextStateIndex =
        bit == 0 ? model->states[previousState].nextZero : model->states[previousState].nextOne;
    model->currentState = nextStateIndex;
    if (model->states[nextStateIndex].zeroCount + model->states[nextStateIndex].oneCount >=
        DCP_DMC_CLONE_THRESHOLD)
    {
        if (model->totalStates < DCP_DMC_MAXIMUM_STATES)
        {
            oldZero = model->states[nextStateIndex].zeroCount;
            oldOne = model->states[nextStateIndex].oneCount;
            cloneZero = oldZero / 2;
            if (cloneZero < 1U)
            {
                cloneZero = 1U;
            }
            cloneOne = oldOne / 2;
            if (cloneOne < 1U)
            {
                cloneOne = 1U;
            }
            status = dcpDmcModelEnsureCapacity(model);
            if (status != DCP_OK)
            {
                return status;
            }
            cloneIndex = model->totalStates;
            model->states[cloneIndex].zeroCount = cloneZero;
            model->states[cloneIndex].oneCount = cloneOne;
            model->states[cloneIndex].nextZero = model->states[nextStateIndex].nextZero;
            model->states[cloneIndex].nextOne = model->states[nextStateIndex].nextOne;
            remainingZero = oldZero - cloneZero;
            if (remainingZero < 1U)
            {
                remainingZero = 1U;
            }
            remainingOne = oldOne - cloneOne;
            if (remainingOne < 1U)
            {
                remainingOne = 1U;
            }
            model->states[nextStateIndex].zeroCount = remainingZero;
            model->states[nextStateIndex].oneCount = remainingOne;
            model->totalStates++;
            if (bit == 0)
            {
                model->states[previousState].nextZero = cloneIndex;
            }
            else
            {
                model->states[previousState].nextOne = cloneIndex;
            }
            model->currentState = cloneIndex;
        }
        else
        {
            model->states[nextStateIndex].zeroCount =
                (model->states[nextStateIndex].zeroCount + 1U) >> 1;
            model->states[nextStateIndex].oneCount =
                (model->states[nextStateIndex].oneCount + 1U) >> 1;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_DmcEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator)
{
    DCP_DmcModel model;
    DCP_CtxArithEncoder encoder;
    dcpU64 zeroCount;
    dcpU64 total;
    dcpU32 bit;
    dcpI32 bitIndex;
    dcpU8 byte;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    status = dcpDmcModelInit(&model, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    encoder.output = output;
    encoder.low = 0;
    encoder.high = DCP_CTX_ARITH_MASK;
    encoder.pendingBits = 0;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            dcpDmcModelFree(&model);
            return status;
        }
        for (bitIndex = 7; bitIndex >= 0; bitIndex--)
        {
            bit = ((dcpU32)byte >> (dcpU32)bitIndex) & 1U;
            zeroCount = (dcpU64)model.states[model.currentState].zeroCount;
            total = zeroCount + (dcpU64)model.states[model.currentState].oneCount;
            if (bit == 0)
            {
                status = dcpCtxArithEncode(&encoder, 0, zeroCount, total);
            }
            else
            {
                status = dcpCtxArithEncode(&encoder, zeroCount, total, total);
            }
            if (status != DCP_OK)
            {
                dcpDmcModelFree(&model);
                return status;
            }
            status = dcpDmcAfterBit(&model, bit);
            if (status != DCP_OK)
            {
                dcpDmcModelFree(&model);
                return status;
            }
        }
    }
    status = dcpCtxArithFinish(&encoder);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits64(output, 32, 0);
    }
    dcpDmcModelFree(&model);
    return status;
}

DCP_Status DCP_DmcEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    return DCP_DmcEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

DCP_Status DCP_DmcDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator)
{
    DCP_DmcModel model;
    DCP_CtxArithDecoder decoder;
    dcpU64 zeroCount;
    dcpU64 total;
    dcpU64 symbolValue;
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
    status = dcpDmcModelInit(&model, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpCtxArithDecoderInit(&decoder, input);
    if (status != DCP_OK)
    {
        dcpDmcModelFree(&model);
        return status;
    }
    for (index = 0; index < outputLength; index++)
    {
        byteValue = 0;
        for (bitIndex = 7; bitIndex >= 0; bitIndex--)
        {
            zeroCount = (dcpU64)model.states[model.currentState].zeroCount;
            total = zeroCount + (dcpU64)model.states[model.currentState].oneCount;
            if (!dcpCtxArithDecoderValue(&decoder, total, &symbolValue) || symbolValue >= total)
            {
                dcpDmcModelFree(&model);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            if (symbolValue < zeroCount)
            {
                bit = 0;
                status = dcpCtxArithDecoderUpdate(&decoder, 0, zeroCount, total);
            }
            else
            {
                bit = 1;
                status = dcpCtxArithDecoderUpdate(&decoder, zeroCount, total, total);
            }
            if (status != DCP_OK)
            {
                dcpDmcModelFree(&model);
                return status;
            }
            status = dcpDmcAfterBit(&model, bit);
            if (status != DCP_OK)
            {
                dcpDmcModelFree(&model);
                return status;
            }
            byteValue = (byteValue << 1) | bit;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)byteValue);
        if (status != DCP_OK)
        {
            dcpDmcModelFree(&model);
            return status;
        }
    }
    dcpDmcModelFree(&model);
    return DCP_OK;
}

DCP_Status DCP_DmcDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    return DCP_DmcDecodeAlloc(input, output, outputLength, DCP_DefaultAllocator());
}
