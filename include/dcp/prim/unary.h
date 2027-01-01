/*!
 * @file dcp/prim/unary.h
 * @brief Unary integer code primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_UNARY_INTEGER_H
#define DCP_PRIMITIVES_UNARY_INTEGER_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

#define DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE ((dcpU32)1048576)

DCP_Status DCP_UnaryIntegerRead(DCP_BitInput *input, dcpU32 *value);
DCP_Status DCP_UnaryIntegerWrite(DCP_BitOutput *output, dcpU32 value);
DCP_Status DCP_UnaryIntegerSize(dcpU32 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
