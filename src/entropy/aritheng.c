#include "dcp/entropy/aritheng.h"

#define DCP_ARITH_MASK ((dcpU64)0xFFFFFFFFUL)
#define DCP_ARITH_HALF ((dcpU64)0x80000000UL)
#define DCP_ARITH_QUARTER ((dcpU64)0x40000000UL)
#define DCP_ARITH_THREE_QUARTERS ((dcpU64)0xC0000000UL)

struct DCP_ArithmeticEncoder
{
    const DCP_Allocator *allocator;
    DCP_BitOutput *output;
    dcpU64 low;
    dcpU64 high;
    dcpU32 pendingBits;
};

struct DCP_ArithmeticDecoder
{
    const DCP_Allocator *allocator;
    DCP_BitInput *input;
    dcpU64 low;
    dcpU64 high;
    dcpU64 code;
};

static DCP_Status dcpArithmeticOutputBit(DCP_BitOutput *output, dcpBool value)
{
    return DCP_BitOutputWriteBit(output, value != DCP_FALSE ? (dcpU8)1 : (dcpU8)0);
}

static DCP_Status dcpArithmeticOutputPending(DCP_ArithmeticEncoder *encoder, dcpBool value)
{
    DCP_Status status;
    while (encoder->pendingBits > 0)
    {
        status = dcpArithmeticOutputBit(encoder->output, value);
        if (status != DCP_OK)
        {
            return status;
        }
        encoder->pendingBits--;
    }
    return DCP_OK;
}

DCP_Status DCP_ArithmeticEncoderCreate(DCP_ArithmeticEncoder **out, DCP_BitOutput *output,
                                       const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_ArithmeticEncoder *encoder;
    if (out == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    encoder =
        (DCP_ArithmeticEncoder *)DCP_AllocatorAllocate(selected, sizeof(DCP_ArithmeticEncoder));
    if (encoder == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    encoder->allocator = selected;
    encoder->output = output;
    encoder->low = 0;
    encoder->high = DCP_ARITH_MASK;
    encoder->pendingBits = 0;
    *out = encoder;
    return DCP_OK;
}

void DCP_ArithmeticEncoderDestroy(DCP_ArithmeticEncoder *encoder)
{
    if (encoder != DCP_NULL)
    {
        DCP_AllocatorDeallocate(encoder->allocator, encoder);
    }
}

DCP_Status DCP_ArithmeticEncoderEncode(DCP_ArithmeticEncoder *encoder, dcpU64 symbolLow,
                                       dcpU64 symbolHigh, dcpU64 total)
{
    dcpU64 range;
    dcpU64 newLow;
    dcpU64 newHigh;
    DCP_Status status;
    if (encoder == DCP_NULL || total == 0 || symbolHigh <= symbolLow || symbolHigh > total)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    range = encoder->high - encoder->low + 1U;
    newLow = encoder->low + (range * symbolLow) / total;
    newHigh = encoder->low + (range * symbolHigh) / total - 1U;
    encoder->low = newLow & DCP_ARITH_MASK;
    encoder->high = newHigh & DCP_ARITH_MASK;
    for (;;)
    {
        if (encoder->high < DCP_ARITH_HALF)
        {
            status = dcpArithmeticOutputBit(encoder->output, DCP_FALSE);
            if (status != DCP_OK)
            {
                return status;
            }
            status = dcpArithmeticOutputPending(encoder, DCP_TRUE);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        else if (encoder->low >= DCP_ARITH_HALF)
        {
            status = dcpArithmeticOutputBit(encoder->output, DCP_TRUE);
            if (status != DCP_OK)
            {
                return status;
            }
            status = dcpArithmeticOutputPending(encoder, DCP_FALSE);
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
        encoder->high = ((encoder->high << 1) | 1U) & DCP_ARITH_MASK;
    }
    return DCP_OK;
}

DCP_Status DCP_ArithmeticEncoderFinish(DCP_ArithmeticEncoder *encoder)
{
    DCP_Status status;
    if (encoder == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    encoder->pendingBits++;
    if (encoder->low < DCP_ARITH_QUARTER)
    {
        status = dcpArithmeticOutputBit(encoder->output, DCP_FALSE);
        if (status != DCP_OK)
        {
            return status;
        }
        return dcpArithmeticOutputPending(encoder, DCP_TRUE);
    }
    status = dcpArithmeticOutputBit(encoder->output, DCP_TRUE);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpArithmeticOutputPending(encoder, DCP_FALSE);
}

DCP_Status DCP_ArithmeticDecoderCreate(DCP_ArithmeticDecoder **out, DCP_BitInput *input,
                                       const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_ArithmeticDecoder *decoder;
    dcpU8 bit;
    dcpU32 index;
    DCP_Status status;
    if (out == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    decoder =
        (DCP_ArithmeticDecoder *)DCP_AllocatorAllocate(selected, sizeof(DCP_ArithmeticDecoder));
    if (decoder == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    decoder->allocator = selected;
    decoder->input = input;
    decoder->low = 0;
    decoder->high = DCP_ARITH_MASK;
    decoder->code = 0;
    for (index = 0; index < 32U; index++)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, decoder);
            return status;
        }
        decoder->code = ((decoder->code << 1) | (dcpU64)bit) & DCP_ARITH_MASK;
    }
    *out = decoder;
    return DCP_OK;
}

void DCP_ArithmeticDecoderDestroy(DCP_ArithmeticDecoder *decoder)
{
    if (decoder != DCP_NULL)
    {
        DCP_AllocatorDeallocate(decoder->allocator, decoder);
    }
}

DCP_Status DCP_ArithmeticDecoderValue(const DCP_ArithmeticDecoder *decoder, dcpU64 total,
                                      dcpU64 *value)
{
    dcpU64 range;
    if (decoder == DCP_NULL || value == DCP_NULL || total == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    range = decoder->high - decoder->low + 1U;
    *value = (((decoder->code - decoder->low + 1U) * total) - 1U) / range;
    return DCP_OK;
}

DCP_Status DCP_ArithmeticDecoderUpdate(DCP_ArithmeticDecoder *decoder, dcpU64 symbolLow,
                                       dcpU64 symbolHigh, dcpU64 total)
{
    dcpU64 range;
    dcpU64 newLow;
    dcpU64 newHigh;
    dcpU8 bit;
    DCP_Status status;
    if (decoder == DCP_NULL || total == 0 || symbolHigh <= symbolLow || symbolHigh > total)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    range = decoder->high - decoder->low + 1U;
    newLow = decoder->low + (range * symbolLow) / total;
    newHigh = decoder->low + (range * symbolHigh) / total - 1U;
    decoder->low = newLow & DCP_ARITH_MASK;
    decoder->high = newHigh & DCP_ARITH_MASK;
    for (;;)
    {
        if (decoder->high < DCP_ARITH_HALF)
        {
            /* no offset adjustment */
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
        decoder->high = ((decoder->high << 1) | 1U) & DCP_ARITH_MASK;
        status = DCP_BitInputReadBit(decoder->input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        decoder->code = ((decoder->code << 1) | (dcpU64)bit) & DCP_ARITH_MASK;
    }
    return DCP_OK;
}
