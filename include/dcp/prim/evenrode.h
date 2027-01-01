/*!
 * @file dcp/prim/evenrode.h
 * @brief Even-Rodeh variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_EVENRODE_H
#define DCP_PRIM_EVENRODE_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_EvenRodehRead(DCP_BitInput *input, dcpU64 *value);
DCP_Status DCP_EvenRodehWrite(DCP_BitOutput *output, dcpU64 value);
DCP_Status DCP_EvenRodehSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
