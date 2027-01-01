#include "dcp/codes/morse.h"

#define DCP_MORSE_DOT 1u
#define DCP_MORSE_DASH 2u
#define DCP_MORSE_WORD_SPACE 3u
#define DCP_MORSE_END 0u

typedef struct DcpMorseEntry
{
    dcpU8 character;
    const char *code;
} DcpMorseEntry;

static const DcpMorseEntry dcpMorseEntries[] = {
    {'A', ".-"},     {'B', "-..."},   {'C', "-.-."},    {'D', "-.."},    {'E', "."},
    {'F', "..-."},   {'G', "--."},    {'H', "...."},    {'I', ".."},     {'J', ".---"},
    {'K', "-.-"},    {'L', ".-.."},   {'M', "--"},      {'N', "-."},     {'O', "---"},
    {'P', ".--."},   {'Q', "--.-"},   {'R', ".-."},     {'S', "..."},    {'T', "-"},
    {'U', "..-"},    {'V', "...-"},   {'W', ".--"},     {'X', "-..-"},   {'Y', "-.--"},
    {'Z', "--.."},   {'0', "-----"},  {'1', ".----"},   {'2', "..---"},  {'3', "...--"},
    {'4', "....-"},  {'5', "....."},  {'6', "-...."},   {'7', "--..."},  {'8', "---.."},
    {'9', "----."},  {'.', ".-.-.-"}, {',', "--..--"},  {'?', "..--.."}, {'\'', ".----."},
    {'!', "-.-.--"}, {'/', "-..-."},  {'(', "-.--."},   {')', "-.--.-"}, {'&', ".-..."},
    {':', "---..."}, {';', "-.-.-."}, {'=', "-...-"},   {'+', ".-.-."},  {'-', "-....-"},
    {'_', "..--.-"}, {'"', ".-..-."}, {'$', "...-..-"}, {'@', ".--.-."}};

static dcpSize dcpMorseEntryCount(void)
{
    return (dcpSize)(sizeof(dcpMorseEntries) / sizeof(dcpMorseEntries[0]));
}

static const char *dcpMorseLookup(dcpU8 character)
{
    dcpSize index;

    for (index = 0; index < dcpMorseEntryCount(); index++)
    {
        if (dcpMorseEntries[index].character == character)
        {
            return dcpMorseEntries[index].code;
        }
    }
    return DCP_NULL;
}

static dcpSize dcpMorseCodeLength(const char *code)
{
    dcpSize length;

    length = 0;
    while (code[length] != '\0')
    {
        length++;
    }
    return length;
}

static dcpBool dcpMorseDecodeLookup(const char *buffer, dcpSize length, dcpU8 *character)
{
    dcpSize entryIndex;
    dcpSize codeLength;
    dcpSize codeIndex;
    const char *code;
    dcpBool same;

    for (entryIndex = 0; entryIndex < dcpMorseEntryCount(); entryIndex++)
    {
        code = dcpMorseEntries[entryIndex].code;
        codeLength = dcpMorseCodeLength(code);
        if (codeLength != length)
        {
            continue;
        }
        same = DCP_TRUE;
        for (codeIndex = 0; codeIndex < length; codeIndex++)
        {
            if (code[codeIndex] != buffer[codeIndex])
            {
                same = DCP_FALSE;
                break;
            }
        }
        if (same)
        {
            *character = dcpMorseEntries[entryIndex].character;
            return DCP_TRUE;
        }
    }
    return DCP_FALSE;
}

static DCP_Status dcpMorseWriteToken(DCP_BitOutput *output, dcpU32 token)
{
    return DCP_BitOutputWriteBits(output, 2u, token);
}

DCP_Status DCP_MorseEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    dcpSize index;
    dcpSize codeIndex;
    dcpU8 character;
    const char *code;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &character);
        if (status != DCP_OK)
        {
            return status;
        }
        if (character == (dcpU8)' ')
        {
            status = dcpMorseWriteToken(output, DCP_MORSE_WORD_SPACE);
            if (status != DCP_OK)
            {
                return status;
            }
            continue;
        }
        code = dcpMorseLookup(character);
        if (code == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        for (codeIndex = 0; code[codeIndex] != '\0'; codeIndex++)
        {
            status =
                dcpMorseWriteToken(output, code[codeIndex] == '.' ? DCP_MORSE_DOT : DCP_MORSE_DASH);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        status = dcpMorseWriteToken(output, DCP_MORSE_END);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_MorseDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    char current[32];
    dcpSize currentLength;
    dcpSize produced;
    dcpU32 token;
    dcpU8 character;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    currentLength = 0;
    produced = 0;
    while (produced < outputLength)
    {
        status = DCP_BitInputReadBits(input, 2u, &token);
        if (status != DCP_OK)
        {
            return status;
        }
        if (token == DCP_MORSE_DOT)
        {
            if (currentLength >= (dcpSize)sizeof(current))
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            current[currentLength] = '.';
            currentLength++;
        }
        else if (token == DCP_MORSE_DASH)
        {
            if (currentLength >= (dcpSize)sizeof(current))
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            current[currentLength] = '-';
            currentLength++;
        }
        else if (token == DCP_MORSE_END)
        {
            if (currentLength == 0)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            if (!dcpMorseDecodeLookup(current, currentLength, &character))
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            status = DCP_BitOutputWriteByte(output, character);
            if (status != DCP_OK)
            {
                return status;
            }
            currentLength = 0;
            produced++;
        }
        else if (token == DCP_MORSE_WORD_SPACE)
        {
            if (currentLength != 0)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            status = DCP_BitOutputWriteByte(output, (dcpU8)' ');
            if (status != DCP_OK)
            {
                return status;
            }
            produced++;
        }
        else
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    return DCP_OK;
}
