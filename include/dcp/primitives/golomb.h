#ifndef DCP_PRIMITIVES_GOLOMB_H
#define DCP_PRIMITIVES_GOLOMB_H

#include "../dcp_types.h"
#include "../dcp_status.h"
#include "../io/bit_input.h"
#include "../io/bit_output.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_GolombIntegerRead(DCP_BitInput *input, dcpU64 parameter, dcpU64 *value);
DCP_Status DCP_GolombIntegerWrite(DCP_BitOutput *output, dcpU64 parameter, dcpU64 value);
DCP_Status DCP_GolombIntegerSize(dcpU64 value, dcpU64 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
