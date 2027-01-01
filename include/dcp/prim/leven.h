/*!
 * @file dcp/prim/leven.h
 * @brief Levenshtein variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_LEVEN_H
#define DCP_PRIM_LEVEN_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_LevensteinRead(DCP_BitInput *input, dcpU64 *value);
DCP_Status DCP_LevensteinWrite(DCP_BitOutput *output, dcpU64 value);
DCP_Status DCP_LevensteinSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
