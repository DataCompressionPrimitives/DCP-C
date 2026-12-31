#include "dcp/obj/text.h"

static dcpSize dcpTextCodePointLength(dcpU32 codePoint)
{
    if (codePoint < 0x80U)
    {
        return 1;
    }
    if (codePoint < 0x800U)
    {
        return 2;
    }
    if (codePoint < 0x10000U)
    {
        return 3;
    }
    return 4;
}

static void dcpTextEncodeCodePoint(dcpU32 codePoint, dcpU8 *output, dcpSize *position)
{
    dcpSize index;

    index = *position;
    if (codePoint < 0x80U)
    {
        output[index] = (dcpU8)codePoint;
        index++;
    }
    else if (codePoint < 0x800U)
    {
        output[index] = (dcpU8)(0xC0U | (codePoint >> 6));
        output[index + 1] = (dcpU8)(0x80U | (codePoint & 0x3FU));
        index += 2;
    }
    else if (codePoint < 0x10000U)
    {
        output[index] = (dcpU8)(0xE0U | (codePoint >> 12));
        output[index + 1] = (dcpU8)(0x80U | ((codePoint >> 6) & 0x3FU));
        output[index + 2] = (dcpU8)(0x80U | (codePoint & 0x3FU));
        index += 3;
    }
    else
    {
        output[index] = (dcpU8)(0xF0U | (codePoint >> 18));
        output[index + 1] = (dcpU8)(0x80U | ((codePoint >> 12) & 0x3FU));
        output[index + 2] = (dcpU8)(0x80U | ((codePoint >> 6) & 0x3FU));
        output[index + 3] = (dcpU8)(0x80U | (codePoint & 0x3FU));
        index += 4;
    }
    *position = index;
}

static dcpSize dcpTextNextCodePoint(const dcpU8 *input, dcpSize length, dcpSize index,
                                    dcpU32 *codePoint)
{
    dcpU32 first;
    dcpU32 second;
    dcpU32 third;
    dcpU32 fourth;
    dcpU32 value;

    first = (dcpU32)input[index];
    if (first < 0x80U)
    {
        *codePoint = first;
        return index + 1;
    }
    if (first >= 0xC2U && first <= 0xDFU && index + 1 < length)
    {
        second = (dcpU32)input[index + 1];
        if ((second & 0xC0U) == 0x80U)
        {
            *codePoint = ((first & 0x1FU) << 6) | (second & 0x3FU);
            return index + 2;
        }
    }
    else if (first >= 0xE0U && first <= 0xEFU && index + 2 < length)
    {
        second = (dcpU32)input[index + 1];
        third = (dcpU32)input[index + 2];
        if ((second & 0xC0U) == 0x80U && (third & 0xC0U) == 0x80U)
        {
            value = ((first & 0x0FU) << 12) | ((second & 0x3FU) << 6) | (third & 0x3FU);
            if (value >= 0x800U && !(value >= 0xD800U && value <= 0xDFFFU))
            {
                *codePoint = value;
                return index + 3;
            }
        }
    }
    else if (first >= 0xF0U && first <= 0xF4U && index + 3 < length)
    {
        second = (dcpU32)input[index + 1];
        third = (dcpU32)input[index + 2];
        fourth = (dcpU32)input[index + 3];
        if ((second & 0xC0U) == 0x80U && (third & 0xC0U) == 0x80U && (fourth & 0xC0U) == 0x80U)
        {
            value = ((first & 0x07U) << 18) | ((second & 0x3FU) << 12) | ((third & 0x3FU) << 6) |
                    (fourth & 0x3FU);
            if (value >= 0x10000U && value <= 0x10FFFFU)
            {
                *codePoint = value;
                return index + 4;
            }
        }
    }
    *codePoint = 0xFFFDU;
    return index + 1;
}

static DCP_Status dcpTextNormalize(const dcpU8 *input, dcpSize inputLength, dcpU8 *output,
                                   dcpSize capacity, dcpSize *outLength, dcpBool terminate)
{
    dcpSize index;
    dcpSize position;
    dcpSize required;
    dcpSize extra;
    dcpSize step;
    dcpU32 codePoint;

    if (input == DCP_NULL || outLength == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    required = 0;
    index = 0;
    while (index < inputLength)
    {
        step = dcpTextNextCodePoint(input, inputLength, index, &codePoint);
        index = step;
        extra = dcpTextCodePointLength(codePoint);
        if (required > ((dcpSize)-1) - extra)
        {
            return DCP_ERROR_OVERFLOW;
        }
        required += extra;
    }
    *outLength = required;
    if (terminate != 0)
    {
        if (required == (dcpSize)-1)
        {
            return DCP_ERROR_OVERFLOW;
        }
        extra = required + 1;
    }
    else
    {
        extra = required;
    }
    if (output == DCP_NULL || capacity < extra)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    position = 0;
    index = 0;
    while (index < inputLength)
    {
        step = dcpTextNextCodePoint(input, inputLength, index, &codePoint);
        index = step;
        dcpTextEncodeCodePoint(codePoint, output, &position);
    }
    if (terminate != 0)
    {
        output[position] = (dcpU8)0;
    }
    return DCP_OK;
}

DCP_Status DCP_TextEncodeUtf8(const char *text, dcpSize textLength, dcpU8 *buffer, dcpSize capacity,
                              dcpSize *length)
{
    if (text == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpTextNormalize((const dcpU8 *)text, textLength, buffer, capacity, length, DCP_FALSE);
}

DCP_Status DCP_TextDecodeUtf8(const dcpU8 *bytes, dcpSize length, char *buffer, dcpSize capacity,
                              dcpSize *outLength)
{
    if (bytes == DCP_NULL || outLength == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpTextNormalize(bytes, length, (dcpU8 *)buffer, capacity, outLength, DCP_TRUE);
}
