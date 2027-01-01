#include "dcp/codes/smaz.h"

#define DCP_SMAZ_MAX_LENGTH ((dcpU64)2147483647)

static const char *const dcpSmazEntries[] = {
    "the ",     "and ",      "ing",    "ion",  "tion",   " that",  " of",   " to", " in",
    " a",       " is",       " for",   " on",  " with",  " as",    " by",   " at", "this",
    "be",       "or",        "an",     "er",   "in",     "re",     "on",    "at",  "en",
    "nd",       "ti",        "es",     "te",   "al",     "ar",     "st",    "it",  "le",
    "is",       "ou",        "it",     "he",   "se",     "ha",     "as",    "to",  "of",
    "th",       "e ",        "s ",     "d ",   "n ",     "r ",     "t ",    "y ",  "data",
    "compress", "primitive", "string", "code", "common", "shared", "header"};

static dcpSize dcpSmazDictionaryCount(void)
{
    return (dcpSize)(sizeof(dcpSmazEntries) / sizeof(dcpSmazEntries[0]));
}

static dcpSize dcpSmazEntryLength(const char *entry)
{
    dcpSize length;

    length = 0;
    while (entry[length] != '\0')
    {
        length++;
    }
    return length;
}

static dcpBool dcpSmazMatches(const dcpU8 *input, dcpSize inputLength, dcpSize position,
                              const char *entry)
{
    dcpSize entryLength;
    dcpSize index;

    entryLength = dcpSmazEntryLength(entry);
    if (position > inputLength || entryLength > inputLength - position)
    {
        return DCP_FALSE;
    }
    for (index = 0; index < entryLength; index++)
    {
        if (input[position + index] != (dcpU8)entry[index])
        {
            return DCP_FALSE;
        }
    }
    return DCP_TRUE;
}

DCP_Status DCP_SmazEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                               const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU8 *source;
    dcpSize position;
    dcpSize runStart;
    dcpSize runLength;
    dcpSize entryLength;
    dcpSize code;
    dcpSize bestLength;
    dcpI32 bestCode;
    dcpBool dictionaryHit;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_SMAZ_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected == DCP_NULL || selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    source = (dcpU8 *)DCP_AllocatorAllocate(selected, inputLength);
    if (source == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBytes(input, source, inputLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, source);
        return status;
    }
    position = 0;
    status = DCP_OK;
    while (position < inputLength && status == DCP_OK)
    {
        bestCode = -1;
        bestLength = 0;
        for (code = 0; code < dcpSmazDictionaryCount(); code++)
        {
            entryLength = dcpSmazEntryLength(dcpSmazEntries[code]);
            if (entryLength > bestLength &&
                dcpSmazMatches(source, inputLength, position, dcpSmazEntries[code]))
            {
                bestCode = (dcpI32)code;
                bestLength = entryLength;
            }
        }
        if (bestCode >= 0)
        {
            status = DCP_BitOutputWriteByte(output, (dcpU8)bestCode);
            if (status != DCP_OK)
            {
                break;
            }
            position += bestLength;
        }
        else
        {
            runStart = position;
            runLength = 0;
            while (position < inputLength && runLength < (dcpSize)DCP_SMAZ_MAX_LITERAL_RUN)
            {
                dictionaryHit = DCP_FALSE;
                for (code = 0; code < dcpSmazDictionaryCount(); code++)
                {
                    if (dcpSmazMatches(source, inputLength, position, dcpSmazEntries[code]))
                    {
                        dictionaryHit = DCP_TRUE;
                        break;
                    }
                }
                if (dictionaryHit)
                {
                    break;
                }
                position++;
                runLength++;
            }
            if (runLength == 0)
            {
                runLength = 1;
                position++;
            }
            status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_SMAZ_LITERAL_ESCAPE);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteByte(output, (dcpU8)runLength);
            }
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteBytes(output, source + runStart, runLength);
            }
        }
    }
    DCP_AllocatorDeallocate(selected, source);
    return status;
}

DCP_Status DCP_SmazEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    return DCP_SmazEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

DCP_Status DCP_SmazDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpU8 code;
    dcpU8 lengthByte;
    dcpU8 literal[255];
    dcpSize produced;
    dcpSize entryLength;
    dcpSize literalLength;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    produced = 0;
    while (produced < outputLength)
    {
        status = DCP_BitInputReadByte(input, &code);
        if (status != DCP_OK)
        {
            return status;
        }
        if ((dcpSize)code < dcpSmazDictionaryCount())
        {
            entryLength = dcpSmazEntryLength(dcpSmazEntries[code]);
            if (entryLength > outputLength - produced)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            status =
                DCP_BitOutputWriteBytes(output, (const dcpU8 *)dcpSmazEntries[code], entryLength);
            if (status != DCP_OK)
            {
                return status;
            }
            produced += entryLength;
        }
        else if ((dcpU32)code == DCP_SMAZ_LITERAL_ESCAPE)
        {
            status = DCP_BitInputReadByte(input, &lengthByte);
            if (status != DCP_OK)
            {
                return status;
            }
            literalLength = (dcpSize)lengthByte;
            if (literalLength > outputLength - produced)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            if (literalLength != 0)
            {
                status = DCP_BitInputReadBytes(input, literal, literalLength);
                if (status != DCP_OK)
                {
                    return status;
                }
                status = DCP_BitOutputWriteBytes(output, literal, literalLength);
                if (status != DCP_OK)
                {
                    return status;
                }
            }
            produced += literalLength;
        }
        else
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    return DCP_OK;
}

dcpSize DCP_SmazDictionarySize(void)
{
    return dcpSmazDictionaryCount();
}

DCP_Status DCP_SmazDictionaryEntry(dcpU32 code, const dcpU8 **bytes, dcpSize *length)
{
    if (bytes == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpSize)code >= dcpSmazDictionaryCount())
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *bytes = (const dcpU8 *)dcpSmazEntries[code];
    *length = dcpSmazEntryLength(dcpSmazEntries[code]);
    return DCP_OK;
}
