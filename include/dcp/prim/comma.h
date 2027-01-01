/*!
 * @file dcp/prim/comma.h
 * @brief Comma-free variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_COMMA_H
#define DCP_PRIM_COMMA_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_CommaRead(DCP_BitInput *input, dcpU32 chunkSizeInBits, dcpU64 *value);
DCP_Status DCP_CommaWrite(DCP_BitOutput *output, dcpU32 chunkSizeInBits, dcpU64 value);
DCP_Status DCP_CommaSize(dcpU64 value, dcpU32 chunkSizeInBits, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
