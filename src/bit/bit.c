#include "dcp/bit/bit.h"

DCP_Bit DCP_BitFromBool(dcpBool value)
{
    DCP_Bit bit;
    bit.value = value != DCP_FALSE ? 1 : 0;
    return bit;
}

DCP_Bit DCP_BitFromInt(dcpI64 value)
{
    return DCP_BitFromBool(value != 0 ? DCP_TRUE : DCP_FALSE);
}

DCP_Status DCP_BitFromChar(char value, DCP_Bit *out)
{
    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value == '0')
    {
        *out = DCP_BitFromInt(0);
        return DCP_OK;
    }
    if (value == '1')
    {
        *out = DCP_BitFromInt(1);
        return DCP_OK;
    }
    return DCP_ERROR_INVALID_ARGUMENT;
}

DCP_Bit DCP_BitFromString(const char *value)
{
    if (value != DCP_NULL && value[0] == '1' && value[1] == '\0')
    {
        return DCP_BitFromInt(1);
    }
    return DCP_BitFromInt(0);
}

dcpBool DCP_BitValue(DCP_Bit bit)
{
    return bit.value != 0 ? DCP_TRUE : DCP_FALSE;
}

dcpI64 DCP_BitIntValue(DCP_Bit bit)
{
    return bit.value != 0 ? 1 : 0;
}

char DCP_BitCharValue(DCP_Bit bit)
{
    return bit.value != 0 ? '1' : '0';
}
