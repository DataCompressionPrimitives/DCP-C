#include "dcp/codes/ahuff.h"

#include "dcp/codes/canon.h"

#define DCP_AHUFF_SYMBOLS 256U

static void dcpAhuffInit(dcpI32 *symbols, dcpU64 *weights)
{
    dcpU32 symbol;

    for (symbol = 0; symbol < DCP_AHUFF_SYMBOLS; symbol++)
    {
        symbols[symbol] = (dcpI32)symbol;
        weights[symbol] = 1;
    }
}

DCP_Status DCP_AdaptiveHuffmanEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                     dcpSize inputLength)
{
    dcpI32 symbols[DCP_AHUFF_SYMBOLS];
    dcpU64 weights[DCP_AHUFF_SYMBOLS];
    DCP_CanonicalHuffmanTable table;
    dcpSize index;
    dcpU8 byte;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    dcpAhuffInit(symbols, weights);
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_CanonicalHuffmanBuild(symbols, weights, DCP_AHUFF_SYMBOLS,
                                           DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS, &table);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_CanonicalHuffmanWriteSymbol(&table, output, (dcpI32)byte);
        if (status != DCP_OK)
        {
            return status;
        }
        weights[byte]++;
    }
    return DCP_OK;
}

DCP_Status DCP_AdaptiveHuffmanDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                     dcpSize outputLength)
{
    dcpI32 symbols[DCP_AHUFF_SYMBOLS];
    dcpU64 weights[DCP_AHUFF_SYMBOLS];
    DCP_CanonicalHuffmanTable table;
    dcpSize index;
    dcpI32 symbol;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    dcpAhuffInit(symbols, weights);
    for (index = 0; index < outputLength; index++)
    {
        status = DCP_CanonicalHuffmanBuild(symbols, weights, DCP_AHUFF_SYMBOLS,
                                           DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS, &table);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_CanonicalHuffmanReadSymbol(&table, input, &symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        if (symbol < 0 || symbol > 255)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        weights[symbol]++;
    }
    return DCP_OK;
}
