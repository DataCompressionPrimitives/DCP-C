#include "dcp/media/aprs91.h"

#define DCP_APRS_MINIMUM_CHAR 33
#define DCP_APRS_MAXIMUM_CHAR 123

DCP_Status DCP_AprsBase91Encode(dcpU64 value, dcpU32 digits, char *out, dcpSize outCapacity)
{
    dcpU64 maximum;
    dcpU64 remaining;
    dcpU32 index;
    dcpU32 base;

    base = (dcpU32)DCP_APRS_BASE91_BASE;
    if (out == DCP_NULL || digits < 1U || digits > 10U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outCapacity < (dcpSize)digits + 1U)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    maximum = 1;
    for (index = 0; index < digits; index++)
    {
        if (maximum > (dcpU64)DCP_I64_MAX / (dcpU64)base)
        {
            return DCP_ERROR_OVERFLOW;
        }
        maximum *= (dcpU64)base;
    }
    if (value >= maximum)
    {
        return DCP_ERROR_OVERFLOW;
    }
    remaining = value;
    for (index = digits; index > 0; index--)
    {
        out[index - 1U] = (char)(DCP_APRS_MINIMUM_CHAR + (int)(remaining % (dcpU64)base));
        remaining /= (dcpU64)base;
    }
    out[digits] = '\0';
    return DCP_OK;
}

DCP_Status DCP_AprsBase91Decode(const char *text, dcpSize length, dcpU64 *outValue)
{
    dcpU64 value;
    dcpU64 digit;
    dcpU64 base;
    dcpSize index;
    dcpU32 character;

    if (text == DCP_NULL || outValue == DCP_NULL || length == 0 || length > 10U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    base = (dcpU64)DCP_APRS_BASE91_BASE;
    value = 0;
    for (index = 0; index < length; index++)
    {
        character = (dcpU32)(unsigned char)text[index];
        if (character < (dcpU32)DCP_APRS_MINIMUM_CHAR || character > (dcpU32)DCP_APRS_MAXIMUM_CHAR)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        digit = (dcpU64)(character - (dcpU32)DCP_APRS_MINIMUM_CHAR);
        if (value > ((dcpU64)DCP_I64_MAX - digit) / base)
        {
            return DCP_ERROR_OVERFLOW;
        }
        value = value * base + digit;
    }
    *outValue = value;
    return DCP_OK;
}
