#ifndef DCP_PRIMITIVES_EXPONENTIAL_GOLOMB_H
#define DCP_PRIMITIVES_EXPONENTIAL_GOLOMB_H

#include "../dcp_types.h"
#include "../dcp_status.h"
#include "../io/bit_input.h"
#include "../io/bit_output.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_ExponentialGolombIntegerRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value);
DCP_Status DCP_ExponentialGolombIntegerWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value);
DCP_Status DCP_ExponentialGolombIntegerSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
