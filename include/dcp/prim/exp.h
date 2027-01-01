/*!
 * @file dcp/prim/exp.h
 * @brief Exponential Golomb integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_EXPONENTIAL_GOLOMB_H
#define DCP_PRIMITIVES_EXPONENTIAL_GOLOMB_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_ExponentialGolombIntegerRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value);
DCP_Status DCP_ExponentialGolombIntegerWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value);
DCP_Status DCP_ExponentialGolombIntegerSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
