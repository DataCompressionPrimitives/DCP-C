#include <dcp/dcp.h>

#include "exstream.h"

#include <stdio.h>
#include <string.h>

typedef struct DNA_Symbol
{
    DCP_Symbol symbol;
    dcpI32 key;
    char base;
} DNA_Symbol;

static DNA_Symbol dnaA = {{0, 0}, 0, 'A'};
static DNA_Symbol dnaC = {{0, 0}, 1, 'C'};
static DNA_Symbol dnaG = {{0, 0}, 2, 'G'};
static DNA_Symbol dnaT = {{0, 0}, 3, 'T'};

static DNA_Symbol *dnaSymbols[4] = {&dnaA, &dnaC, &dnaG, &dnaT};

const DNA_Symbol *DNA_SymbolFromBase(char base)
{
    switch (base)
    {
    case 'A':
        return &dnaA;
    case 'C':
        return &dnaC;
    case 'G':
        return &dnaG;
    case 'T':
        return &dnaT;
    default:
        return DCP_NULL;
    }
}

const DNA_Symbol *DNA_SymbolFromKey(dcpI32 key)
{
    if (key < 0 || key > 3)
    {
        return DCP_NULL;
    }
    return dnaSymbols[key];
}

const DNA_Symbol *DNA_SymbolFromIndex(dcpI32 index)
{
    return DNA_SymbolFromKey(index);
}

dcpSize DNA_AlphabetSize(void)
{
    return 4U;
}

const DNA_Symbol *DNA_SymbolAt(dcpSize index)
{
    if (index >= 4U)
    {
        return DCP_NULL;
    }
    return dnaSymbols[index];
}

char DNA_SymbolBase(const DNA_Symbol *symbol)
{
    return symbol == DCP_NULL ? '\0' : symbol->base;
}

dcpI32 DNA_SymbolKeyValue(const DNA_Symbol *symbol)
{
    return symbol == DCP_NULL ? -1 : symbol->key;
}

dcpI32 DNA_SymbolIndexValue(const DNA_Symbol *symbol)
{
    return symbol == DCP_NULL ? 0 : DCP_SymbolIndexValue(&symbol->symbol);
}

