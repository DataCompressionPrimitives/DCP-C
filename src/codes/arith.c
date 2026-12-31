#include "dcp/codes/arith.h"

#define DCP_ARITH_MODEL_SYMBOLS 256U
#define DCP_ARITH_RESCALE_THRESHOLD 32768U
#define DCP_ARITH_MASK ((((dcpU64)1) << 32) - 1)
#define DCP_ARITH_HALF (((dcpU64)1) << 31)
#define DCP_ARITH_QUARTER (((dcpU64)1) << 30)
#define DCP_ARITH_THREE_QUARTERS (DCP_ARITH_QUARTER * 3)

typedef struct DCP_ArithModel
{
    dcpU32 frequencies[DCP_ARITH_MODEL_SYMBOLS];
    dcpU32 total;
} DCP_ArithModel;

typedef struct DCP_ArithEncoder
{
    DCP_BitOutput *output;
    dcpU64 low;
    dcpU64 high;
    dcpU32 pendingBits;
} DCP_ArithEncoder;

typedef struct DCP_ArithDecoder
{
    DCP_BitInput *input;
    dcpU64 low;
    dcpU64 high;
    dcpU64 code;
} DCP_ArithDecoder;

static void dcpArithModelInit(DCP_ArithModel *model)
{
    dcpU32 symbol;

    for (symbol = 0; symbol < DCP_ARITH_MODEL_SYMBOLS; symbol++)
    {
        model->frequencies[symbol] = 1;
    }
    model->total = DCP_ARITH_MODEL_SYMBOLS;
}

static dcpU32 dcpArithModelCumulative(const DCP_ArithModel *model, dcpU32 symbol)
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

