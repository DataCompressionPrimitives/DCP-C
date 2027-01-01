/*!
 * @file dcp/prim/escape.h
 * @brief Escape-coded integer primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_ESCAPE_H
#define DCP_PRIM_ESCAPE_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_EscapeRead(DCP_BitInput *input, const dcpU32 *blockBits, dcpU32 blockCount,
                          dcpU64 *value);
DCP_Status DCP_EscapeWrite(DCP_BitOutput *output, const dcpU32 *blockBits, dcpU32 blockCount,
                           dcpU64 value);
DCP_Status DCP_EscapeSize(dcpU64 value, const dcpU32 *blockBits, dcpU32 blockCount,
                          dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
