/*!
 * @file dcp/bit/bit.h
 * @brief Single-bit value operations and bit helper functions.
 * @ingroup dcp_bit
 */

#ifndef DCP_BIT_BIT_H
#define DCP_BIT_BIT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_Bit
{
    dcpU8 value;
} DCP_Bit;

DCP_Bit DCP_BitFromBool(dcpBool value);
DCP_Bit DCP_BitFromInt(dcpI64 value);
DCP_Status DCP_BitFromChar(char value, DCP_Bit *out);
DCP_Bit DCP_BitFromString(const char *value);
dcpBool DCP_BitValue(DCP_Bit bit);
dcpI64 DCP_BitIntValue(DCP_Bit bit);
char DCP_BitCharValue(DCP_Bit bit);

DCP_END_EXTERN_C

#endif
