#ifndef DCP_PRIMITIVES_BOOLEAN_H
#define DCP_PRIMITIVES_BOOLEAN_H

#include "../dcp_types.h"
#include "../dcp_status.h"
#include "../io/bit_input.h"
#include "../io/bit_output.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_BooleanRead(DCP_BitInput *input, dcpBool *value);
DCP_Status DCP_BooleanWrite(DCP_BitOutput *output, dcpBool value);

DCP_END_EXTERN_C

#endif
