/*!
 * @file dcp/prim/startstp.h
 * @brief Start-stop variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_STARTSTP_H
#define DCP_PRIM_STARTSTP_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

#define DCP_STARTSTOP_MAXIMUM_STAGES ((dcpU32)32)

DCP_Status DCP_StartStopRead(DCP_BitInput *input, const dcpU32 *stepBits, dcpU32 stageCount,
                             dcpU64 *value);
DCP_Status DCP_StartStopWrite(DCP_BitOutput *output, const dcpU32 *stepBits, dcpU32 stageCount,
                              dcpU64 value);
DCP_Status DCP_StartStopSize(dcpU64 value, const dcpU32 *stepBits, dcpU32 stageCount,
                             dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
