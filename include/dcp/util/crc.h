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

/**
 * @brief Opaque parameterized CRC engine.
 */
typedef struct DCP_Crc DCP_Crc;

/**
 * @brief Creates a parameterized CRC engine.
 * @param out Receives the new CRC engine.
 * @param width CRC width in bits.
 * @param polynomial Generator polynomial.
 * @param initialValue Initial register value.
 * @param reflectInput Non-zero to reflect input bytes.
 * @param reflectOutput Non-zero to reflect the final value.
 * @param xorOut Value XORed into the final result.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CrcCreate(DCP_Crc **out, dcpU32 width, dcpU64 polynomial, dcpU64 initialValue,
                         dcpBool reflectInput, dcpBool reflectOutput, dcpU64 xorOut,
                         const DCP_Allocator *allocator);
/**
 * @brief Creates a standard CRC-32 engine.
 * @param out Receives the new CRC engine.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CrcCreateCrc32(DCP_Crc **out, const DCP_Allocator *allocator);
/**
 * @brief Creates the FT8 CRC profile engine.
 * @param out Receives the new CRC engine.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CrcCreateFt8(DCP_Crc **out, const DCP_Allocator *allocator);
/**
 * @brief Destroys a CRC engine.
 * @param crc CRC engine to destroy.
 */
void DCP_CrcDestroy(DCP_Crc *crc);
/**
 * @brief Returns the configured CRC width in bits.
 * @param crc CRC engine to inspect.
 * @return Configured CRC width in bits.
 */
dcpU32 DCP_CrcWidth(const DCP_Crc *crc);
/**
 * @brief Returns the configured CRC polynomial.
 * @param crc CRC engine to inspect.
 * @return Configured CRC polynomial.
 */
dcpU64 DCP_CrcPolynomial(const DCP_Crc *crc);
/**
 * @brief Returns the configured CRC initial value.
 * @param crc CRC engine to inspect.
 * @return Configured initial CRC value.
 */
dcpU64 DCP_CrcInitialValue(const DCP_Crc *crc);
/**
 * @brief Returns whether input reflection is enabled.
 * @param crc CRC engine to inspect.
 * @return DCP_TRUE when input reflection is enabled.
 */
dcpBool DCP_CrcReflectInput(const DCP_Crc *crc);
/**
 * @brief Returns whether output reflection is enabled.
 * @param crc CRC engine to inspect.
 * @return DCP_TRUE when output reflection is enabled.
 */
dcpBool DCP_CrcReflectOutput(const DCP_Crc *crc);
/**
 * @brief Returns the configured final XOR value.
 * @param crc CRC engine to inspect.
 * @return Configured final XOR value.
 */
dcpU64 DCP_CrcXorOut(const DCP_Crc *crc);
/**
 * @brief Computes a CRC over a byte buffer.
 * @param crc CRC engine to use.
 * @param data Input byte buffer.
 * @param length Number of bytes.
 * @param result Receives the computed CRC.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CrcCompute(const DCP_Crc *crc, const dcpU8 *data, dcpSize length, dcpU64 *result);
/**
 * @brief Computes a CRC over a byte buffer using only the low bits of each byte.
 * @param crc CRC engine to use.
 * @param data Input byte buffer.
 * @param length Number of bytes in data.
 * @param bitLength Number of bits to process.
 * @param result Receives the computed CRC.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CrcComputeBits(const DCP_Crc *crc, const dcpU8 *data, dcpSize length,
                              dcpU64 bitLength, dcpU64 *result);

DCP_END_EXTERN_C

#endif
