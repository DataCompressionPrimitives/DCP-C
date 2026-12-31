#ifndef DCP_INTERNAL_CTX_ARITH_H
#define DCP_INTERNAL_CTX_ARITH_H

#include "dcp/types.h"
#include "dcp/status.h"
#include "dcp/io/bitin.h"
#include "dcp/io/bitout.h"

#define DCP_CTX_ARITH_MASK ((((dcpU64)1) << 32) - 1)
#define DCP_CTX_ARITH_HALF (((dcpU64)1) << 31)
#define DCP_CTX_ARITH_QUARTER (((dcpU64)1) << 30)
#define DCP_CTX_ARITH_THREE_QUARTERS (DCP_CTX_ARITH_QUARTER * 3)

typedef struct DCP_CtxArithEncoder
{
    DCP_BitOutput *output;
    dcpU64 low;
    dcpU64 high;
    dcpU32 pendingBits;
} DCP_CtxArithEncoder;

typedef struct DCP_CtxArithDecoder
{
    DCP_BitInput *input;
    dcpU64 low;
    dcpU64 high;
    dcpU64 code;
} DCP_CtxArithDecoder;

static DCP_Status dcpCtxArithOutputPending(DCP_CtxArithEncoder *encoder, dcpU8 bit)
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

static DCP_Status dcpCtxArithEncode(DCP_CtxArithEncoder *encoder, dcpU64 symbolLow,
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
        if (encoder->high < DCP_CTX_ARITH_HALF)
        {
            status = DCP_BitOutputWriteBit(encoder->output, 0);
            if (status != DCP_OK)
            {
                return status;
            }
            status = dcpCtxArithOutputPending(encoder, 1);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        else if (encoder->low >= DCP_CTX_ARITH_HALF)
        {
            status = DCP_BitOutputWriteBit(encoder->output, 1);
            if (status != DCP_OK)
            {
                return status;
            }
            status = dcpCtxArithOutputPending(encoder, 0);
            if (status != DCP_OK)
            {
                return status;
            }
            encoder->low -= DCP_CTX_ARITH_HALF;
            encoder->high -= DCP_CTX_ARITH_HALF;
        }
        else if (encoder->low >= DCP_CTX_ARITH_QUARTER &&
                 encoder->high < DCP_CTX_ARITH_THREE_QUARTERS)
        {
            encoder->pendingBits++;
            encoder->low -= DCP_CTX_ARITH_QUARTER;
            encoder->high -= DCP_CTX_ARITH_QUARTER;
        }
        else
        {
            break;
        }
        encoder->low = (encoder->low << 1) & DCP_CTX_ARITH_MASK;
        encoder->high = ((encoder->high << 1) | 1) & DCP_CTX_ARITH_MASK;
    }
    return DCP_OK;
}

static DCP_Status dcpCtxArithFinish(DCP_CtxArithEncoder *encoder)
{
    DCP_Status status;

    encoder->pendingBits++;
    if (encoder->low < DCP_CTX_ARITH_QUARTER)
    {
        status = DCP_BitOutputWriteBit(encoder->output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
        return dcpCtxArithOutputPending(encoder, 1);
    }
    status = DCP_BitOutputWriteBit(encoder->output, 1);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpCtxArithOutputPending(encoder, 0);
}

static DCP_Status dcpCtxArithDecoderInit(DCP_CtxArithDecoder *decoder, DCP_BitInput *input)
{
    dcpU32 bitIndex;
    dcpU8 bit;
    DCP_Status status;

    decoder->input = input;
    decoder->low = 0;
    decoder->high = DCP_CTX_ARITH_MASK;
    decoder->code = 0;
    for (bitIndex = 0; bitIndex < 32; bitIndex++)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        decoder->code = ((decoder->code << 1) | (dcpU64)bit) & DCP_CTX_ARITH_MASK;
    }
    return DCP_OK;
}

static dcpBool dcpCtxArithDecoderValue(const DCP_CtxArithDecoder *decoder, dcpU64 total,
                                       dcpU64 *value)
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

static DCP_Status dcpCtxArithDecoderUpdate(DCP_CtxArithDecoder *decoder, dcpU64 symbolLow,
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
        if (decoder->high < DCP_CTX_ARITH_HALF)
        {
        }
        else if (decoder->low >= DCP_CTX_ARITH_HALF)
        {
            decoder->low -= DCP_CTX_ARITH_HALF;
            decoder->high -= DCP_CTX_ARITH_HALF;
            decoder->code -= DCP_CTX_ARITH_HALF;
        }
        else if (decoder->low >= DCP_CTX_ARITH_QUARTER &&
                 decoder->high < DCP_CTX_ARITH_THREE_QUARTERS)
        {
            decoder->low -= DCP_CTX_ARITH_QUARTER;
            decoder->high -= DCP_CTX_ARITH_QUARTER;
            decoder->code -= DCP_CTX_ARITH_QUARTER;
        }
        else
        {
            break;
        }
        decoder->low = (decoder->low << 1) & DCP_CTX_ARITH_MASK;
        decoder->high = ((decoder->high << 1) | 1) & DCP_CTX_ARITH_MASK;
        status = DCP_BitInputReadBit(decoder->input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        decoder->code = ((decoder->code << 1) | (dcpU64)bit) & DCP_CTX_ARITH_MASK;
    }
    return DCP_OK;
}

#endif
