/*!
 * @file dcp/prim/taboo.h
 * @brief Taboo variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_TABOO_H
#define DCP_PRIM_TABOO_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_TabooRead(DCP_BitInput *input, dcpU32 tabooBits, dcpU64 tabooPattern, dcpU64 *value);
DCP_Status DCP_TabooWrite(DCP_BitOutput *output, dcpU32 tabooBits, dcpU64 tabooPattern,
                          dcpU64 value);
DCP_Status DCP_TabooSize(dcpU64 value, dcpU32 tabooBits, dcpU64 tabooPattern, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
