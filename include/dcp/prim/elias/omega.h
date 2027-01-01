/*!
 * @file dcp/prim/elias/omega.h
 * @brief Elias omega integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_ELIAS_OMEGA_H
#define DCP_PRIMITIVES_ELIAS_OMEGA_H

#include "../../types.h"
#include "../../status.h"
#include "../../io/bitin.h"
#include "../../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_EliasOmegaRead(DCP_BitInput *input, dcpU64 *value);
DCP_Status DCP_EliasOmegaWrite(DCP_BitOutput *output, dcpU64 value);
DCP_Status DCP_EliasOmegaSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
