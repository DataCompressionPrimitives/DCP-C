/*!
 * @file dcp/prim/unsigned.h
 * @brief Fixed-width unsigned integer primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_UNSIGNED_INTEGER_H
#define DCP_PRIMITIVES_UNSIGNED_INTEGER_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_UnsignedIntegerRead(DCP_BitInput *input, dcpU32 sizeInBits, dcpU64 *value);
DCP_Status DCP_UnsignedIntegerWrite(DCP_BitOutput *output, dcpU32 sizeInBits, dcpU64 value);

DCP_END_EXTERN_C

#endif
