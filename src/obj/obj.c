#include "dcp/obj/obj.h"

#include "dcp/obj/text.h"
#include "dcp/prim/unsigned.h"
#include "dcp/prim/boolean.h"
#include "dcp/prim/integer.h"
#include "dcp/prim/decimal.h"

#include <string.h>

static const DCP_Allocator *dcpObjectSelectAllocator(const DCP_Allocator *requested)
{
    const DCP_Allocator *choice;

    choice = requested;
    if (choice == DCP_NULL)
    {
        choice = DCP_DefaultAllocator();
    }
    if (choice == DCP_NULL || choice->allocate == DCP_NULL || choice->deallocate == DCP_NULL)
    {
        return DCP_NULL;
    }
    return choice;
}

static DCP_Status dcpObjectWriteTag(DCP_BitOutput *output, dcpU32 tag)
{
    return DCP_UnsignedIntegerWrite(output, 8, (dcpU64)tag);
}

static DCP_Status dcpObjectWriteText(DCP_BitOutput *output, const char *data, dcpSize length)
{
    dcpSize normalizedLength;
    dcpSize written;
    dcpU8 *buffer;
    DCP_Status status;

    if (length > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (data == DCP_NULL && length != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    normalizedLength = 0;
    status =
        DCP_TextEncodeUtf8(data == DCP_NULL ? "" : data, length, DCP_NULL, 0, &normalizedLength);
    if (status != DCP_ERROR_BUFFER_TOO_SMALL)
    {
        return status;
    }
    if (normalizedLength > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)normalizedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    if (normalizedLength == 0)
    {
        return DCP_OK;
    }
    if (normalizedLength == length)
    {
        return DCP_BitOutputWriteBytes(output, (const dcpU8 *)data, length);
    }
    buffer = (dcpU8 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), normalizedLength);
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    written = 0;
    status = DCP_TextEncodeUtf8(data, length, buffer, normalizedLength, &written);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, buffer, written);
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), buffer);
    return status;
}

static DCP_Status dcpObjectReadText(DCP_BitInput *input, const DCP_Allocator *allocator,
                                    char **outData, dcpSize *outLength)
{
    static const dcpU8 empty = 0;
    dcpU64 lengthValue;
    dcpSize length;
    dcpU8 *raw;
    dcpSize required;
    dcpSize written;
    char *text;
    DCP_Status status;

    status = DCP_UnsignedIntegerRead(input, 32, &lengthValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (lengthValue > (dcpU64)0x7FFFFFFF)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    length = (dcpSize)lengthValue;
    raw = DCP_NULL;
    if (length != 0)
    {
        raw = (dcpU8 *)DCP_AllocatorAllocate(allocator, length);
        if (raw == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        status = DCP_BitInputReadBytes(input, raw, length);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, raw);
            return status;
        }
    }
    required = 0;
    status = DCP_TextDecodeUtf8(raw == DCP_NULL ? &empty : raw, length, DCP_NULL, 0, &required);
    if (status != DCP_ERROR_BUFFER_TOO_SMALL)
    {
        if (raw != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, raw);
        }
        return status;
    }
    if (required == (dcpSize)-1)
    {
        if (raw != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, raw);
        }
        return DCP_ERROR_OVERFLOW;
    }
    text = (char *)DCP_AllocatorAllocate(allocator, required + 1);
    if (text == DCP_NULL)
    {
        if (raw != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, raw);
        }
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    written = 0;
    status =
        DCP_TextDecodeUtf8(raw == DCP_NULL ? &empty : raw, length, text, required + 1, &written);
    if (raw != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, raw);
    }
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, text);
        return status;
    }
    *outData = text;
    *outLength = written;
    return DCP_OK;
}

void DCP_ObjectValueInit(DCP_ObjectValue *value)
{
    if (value == DCP_NULL)
    {
        return;
    }
    value->type = DCP_OBJECT_NULL;
    value->ownsData = DCP_FALSE;
    memset(&value->value, 0, sizeof(value->value));
}

void DCP_ObjectValueDestroy(DCP_ObjectValue *value, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;

    if (value == DCP_NULL)
    {
        return;
    }
    if (value->ownsData != 0)
    {
        selected = dcpObjectSelectAllocator(allocator);
        if (selected != DCP_NULL)
        {
            if (value->type == DCP_OBJECT_STRING && value->value.text.data != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, (void *)value->value.text.data);
            }
            else if (value->type == DCP_OBJECT_BYTES && value->value.bytes.data != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, (void *)value->value.bytes.data);
            }
        }
    }
    DCP_ObjectValueInit(value);
}

DCP_Status DCP_ObjectSerDeWrite(DCP_BitOutput *output, const DCP_ObjectValue *value)
{
    dcpI64 longValue;
    dcpU64 magnitude;
    DCP_Decimal decimal;
    DCP_Status status;

    if (output == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    switch (value->type)
    {
    case DCP_OBJECT_NULL:
        return dcpObjectWriteTag(output, 0);
    case DCP_OBJECT_BOOLEAN:
        status = dcpObjectWriteTag(output, 1);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_BooleanWrite(output, value->value.booleanValue);
    case DCP_OBJECT_INTEGER:
        status = dcpObjectWriteTag(output, 2);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_IntegerWrite(output, 33, (dcpI64)value->value.integerValue);
    case DCP_OBJECT_LONG:
        status = dcpObjectWriteTag(output, 3);
        if (status != DCP_OK)
        {
            return status;
        }
        longValue = value->value.longValue;
        if (longValue < 0)
        {
            magnitude = (dcpU64)(-(longValue + 1)) + (dcpU64)1;
        }
        else
        {
            magnitude = (dcpU64)longValue;
        }
        status = DCP_BitOutputWriteBit(output, longValue < 0 ? (dcpU8)1 : (dcpU8)0);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_BitOutputWriteBits64(output, 64, magnitude);
    case DCP_OBJECT_DOUBLE:
        status = dcpObjectWriteTag(output, 4);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_DecimalInitFromDouble(&decimal, value->value.doubleValue);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_DecimalWrite(output, &decimal);
    case DCP_OBJECT_STRING:
        status = dcpObjectWriteTag(output, 5);
        if (status != DCP_OK)
        {
            return status;
        }
        return dcpObjectWriteText(output, value->value.text.data, value->value.text.length);
    case DCP_OBJECT_BYTES:
        if (value->value.bytes.length > (dcpSize)0x7FFFFFFF)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (value->value.bytes.data == DCP_NULL && value->value.bytes.length != 0)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        status = dcpObjectWriteTag(output, 6);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)value->value.bytes.length);
        if (status != DCP_OK)
        {
            return status;
        }
        if (value->value.bytes.length == 0)
        {
            return DCP_OK;
        }
        return DCP_BitOutputWriteBytes(output, value->value.bytes.data, value->value.bytes.length);
    default:
        return DCP_ERROR_INVALID_ARGUMENT;
    }
}

