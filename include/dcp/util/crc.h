/*!
 * @file dcp/util/crc.h
 * @brief Parameterized CRC engine including CRC-32 and FT8 profiles.
 * @ingroup dcp_util
 */

#ifndef DCP_UTIL_CRC_H
#define DCP_UTIL_CRC_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_Crc DCP_Crc;

DCP_Status DCP_CrcCreate(DCP_Crc **out, dcpU32 width, dcpU64 polynomial, dcpU64 initialValue,
                         dcpBool reflectInput, dcpBool reflectOutput, dcpU64 xorOut,
                         const DCP_Allocator *allocator);
DCP_Status DCP_CrcCreateCrc32(DCP_Crc **out, const DCP_Allocator *allocator);
DCP_Status DCP_CrcCreateFt8(DCP_Crc **out, const DCP_Allocator *allocator);
void DCP_CrcDestroy(DCP_Crc *crc);
dcpU32 DCP_CrcWidth(const DCP_Crc *crc);
dcpU64 DCP_CrcPolynomial(const DCP_Crc *crc);
dcpU64 DCP_CrcInitialValue(const DCP_Crc *crc);
dcpBool DCP_CrcReflectInput(const DCP_Crc *crc);
dcpBool DCP_CrcReflectOutput(const DCP_Crc *crc);
dcpU64 DCP_CrcXorOut(const DCP_Crc *crc);
DCP_Status DCP_CrcCompute(const DCP_Crc *crc, const dcpU8 *data, dcpSize length, dcpU64 *result);
DCP_Status DCP_CrcComputeBits(const DCP_Crc *crc, const dcpU8 *data, dcpSize length,
                              dcpU64 bitLength, dcpU64 *result);

DCP_END_EXTERN_C

#endif
