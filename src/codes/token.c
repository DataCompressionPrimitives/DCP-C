#include "dcp/codes/token.h"

#include "internal/ctxarith.h"

#include <float.h>

#define DCP_TOKEN_ALPHABET_MAX 256U
#define DCP_TOKEN_TOTAL 4096U

typedef struct DCP_TokenTable
{
    dcpU32 cumulative[DCP_TOKEN_ALPHABET_MAX];
    dcpU32 frequencies[DCP_TOKEN_ALPHABET_MAX];
} DCP_TokenTable;

DCP_Status DCP_TokenArithmeticHintValidate(const DCP_TokenArithmeticHint *hint)
{
    if (hint == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->alphabetSize < 1U || hint->alphabetSize > DCP_TOKEN_ALPHABET_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->distribution == DCP_NULL || hint->distribution->probability == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_OK;
}

static DCP_Status dcpTokenBuildTable(const DCP_TokenArithmeticHint *hint, dcpU64 position,
                                     DCP_TokenTable *table)
{
    double probabilities[DCP_TOKEN_ALPHABET_MAX];
    double probability;
    double sum;
    double scaledValue;
    dcpU32 alphabetSize;
    dcpU32 token;
    dcpU32 index;
    dcpU32 largest;
    dcpU32 frequency;
    dcpU32 total;
    dcpU32 running;

    alphabetSize = hint->alphabetSize;
    sum = 0.0;
    for (token = 0; token < alphabetSize; token++)
    {
        probability =
            hint->distribution->probability(hint->distribution->userData, position, token);
        if (probability != probability || probability > DBL_MAX || probability < -DBL_MAX ||
            probability < 0.0)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        probabilities[token] = probability;
        sum += probability;
    }
    if (!(sum > 0.0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    total = 0;
    for (token = 0; token < alphabetSize; token++)
    {
        table->frequencies[token] = 0;
        if (probabilities[token] > 0.0)
        {
            scaledValue = probabilities[token] / sum * (double)DCP_TOKEN_TOTAL;
            if (scaledValue >= 4294967295.0)
            {
                frequency = 4294967295U;
            }
            else
            {
                frequency = (dcpU32)(scaledValue + 0.5);
            }
            if (frequency < 1U)
            {
                frequency = 1U;
            }
            table->frequencies[token] = frequency;
            total += frequency;
        }
    }
    while (total > DCP_TOKEN_TOTAL)
    {
        largest = 0;
        for (index = 1; index < alphabetSize; index++)
        {
            if (table->frequencies[index] > table->frequencies[largest])
            {
                largest = index;
            }
        }
        if (table->frequencies[largest] <= 1U)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        table->frequencies[largest]--;
        total--;
    }
    while (total < DCP_TOKEN_TOTAL)
    {
        largest = 0;
        for (index = 1; index < alphabetSize; index++)
        {
            if (table->frequencies[index] > table->frequencies[largest])
            {
                largest = index;
            }
        }
        if (table->frequencies[largest] == 0U)
        {
            table->frequencies[largest] = 1U;
        }
        else
        {
            table->frequencies[largest]++;
        }
        total++;
    }
    running = 0;
    for (token = 0; token < alphabetSize; token++)
    {
        table->cumulative[token] = running;
        running += table->frequencies[token];
    }
    return DCP_OK;
}

DCP_Status DCP_TokenArithmeticEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                     const DCP_TokenArithmeticHint *hint)
{
    DCP_TokenTable table;
    DCP_CtxArithEncoder encoder;
    dcpU64 position;
    dcpU32 token;
    dcpU8 byte;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_TokenArithmeticHintValidate(hint);
    if (status != DCP_OK)
    {
        return status;
    }
    if (hint->tokenCount == 0)
    {
        return DCP_OK;
    }
    encoder.output = output;
    encoder.low = 0;
    encoder.high = DCP_CTX_ARITH_MASK;
    encoder.pendingBits = 0;
    for (position = 0; position < hint->tokenCount; position++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            return status;
        }
        token = (dcpU32)byte;
        if (token >= hint->alphabetSize)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        status = dcpTokenBuildTable(hint, position, &table);
        if (status != DCP_OK)
        {
            return status;
        }
        if (table.frequencies[token] == 0U)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        status =
            dcpCtxArithEncode(&encoder, (dcpU64)table.cumulative[token],
                              (dcpU64)table.cumulative[token] + (dcpU64)table.frequencies[token],
                              (dcpU64)DCP_TOKEN_TOTAL);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    status = dcpCtxArithFinish(&encoder);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteBits64(output, 32, 0);
}

DCP_Status DCP_TokenArithmeticDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                     const DCP_TokenArithmeticHint *hint)
{
    DCP_TokenTable table;
    DCP_CtxArithDecoder decoder;
    dcpU64 position;
    dcpU64 value;
    dcpU32 token;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_TokenArithmeticHintValidate(hint);
    if (status != DCP_OK)
    {
        return status;
    }
    if (hint->tokenCount == 0)
    {
        return DCP_OK;
    }
    status = dcpCtxArithDecoderInit(&decoder, input);
    if (status != DCP_OK)
    {
        return status;
    }
    for (position = 0; position < hint->tokenCount; position++)
    {
        status = dcpTokenBuildTable(hint, position, &table);
        if (status != DCP_OK)
        {
            return status;
        }
        if (!dcpCtxArithDecoderValue(&decoder, (dcpU64)DCP_TOKEN_TOTAL, &value) ||
            value >= (dcpU64)DCP_TOKEN_TOTAL)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        token = 0;
        while (token < hint->alphabetSize - 1U &&
               value >= (dcpU64)table.cumulative[token] + (dcpU64)table.frequencies[token])
        {
            token++;
        }
        if (table.frequencies[token] == 0U)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = dcpCtxArithDecoderUpdate(&decoder, (dcpU64)table.cumulative[token],
                                          (dcpU64)table.cumulative[token] +
                                              (dcpU64)table.frequencies[token],
                                          (dcpU64)DCP_TOKEN_TOTAL);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)token);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
