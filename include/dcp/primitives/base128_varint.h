#ifndef DCP_PRIMITIVES_BASE128_VARINT_H
#define DCP_PRIMITIVES_BASE128_VARINT_H

#include "../dcp_types.h"
#include "../dcp_status.h"
#include "../io/bit_input.h"
#include "../io/bit_output.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_Base128VarintWriteUnsigned(DCP_BitOutput *output, dcpU64 value);
DCP_Status DCP_Base128VarintReadUnsigned(DCP_BitInput *input, dcpU64 *value);
DCP_Status DCP_Base128VarintWriteSigned(DCP_BitOutput *output, dcpI64 value);
DCP_Status DCP_Base128VarintReadSigned(DCP_BitInput *input, dcpI64 *value);

DCP_END_EXTERN_C

#endif
