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

/**
 * @brief Applies delta-of-delta coding to time-series integers.
 * @param values Input time-series integers.
 * @param count Number of values.
 * @param deltaOfDelta Receives the delta-of-delta values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TimeSeriesDeltaOfDelta(const dcpI64 *values, dcpSize count,
                                              dcpI64 *deltaOfDelta);
/**
 * @brief Reconstructs integers from delta-of-delta values.
 * @param deltaOfDelta Input delta-of-delta values.
 * @param count Number of values.
 * @param values Receives reconstructed integers.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TimeSeriesInverseDeltaOfDelta(const dcpI64 *deltaOfDelta, dcpSize count,
                                                     dcpI64 *values);
/**
 * @brief Writes time-series integers with delta-of-delta coding.
 * @param output Destination bit output.
 * @param values Input time-series integers.
 * @param count Number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TimeSeriesWriteDeltaOfDelta(DCP_BitOutput *output, const dcpI64 *values,
                                                   dcpSize count);
/**
 * @brief Reads delta-of-delta coded time-series integers.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param valuesOut Receives an allocated value array.
 * @param countOut Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TimeSeriesReadDeltaOfDelta(DCP_BitInput *input,
                                                  const DCP_Allocator *allocator,
                                                  dcpI64 **valuesOut, dcpSize *countOut);
/**
 * @brief Writes time-series doubles with XOR compression.
 * @param output Destination bit output.
 * @param values Input time-series doubles.
 * @param count Number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TimeSeriesWriteXorDoubles(DCP_BitOutput *output, const double *values,
                                                 dcpSize count);
/**
 * @brief Reads XOR-compressed time-series doubles.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param valuesOut Receives an allocated value array.
 * @param countOut Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TimeSeriesReadXorDoubles(DCP_BitInput *input, const DCP_Allocator *allocator,
                                                double **valuesOut, dcpSize *countOut);

DCP_END_EXTERN_C

#endif
