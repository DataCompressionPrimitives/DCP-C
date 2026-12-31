#ifndef DCP_INTERNAL_INTEGER_UTIL_H
#define DCP_INTERNAL_INTEGER_UTIL_H

#include "dcp/dcp_types.h"
#include "dcp/dcp_status.h"
#include "dcp/io/bit_input.h"
#include "dcp/io/bit_output.h"

dcpU32 dcpBitLength64(dcpU64 value);
dcpU32 dcpGolombCeilLog2(dcpU64 divisor);
dcpU64 dcpGolombThreshold(dcpU32 bitCount, dcpU64 divisor);
DCP_Status dcpGolombWriteTruncatedBinary(DCP_BitOutput *output, dcpU64 remainder, dcpU64 divisor);
DCP_Status dcpGolombReadTruncatedBinary(DCP_BitInput *input, dcpU64 divisor, dcpU64 *remainder);
DCP_Status dcpGolombCombine(dcpU64 quotient, dcpU64 divisor, dcpU64 remainder, dcpU64 *value);
DCP_Status dcpCombineShifted(dcpU64 quotient, dcpU32 shift, dcpU64 remainder, dcpU64 *value);
DCP_Status dcpWriteUnsignedBits(DCP_BitOutput *output, dcpU64 value, dcpU32 sizeInBits);
DCP_Status dcpReadUnsignedBits(DCP_BitInput *input, dcpU32 sizeInBits, dcpU64 *value);

#endif
