/*!
 * @file dcp/spec/tscodec.h
 * @brief Time-series codec primitives.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_TIMESERIES_CODEC_H
#define DCP_SPEC_TIMESERIES_CODEC_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_API DCP_Status DCP_TimeSeriesDeltaOfDelta(const dcpI64 *values, dcpSize count,
                                              dcpI64 *deltaOfDelta);
DCP_API DCP_Status DCP_TimeSeriesInverseDeltaOfDelta(const dcpI64 *deltaOfDelta, dcpSize count,
                                                     dcpI64 *values);
DCP_API DCP_Status DCP_TimeSeriesWriteDeltaOfDelta(DCP_BitOutput *output, const dcpI64 *values,
                                                   dcpSize count);
DCP_API DCP_Status DCP_TimeSeriesReadDeltaOfDelta(DCP_BitInput *input,
                                                  const DCP_Allocator *allocator,
                                                  dcpI64 **valuesOut, dcpSize *countOut);
DCP_API DCP_Status DCP_TimeSeriesWriteXorDoubles(DCP_BitOutput *output, const double *values,
                                                 dcpSize count);
DCP_API DCP_Status DCP_TimeSeriesReadXorDoubles(DCP_BitInput *input, const DCP_Allocator *allocator,
                                                double **valuesOut, dcpSize *countOut);

DCP_END_EXTERN_C

#endif
