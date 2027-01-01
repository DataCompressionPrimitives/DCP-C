/*!
 * @file dcp/prim/elias/delta.h
 * @brief Elias delta integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_ELIAS_DELTA_H
#define DCP_PRIMITIVES_ELIAS_DELTA_H

#include "../../types.h"
#include "../../status.h"
#include "../../io/bitin.h"
#include "../../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_EliasDeltaRead(DCP_BitInput *input, dcpU64 *value);
DCP_Status DCP_EliasDeltaWrite(DCP_BitOutput *output, dcpU64 value);
DCP_Status DCP_EliasDeltaSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
