/*!
 * @file dcp/prim/boldi.h
 * @brief Boldi-Vigna zeta variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_BOLDI_H
#define DCP_PRIM_BOLDI_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_BoldiVignaRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value);
DCP_Status DCP_BoldiVignaWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value);
DCP_Status DCP_BoldiVignaSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