static dcpBool dcpArithModelSymbolForValue(const DCP_ArithModel *model, dcpU64 value,
                                           dcpU32 *symbol)
{
    dcpU64 cumulative;
    dcpU64 next;
    dcpU32 index;

    cumulative = 0;
    for (index = 0; index < DCP_ARITH_MODEL_SYMBOLS; index++)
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

static void dcpArithModelUpdate(DCP_ArithModel *model, dcpU32 symbol)
{
    dcpU32 index;

    model->frequencies[symbol]++;
    model->total++;
    if (model->total >= DCP_ARITH_RESCALE_THRESHOLD)
    {
        model->total = 0;
        for (index = 0; index < DCP_ARITH_MODEL_SYMBOLS; index++)
        {
            model->frequencies[index] = (model->frequencies[index] + 1U) >> 1;
            model->total += model->frequencies[index];
        }
    }
}

static DCP_Status dcpArithOutputPending(DCP_ArithEncoder *encoder, dcpU8 bit)
{
    dcpU32 pending;
    DCP_Status status;

    for (pending = 0; pending < encoder->pendingBits; pending++)
    {
        status = DCP_BitOutputWriteBit(encoder->output, bit);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    encoder->pendingBits = 0;
    return DCP_OK;
}

static DCP_Status dcpArithEncodeSymbol(DCP_ArithEncoder *encoder, dcpU64 symbolLow,
                                       dcpU64 symbolHigh, dcpU64 total)
{
    dcpU64 range;
    dcpU64 newLow;
    dcpU64 newHigh;
    DCP_Status status;

    range = encoder->high - encoder->low + 1;
    newLow = encoder->low + (range * symbolLow) / total;
    newHigh = encoder->low + (range * symbolHigh) / total - 1;
    encoder->low = newLow;
    encoder->high = newHigh;
    for (;;)
    {
        if (encoder->high < DCP_ARITH_HALF)
        {
            status = DCP_BitOutputWriteBit(encoder->output, 0);
            if (status != DCP_OK)
            {
                return status;
            }
            status = dcpArithOutputPending(encoder, 1);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        else if (encoder->low >= DCP_ARITH_HALF)
        {
            status = DCP_BitOutputWriteBit(encoder->output, 1);
            if (status != DCP_OK)
            {
                return status;
            }
            status = dcpArithOutputPending(encoder, 0);
            if (status != DCP_OK)
            {
                return status;
            }
            encoder->low -= DCP_ARITH_HALF;
            encoder->high -= DCP_ARITH_HALF;
        }
        else if (encoder->low >= DCP_ARITH_QUARTER && encoder->high < DCP_ARITH_THREE_QUARTERS)
        {
            encoder->pendingBits++;
            encoder->low -= DCP_ARITH_QUARTER;
            encoder->high -= DCP_ARITH_QUARTER;
        }
        else
        {
            break;
        }
        encoder->low = (encoder->low << 1) & DCP_ARITH_MASK;
        encoder->high = ((encoder->high << 1) | 1) & DCP_ARITH_MASK;
    }
    return DCP_OK;
}

static DCP_Status dcpArithFinish(DCP_ArithEncoder *encoder)
{
    DCP_Status status;

    encoder->pendingBits++;
    if (encoder->low < DCP_ARITH_QUARTER)
    {
        status = DCP_BitOutputWriteBit(encoder->output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
        return dcpArithOutputPending(encoder, 1);
    }
    status = DCP_BitOutputWriteBit(encoder->output, 1);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpArithOutputPending(encoder, 0);
}

static DCP_Status dcpArithDecoderInit(DCP_ArithDecoder *decoder, DCP_BitInput *input)
{
    dcpU32 bitIndex;
    dcpU8 bit;
    DCP_Status status;

    decoder->input = input;
    decoder->low = 0;
    decoder->high = DCP_ARITH_MASK;
    decoder->code = 0;
    for (bitIndex = 0; bitIndex < 32; bitIndex++)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        decoder->code = ((decoder->code << 1) | (dcpU64)bit) & DCP_ARITH_MASK;
    }
    return DCP_OK;
}

static dcpBool dcpArithDecoderValue(const DCP_ArithDecoder *decoder, dcpU64 total, dcpU64 *value)
{
    dcpU64 range;

    if (decoder->code < decoder->low)
    {
        return DCP_FALSE;
    }
    range = decoder->high - decoder->low + 1;
    *value = (((decoder->code - decoder->low + 1) * total) - 1) / range;
    return DCP_TRUE;
}

static DCP_Status dcpArithDecoderUpdate(DCP_ArithDecoder *decoder, dcpU64 symbolLow,
                                        dcpU64 symbolHigh, dcpU64 total)
{
    dcpU64 range;
    dcpU64 newLow;
    dcpU64 newHigh;
    dcpU8 bit;
    DCP_Status status;

    range = decoder->high - decoder->low + 1;
    newLow = decoder->low + (range * symbolLow) / total;
    newHigh = decoder->low + (range * symbolHigh) / total - 1;
    decoder->low = newLow;
    decoder->high = newHigh;
    for (;;)
    {
        if (decoder->high < DCP_ARITH_HALF)
        {
        }
        else if (decoder->low >= DCP_ARITH_HALF)
        {
            decoder->low -= DCP_ARITH_HALF;
            decoder->high -= DCP_ARITH_HALF;
            decoder->code -= DCP_ARITH_HALF;
        }
        else if (decoder->low >= DCP_ARITH_QUARTER && decoder->high < DCP_ARITH_THREE_QUARTERS)
        {
            decoder->low -= DCP_ARITH_QUARTER;
            decoder->high -= DCP_ARITH_QUARTER;
            decoder->code -= DCP_ARITH_QUARTER;
        }
        else
        {
            break;
        }
        decoder->low = (decoder->low << 1) & DCP_ARITH_MASK;
        decoder->high = ((decoder->high << 1) | 1) & DCP_ARITH_MASK;
        status = DCP_BitInputReadBit(decoder->input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        decoder->code = ((decoder->code << 1) | (dcpU64)bit) & DCP_ARITH_MASK;
    }
    return DCP_OK;
}

DCP_Status DCP_ArithmeticEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    DCP_ArithModel model;
    DCP_ArithEncoder encoder;
    dcpSize index;
    dcpU8 byte;
    dcpU32 symbol;
    dcpU32 symbolLow;
    dcpU32 symbolHigh;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    dcpArithModelInit(&model);
    encoder.output = output;
    encoder.low = 0;
    encoder.high = DCP_ARITH_MASK;
    encoder.pendingBits = 0;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            return status;
        }
        symbol = (dcpU32)byte;
        symbolLow = dcpArithModelCumulative(&model, symbol);
        symbolHigh = symbolLow + model.frequencies[symbol];
        status = dcpArithEncodeSymbol(&encoder, (dcpU64)symbolLow, (dcpU64)symbolHigh,
                                      (dcpU64)model.total);
        if (status != DCP_OK)
        {
            return status;
        }
        dcpArithModelUpdate(&model, symbol);
    }
    status = dcpArithFinish(&encoder);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteBits64(output, 32, 0);
}

DCP_Status DCP_ArithmeticDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    DCP_ArithModel model;
    DCP_ArithDecoder decoder;
    dcpSize index;
    dcpU64 value;
    dcpU32 symbol;
    dcpU32 symbolLow;
    dcpU32 symbolHigh;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    dcpArithModelInit(&model);
    status = dcpArithDecoderInit(&decoder, input);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < outputLength; index++)
    {
        if (!dcpArithDecoderValue(&decoder, (dcpU64)model.total, &value) ||
            value >= (dcpU64)model.total)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        if (!dcpArithModelSymbolForValue(&model, value, &symbol))
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        symbolLow = dcpArithModelCumulative(&model, symbol);
        symbolHigh = symbolLow + model.frequencies[symbol];
        status = dcpArithDecoderUpdate(&decoder, (dcpU64)symbolLow, (dcpU64)symbolHigh,
                                       (dcpU64)model.total);
        if (status != DCP_OK)
        {
            return status;
        }
        dcpArithModelUpdate(&model, symbol);
        status = DCP_BitOutputWriteByte(output, (dcpU8)symbol);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