DCP_Status DCP_ObjectSerDeRead(DCP_BitInput *input, const DCP_Allocator *allocator,
                               DCP_ObjectValue *out)
{
    const DCP_Allocator *selected;
    dcpU64 tagValue;
    dcpU64 numberValue;
    dcpU64 magnitude;
    dcpU64 lengthValue;
    dcpSize length;
    dcpU8 signBit;
    dcpU8 tag;
    dcpU8 *bytes;
    dcpI64 integerValue;
    dcpU64 raw;
    dcpU32 low;
    dcpI64 wrapped;
    double doubleValue;
    char *text;
    dcpSize textLength;
    DCP_Decimal decimal;
    DCP_Status status;

    if (input == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_ObjectValueInit(out);
    selected = dcpObjectSelectAllocator(allocator);
    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_UnsignedIntegerRead(input, 8, &tagValue);
    if (status != DCP_OK)
    {
        return status;
    }
    tag = (dcpU8)tagValue;
    switch (tag)
    {
    case 0:
        out->type = DCP_OBJECT_NULL;
        return DCP_OK;
    case 1:
        status = DCP_BooleanRead(input, &out->value.booleanValue);
        if (status != DCP_OK)
        {
            return status;
        }
        out->type = DCP_OBJECT_BOOLEAN;
        return DCP_OK;
    case 2:
        status = DCP_IntegerRead(input, 33, &integerValue);
        if (status != DCP_OK)
        {
            return status;
        }
        raw = (dcpU64)integerValue;
        low = (dcpU32)(raw & ((((dcpU64)1) << 32) - 1));
        if (low >= (dcpU32)0x80000000U)
        {
            wrapped = (dcpI64)low - ((dcpI64)1 << 32);
        }
        else
        {
            wrapped = (dcpI64)low;
        }
        out->type = DCP_OBJECT_INTEGER;
        out->value.integerValue = (dcpI32)wrapped;
        return DCP_OK;
    case 3:
        status = DCP_BitInputReadBit(input, &signBit);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadBits64(input, 64, &magnitude);
        if (status != DCP_OK)
        {
            return status;
        }
        if (signBit == 0)
        {
            if (magnitude > (dcpU64)DCP_I64_MAX)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            numberValue = magnitude;
        }
        else if (magnitude == 0)
        {
            numberValue = 0;
        }
        else if (magnitude == ((dcpU64)DCP_I64_MAX + (dcpU64)1))
        {
            out->type = DCP_OBJECT_LONG;
            out->value.longValue = DCP_I64_MIN;
            return DCP_OK;
        }
        else if (magnitude > ((dcpU64)DCP_I64_MAX + (dcpU64)1))
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        else
        {
            out->type = DCP_OBJECT_LONG;
            out->value.longValue = -(dcpI64)magnitude;
            return DCP_OK;
        }
        out->type = DCP_OBJECT_LONG;
        out->value.longValue = (dcpI64)numberValue;
        return DCP_OK;
    case 4:
        status = DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &decimal);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_DecimalToDouble(&decimal, &doubleValue);
        if (status != DCP_OK)
        {
            return status;
        }
        out->type = DCP_OBJECT_DOUBLE;
        out->value.doubleValue = doubleValue;
        return DCP_OK;
    case 5:
        text = DCP_NULL;
        textLength = 0;
        status = dcpObjectReadText(input, selected, &text, &textLength);
        if (status != DCP_OK)
        {
            return status;
        }
        out->type = DCP_OBJECT_STRING;
        out->ownsData = DCP_TRUE;
        out->value.text.data = text;
        out->value.text.length = textLength;
        return DCP_OK;
    case 6:
        status = DCP_UnsignedIntegerRead(input, 32, &lengthValue);
        if (status != DCP_OK)
        {
            return status;
        }
        if (lengthValue > (dcpU64)0x7FFFFFFF)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        length = (dcpSize)lengthValue;
        bytes = DCP_NULL;
        if (length != 0)
        {
            bytes = (dcpU8 *)DCP_AllocatorAllocate(selected, length);
            if (bytes == DCP_NULL)
            {
                return DCP_ERROR_OUT_OF_MEMORY;
            }
            status = DCP_BitInputReadBytes(input, bytes, length);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(selected, bytes);
                return status;
            }
        }
        out->type = DCP_OBJECT_BYTES;
        out->ownsData = bytes != DCP_NULL ? DCP_TRUE : DCP_FALSE;
        out->value.bytes.data = bytes;
        out->value.bytes.length = length;
        return DCP_OK;
    default:
        return DCP_ERROR_MALFORMED_INPUT;
    }
}
