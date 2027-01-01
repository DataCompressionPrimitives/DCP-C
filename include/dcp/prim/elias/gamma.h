/*!
 * @file dcp/prim/elias/gamma.h
 * @brief Elias gamma integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_ELIAS_GAMMA_H
#define DCP_PRIMITIVES_ELIAS_GAMMA_H

#include "../../types.h"
#include "../../status.h"
#include "../../io/bitin.h"
#include "../../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_EliasGammaRead(DCP_BitInput *input, dcpU64 *value);
DCP_Status DCP_EliasGammaWrite(DCP_BitOutput *output, dcpU64 value);
DCP_Status DCP_EliasGammaSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
