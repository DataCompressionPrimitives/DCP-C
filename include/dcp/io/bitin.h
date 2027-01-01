/*!
 * @file dcp/io/bitin.h
 * @brief Pull-based bit input stream abstraction and byte-array input.
 * @ingroup dcp_io
 */

#ifndef DCP_IO_BIT_INPUT_H
#define DCP_IO_BIT_INPUT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque pull-based bit input stream.
 */
typedef struct DCP_BitInput DCP_BitInput;

/**
 * @brief Callback that fills a byte buffer and returns the byte count.
 */
typedef dcpSize (*DCP_ReadBytesFn)(void *userData, dcpU8 *destination, dcpSize capacity);

/**
 * @brief Reads one bit from the input.
 * @param input Source bit input.
 * @param bit Receives the bit value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitInputReadBit(DCP_BitInput *input, dcpU8 *bit);
/**
 * @brief Reads up to 32 bits, MSB-first, from the input.
 * @param input Source bit input.
 * @param count Number of bits to read (0 to 32).
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitInputReadBits(DCP_BitInput *input, dcpU32 count, dcpU32 *value);
/**
 * @brief Reads up to 64 bits, MSB-first, from the input.
 * @param input Source bit input.
 * @param count Number of bits to read (0 to 64).
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitInputReadBits64(DCP_BitInput *input, dcpU32 count, dcpU64 *value);
/**
 * @brief Reads one byte from the input.
 * @param input Source bit input.
 * @param value Receives the byte value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitInputReadByte(DCP_BitInput *input, dcpU8 *value);
/**
 * @brief Reads a run of bytes from the input.
 * @param input Source bit input.
 * @param destination Destination byte buffer.
 * @param length Number of bytes to read.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitInputReadBytes(DCP_BitInput *input, dcpU8 *destination, dcpSize length);
/**
 * @brief Discards bits up to the next byte boundary.
 * @param input Source bit input.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitInputAlignToByte(DCP_BitInput *input);
/**
 * @brief Destroys a bit input and releases its resources.
 * @param input Bit input to destroy; NULL is ignored.
 */
DCP_API void DCP_DestroyBitInput(DCP_BitInput *input);

DCP_END_EXTERN_C

#endif
