/*!
 * @file dcp/prim/boolean.h
 * @brief Single-bit boolean primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_BOOLEAN_H
#define DCP_PRIMITIVES_BOOLEAN_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_BooleanRead(DCP_BitInput *input, dcpBool *value);
DCP_Status DCP_BooleanWrite(DCP_BitOutput *output, dcpBool value);

DCP_END_EXTERN_C

#endif
