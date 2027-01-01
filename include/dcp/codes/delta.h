/*!
 * @file dcp/codes/delta.h
 * @brief Delta and stream-delta coding transforms.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_DELTA_H
#define DCP_CODES_DELTA_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_DeltaEncodeArray(const dcpI64 *values, dcpSize count, dcpI64 *deltas);
DCP_Status DCP_DeltaDecodeArray(const dcpI64 *deltas, dcpSize count, dcpI64 *values);
DCP_Status DCP_DeltaWrite(DCP_BitOutput *output, const dcpI64 *values, dcpSize count,
                          dcpU32 deltaBits);
DCP_Status DCP_DeltaRead(DCP_BitInput *input, dcpU32 deltaBits, dcpI64 *values, dcpSize capacity,
                         dcpSize *count);

DCP_END_EXTERN_C

#endif
