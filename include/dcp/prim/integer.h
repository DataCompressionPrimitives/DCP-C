/*!
 * @file dcp/prim/integer.h
 * @brief Fixed-width signed integer primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_INTEGER_H
#define DCP_PRIMITIVES_INTEGER_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_IntegerRead(DCP_BitInput *input, dcpU32 sizeInBits, dcpI64 *value);
DCP_Status DCP_IntegerWrite(DCP_BitOutput *output, dcpU32 sizeInBits, dcpI64 value);

DCP_END_EXTERN_C

#endif
