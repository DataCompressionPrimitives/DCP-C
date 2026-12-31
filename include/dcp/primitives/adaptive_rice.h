#ifndef DCP_PRIMITIVES_ADAPTIVE_RICE_H
#define DCP_PRIMITIVES_ADAPTIVE_RICE_H

#include "../dcp_types.h"
#include "../dcp_status.h"
#include "../io/bit_input.h"
#include "../io/bit_output.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_AdaptiveRiceIntegerRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value,
                                       dcpU32 *nextParameter);
DCP_Status DCP_AdaptiveRiceIntegerWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value,
                                        dcpU32 *nextParameter);
DCP_Status DCP_AdaptiveRiceIntegerSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
