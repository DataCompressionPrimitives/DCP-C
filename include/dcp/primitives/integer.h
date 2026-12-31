#ifndef DCP_PRIMITIVES_INTEGER_H
#define DCP_PRIMITIVES_INTEGER_H

#include "../dcp_types.h"
#include "../dcp_status.h"
#include "../io/bit_input.h"
#include "../io/bit_output.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_IntegerRead(DCP_BitInput *input, dcpU32 sizeInBits, dcpI64 *value);
DCP_Status DCP_IntegerWrite(DCP_BitOutput *output, dcpU32 sizeInBits, dcpI64 value);

DCP_END_EXTERN_C

#endif
