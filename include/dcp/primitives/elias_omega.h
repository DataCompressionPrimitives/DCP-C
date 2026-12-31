#ifndef DCP_PRIMITIVES_ELIAS_OMEGA_H
#define DCP_PRIMITIVES_ELIAS_OMEGA_H

#include "../dcp_types.h"
#include "../dcp_status.h"
#include "../io/bit_input.h"
#include "../io/bit_output.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_EliasOmegaRead(DCP_BitInput *input, dcpU64 *value);
DCP_Status DCP_EliasOmegaWrite(DCP_BitOutput *output, dcpU64 value);
DCP_Status DCP_EliasOmegaSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