DCP_Status DNA_SymbolWrite(DCP_BitOutput *output, const DNA_Symbol *symbol)
{
    if (output == DCP_NULL || symbol == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_UnsignedIntegerWrite(output, 2U, (dcpU64)symbol->key);
}

DCP_Status DNA_SymbolRead(DCP_BitInput *input, const DNA_Symbol **symbol)
{
    dcpU64 value;
    DCP_Status status;

    if (input == DCP_NULL || symbol == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_UnsignedIntegerRead(input, 2U, &value);
    if (status != DCP_OK)
    {
        return status;
    }
    *symbol = DNA_SymbolFromKey((dcpI32)value);
    return *symbol == DCP_NULL ? DCP_ERROR_MALFORMED_INPUT : DCP_OK;
}

static DCP_Status dnaSymbolKey(void *userData, const DCP_Symbol *symbol, dcpI32 *key)
{
    const DNA_Symbol *dna;

    (void)userData;
    if (symbol == DCP_NULL || key == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dna = (const DNA_Symbol *)symbol;
    *key = dna->key;
    return DCP_OK;
}

static const char dnaFragment[] =
    "CTCAAAAGTCTAGAGCCACCGTCCAGGGAGCAGGTAGCTGCTGGGCTCCGGGGACACTTTGCGTTCGGGC"
    "TGGGAGCGTGCTTTCCACGACGGTGACACGCTTCCCTGGATTGGCAGCCAGACTGCCTTCCGGGTCACTG"
    "CCATGGAGGAGCCGCAGTCAGATCCTAGCGTCGAGCCCCCTCTGAGTCAGGAAACATTTTCAGACCTATG"
    "GAAACTACTTCCTGAAAACAACGTTCTGTCCCCCTTGCCGTCCCAAGCAATGGATGATTTGATGCTGTCC"
    "CCGGACGATATTGAACAATGGTTCACTGAAGACCCAGGTCCAGATGAAGCTCCCAGAATGCCAGAGGCTG"
    "CTCCCCCCGTGGCCCCTGCACCAGCAGCTCCTACACCGGCGGCCCCTGCACCAGCCCCCTCCTGGCCCCT"
    "GTCATCTTCTGTCCCTTCCCAGAAAACCTACCAGGGCAGCTACGGTTTCCGTCTGGGCTTCTTGCATTCT"
    "GGGACAGCCA";

static DCP_Status dnaEncode(EX_Buffer *out, const char *dna)
{
    const DCP_Symbol **symbols;
    dcpSize length;
    dcpSize index;
    const DNA_Symbol *symbol;
    DCP_BitOutput *output;
    DCP_Status status;

    (void)out;
    length = (dcpSize)strlen(dna);
    symbols = DCP_NULL;
    output = DCP_NULL;
    if (length != 0)
    {
        symbols = (const DCP_Symbol **)DCP_AllocatorAllocate(DCP_DefaultAllocator(),
                                                             length * sizeof(const DCP_Symbol *));
        if (symbols == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    status = DCP_OK;
    for (index = 0; index < length; index++)
    {
        symbol = DNA_SymbolFromBase(dna[index]);
        if (symbol == DCP_NULL)
        {
            status = DCP_ERROR_INVALID_ARGUMENT;
            break;
        }
        symbols[index] = &symbol->symbol;
    }
    if (status == DCP_OK)
    {
        status = DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator());
    }
    if (status == DCP_OK)
    {
        status = DCP_SymbolSequenceWriteWithKey(output, symbols, length, dnaSymbolKey, DCP_NULL);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        out->length = DCP_BitOutputSize(output);
        out->data = DCP_NULL;
        if (out->length != 0)
        {
            out->data = (dcpU8 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), out->length);
            if (out->data == DCP_NULL)
            {
                out->length = 0;
                status = DCP_ERROR_OUT_OF_MEMORY;
            }
            else
            {
                memcpy(out->data, DCP_BitOutputData(output), out->length);
            }
        }
    }
    if (output != DCP_NULL)
    {
        DCP_DestroyBitOutput(output);
    }
    if (symbols != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), symbols);
    }
    return status;
}

static DCP_Status dnaDecode(char **outText, const dcpU8 *encoded, dcpSize encodedLength,
                            dcpSize *outLength)
{
    DCP_BitInput *input;
    DCP_SymbolSequence *sequence;
    dcpSize count;
    dcpSize index;
    dcpI32 key;
    char *text;
    const DNA_Symbol *symbol;
    DCP_Status status;

    if (outText == DCP_NULL || encoded == DCP_NULL || outLength == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outText = DCP_NULL;
    *outLength = 0;
    input = DCP_NULL;
    sequence = DCP_NULL;
    text = DCP_NULL;
    status = DCP_CreateByteArrayBitInput(&input, encoded, encodedLength);
    if (status == DCP_OK)
    {
        status = DCP_SymbolSequenceRead(&sequence, DCP_DefaultAllocator(), input);
    }
    if (status == DCP_OK)
    {
        status = DCP_SymbolSequenceCount(sequence, &count);
    }
    if (status == DCP_OK)
    {
        text = (char *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), count + 1U);
        if (text == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    for (index = 0; status == DCP_OK && index < count; index++)
    {
        status = DCP_SymbolSequenceKeyAt(sequence, index, &key);
        if (status == DCP_OK)
        {
            symbol = DNA_SymbolFromKey(key);
            if (symbol == DCP_NULL)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            else
            {
                text[index] = symbol->base;
            }
        }
    }
    if (status == DCP_OK)
    {
        text[count] = '\0';
        *outText = text;
        *outLength = count;
    }
    else if (text != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), text);
    }
    if (sequence != DCP_NULL)
    {
        DCP_SymbolSequenceDestroy(sequence);
    }
    if (input != DCP_NULL)
    {
        DCP_DestroyBitInput(input);
    }
    return status;
}

int main(void)
{
    EX_Buffer encoded;
    char *decoded;
    dcpSize decodedLength;
    dcpSize fragmentLength;
    DCP_Status status;
    int roundtrip;

    fragmentLength = (dcpSize)strlen(dnaFragment);
    encoded.data = DCP_NULL;
    encoded.length = 0;
    decoded = DCP_NULL;
    decodedLength = 0;
    status = dnaEncode(&encoded, dnaFragment);
    if (status == DCP_OK)
    {
        status = dnaDecode(&decoded, encoded.data, encoded.length, &decodedLength);
    }
    roundtrip = 0;
    if (status == DCP_OK && decodedLength == fragmentLength && strcmp(decoded, dnaFragment) == 0)
    {
        roundtrip = 1;
    }
    printf("DNA TP53 fragment: %lu bases -> %lu bytes (%.1f%% of raw bases), roundtrip=%s\n",
           (unsigned long)fragmentLength, (unsigned long)encoded.length,
           100.0 * (double)encoded.length / (double)fragmentLength, roundtrip ? "true" : "false");
    if (decoded != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
    }
    EX_BufferFree(&encoded);
    return status == DCP_OK && roundtrip ? 0 : 1;
}
