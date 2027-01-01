/*!
 * @file dcp/prim/fib.h
 * @brief Fibonacci integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_FIB_H
#define DCP_PRIM_FIB_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_FibonacciRead(DCP_BitInput *input, dcpU64 *value);
DCP_Status DCP_FibonacciWrite(DCP_BitOutput *output, dcpU64 value);
DCP_Status DCP_FibonacciSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
