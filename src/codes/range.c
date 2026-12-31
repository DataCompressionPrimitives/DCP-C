#include "dcp/codes/range.h"

#define DCP_RANGE_MODEL_SYMBOLS 256U
#define DCP_RANGE_RESCALE_THRESHOLD 32768U
#define DCP_RANGE_TOP (((dcpU64)1) << 24)
#define DCP_RANGE_BOT (((dcpU64)1) << 16)
#define DCP_RANGE_MASK ((((dcpU64)1) << 32) - 1)

typedef struct DCP_RangeModel
{
    dcpU32 frequencies[DCP_RANGE_MODEL_SYMBOLS];
    dcpU32 total;
} DCP_RangeModel;

static void dcpRangeModelInit(DCP_RangeModel *model)
{
    dcpU32 symbol;

    for (symbol = 0; symbol < DCP_RANGE_MODEL_SYMBOLS; symbol++)
    {
        model->frequencies[symbol] = 1;
    }
    model->total = DCP_RANGE_MODEL_SYMBOLS;
}

static dcpU32 dcpRangeModelCumulative(const DCP_RangeModel *model, dcpU32 symbol)
{
    dcpU32 cumulative;
    dcpU32 index;

    cumulative = 0;
    for (index = 0; index < symbol; index++)
    {
        cumulative += model->frequencies[index];
    }
    return cumulative;
}

static dcpBool dcpRangeModelSymbolForValue(const DCP_RangeModel *model, dcpU64 value,
                                           dcpU32 *symbol)
{
    dcpU64 cumulative;
    dcpU64 next;
    dcpU32 index;

    cumulative = 0;
    for (index = 0; index < DCP_RANGE_MODEL_SYMBOLS; index++)
    {
        next = cumulative + (dcpU64)model->frequencies[index];
        if (value < next)
        {
            *symbol = index;
            return DCP_TRUE;
        }
        cumulative = next;
    }
    return DCP_FALSE;
}

static void dcpRangeModelUpdate(DCP_RangeModel *model, dcpU32 symbol)
{
    dcpU32 index;

    model->frequencies[symbol]++;
    model->total++;
    if (model->total >= DCP_RANGE_RESCALE_THRESHOLD)
    {
        model->total = 0;
        for (index = 0; index < DCP_RANGE_MODEL_SYMBOLS; index++)
        {
            model->frequencies[index] = (model->frequencies[index] + 1U) >> 1;
            model->total += model->frequencies[index];
        }
    }
}

DCP_Status DCP_RangeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    DCP_RangeModel model;
    dcpSize index;
    dcpU64 low;
    dcpU64 range;
    dcpU64 symbolLow;
    dcpU64 symbolHigh;
    dcpU64 shiftedRange;
    dcpU64 topBits;
    dcpU8 byte;
    dcpU32 symbol;
    dcpU32 flushIndex;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    dcpRangeModelInit(&model);
    low = 0;
    range = DCP_RANGE_MASK;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            return status;
        }
        symbol = (dcpU32)byte;
        symbolLow = (dcpU64)dcpRangeModelCumulative(&model, symbol);
        symbolHigh = symbolLow + (dcpU64)model.frequencies[symbol];
        range /= (dcpU64)model.total;
        low = (low + symbolLow * range) & DCP_RANGE_MASK;
        range = (range * (symbolHigh - symbolLow)) & DCP_RANGE_MASK;
        for (;;)
        {
            shiftedRange = (low + range) & DCP_RANGE_MASK;
            topBits = (low ^ shiftedRange) & DCP_RANGE_MASK;
            if (topBits < DCP_RANGE_TOP)
            {
            }
            else if (range < DCP_RANGE_BOT)
            {
                range = (((dcpU64)0) - low) & (DCP_RANGE_BOT - 1);
            }
            else
            {
                break;
            }
            status = DCP_BitOutputWriteByte(output, (dcpU8)((low >> 24) & 0xFFU));
            if (status != DCP_OK)
            {
                return status;
            }
            range = (range << 8) & DCP_RANGE_MASK;
            low = (low << 8) & DCP_RANGE_MASK;
        }
        dcpRangeModelUpdate(&model, symbol);
    }
    for (flushIndex = 0; flushIndex < 4; flushIndex++)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)((low >> 24) & 0xFFU));
        if (status != DCP_OK)
        {
            return status;
        }
        low = (low << 8) & DCP_RANGE_MASK;
    }
    for (flushIndex = 0; flushIndex < 4; flushIndex++)
    {
        status = DCP_BitOutputWriteByte(output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_RangeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    DCP_RangeModel model;
    dcpSize index;
    dcpU64 low;
    dcpU64 range;
    dcpU64 code;
    dcpU64 offset;
    dcpU64 value;
    dcpU64 symbolLow;
    dcpU64 symbolHigh;
    dcpU64 shiftedRange;
    dcpU64 topBits;
    dcpU8 byte;
    dcpU32 symbol;
    dcpU32 byteIter;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    dcpRangeModelInit(&model);
    code = 0;
    for (byteIter = 0; byteIter < 4; byteIter++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            return status;
        }
        code = ((code << 8) | (dcpU64)byte) & DCP_RANGE_MASK;
    }
    low = 0;
    range = DCP_RANGE_MASK;
    for (index = 0; index < outputLength; index++)
    {
        range /= (dcpU64)model.total;
        offset = (code - low) & DCP_RANGE_MASK;
        value = offset / range;
        if (value >= (dcpU64)model.total || !dcpRangeModelSymbolForValue(&model, value, &symbol))
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        symbolLow = (dcpU64)dcpRangeModelCumulative(&model, symbol);
        symbolHigh = symbolLow + (dcpU64)model.frequencies[symbol];
        low = (low + symbolLow * range) & DCP_RANGE_MASK;
        range = (range * (symbolHigh - symbolLow)) & DCP_RANGE_MASK;
        for (;;)
        {
            shiftedRange = (low + range) & DCP_RANGE_MASK;
            topBits = (low ^ shiftedRange) & DCP_RANGE_MASK;
            if (topBits < DCP_RANGE_TOP)
            {
            }
            else if (range < DCP_RANGE_BOT)
            {
                range = (((dcpU64)0) - low) & (DCP_RANGE_BOT - 1);
            }
            else
            {
                break;
            }
            status = DCP_BitInputReadByte(input, &byte);
            if (status != DCP_OK)
            {
                return status;
            }
            code = ((code << 8) | (dcpU64)byte) & DCP_RANGE_MASK;
            range = (range << 8) & DCP_RANGE_MASK;
            low = (low << 8) & DCP_RANGE_MASK;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        dcpRangeModelUpdate(&model, symbol);
    }
    return DCP_OK;
}
