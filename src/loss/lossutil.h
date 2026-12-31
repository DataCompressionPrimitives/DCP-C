#ifndef DCP_LOSS_UTIL_H
#define DCP_LOSS_UTIL_H

#include "dcp/types.h"
#include "dcp/status.h"
#include "dcp/alloc.h"
#include "dcp/io/bitin.h"
#include "dcp/io/bitout.h"

/*
 * Internal lossy-batch helpers.  Serialization mirrors the Java
 * BitStreamCodecSupport convention: signed integers are sign bit plus
 * 31-bit magnitude, doubles are IEEE-754 raw bits in big-endian bit
 * order, and unsigned fields are MSB-first fixed width.
 *
 * Local math avoids libm: sqrt uses the project Newton helper; log uses
 * mantissa reduction to [1, sqrt(2)] with an atanh series; exp uses
 * Cody-Waite ln(2) reduction and a 20-term Taylor series.  Typical
 * relative error is below 1e-12 for normal finite arguments, well
 * within the lossy quantization tolerances (1e-5 to 2e-2) used by the
 * primitives and tests.
 */

DCP_Status dcpLossWriteInt32(DCP_BitOutput *output, dcpI32 value);
DCP_Status dcpLossReadInt32(DCP_BitInput *input, dcpI32 *value);
DCP_Status dcpLossWriteUnsigned(DCP_BitOutput *output, dcpU32 bitCount, dcpU64 value);
DCP_Status dcpLossReadUnsigned(DCP_BitInput *input, dcpU32 bitCount, dcpU64 *value);
DCP_Status dcpLossWriteDouble(DCP_BitOutput *output, double value);
DCP_Status dcpLossReadDouble(DCP_BitInput *input, double *value);
DCP_Status dcpLossWriteDoubles(DCP_BitOutput *output, const double *values, dcpSize count);
DCP_Status dcpLossReadDoubles(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);
DCP_Status dcpLossReadDoublesFixed(DCP_BitInput *input, double *values, dcpSize expected);

dcpBool dcpLossSizeMul(dcpSize first, dcpSize second, dcpSize *result);
dcpU64 dcpLossDoubleBits(double value);
double dcpLossBitsDouble(dcpU64 bits);
dcpU32 dcpLossFloatBits(float value);
float dcpLossBitsFloat(dcpU32 bits);
dcpBool dcpLossDoubleIsFinite(double value);
dcpBool dcpLossFloatIsFinite(float value);
double dcpLossAbsDouble(double value);
float dcpLossAbsFloat(float value);
dcpI64 dcpLossRoundI64(double value);
dcpI64 dcpLossRoundFloatI64(float value);
dcpU32 dcpLossBitWidth(dcpU64 value);
double dcpLossSqrt(double value);
double dcpLossLog(double value);
double dcpLossExp(double value);
dcpU64 dcpLossMix64(dcpU64 value);
const DCP_Allocator *dcpLossAllocator(const DCP_Allocator *allocator);

#endif
