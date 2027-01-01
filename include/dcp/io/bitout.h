/*!
 * @file dcp/io/bitout.h
 * @brief Push-based bit output stream abstraction and byte-array output.
 * @ingroup dcp_io
 */

#ifndef DCP_IO_BIT_OUTPUT_H
#define DCP_IO_BIT_OUTPUT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque push-based bit output stream.
 */
typedef struct DCP_BitOutput DCP_BitOutput;

/**
 * @brief Callback that consumes a byte buffer and returns the byte count.
 */
typedef dcpSize (*DCP_WriteBytesFn)(void *userData, const dcpU8 *source, dcpSize length);

/**
 * @brief Writes one bit to the output.
 * @param output Destination bit output.
 * @param bit Bit value to write (0 or 1).
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitOutputWriteBit(DCP_BitOutput *output, dcpU8 bit);
/**
 * @brief Writes up to 32 bits, MSB-first, to the output.
 * @param output Destination bit output.
 * @param count Number of low bits of value to write (0 to 32).
 * @param value Value whose bits are written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitOutputWriteBits(DCP_BitOutput *output, dcpU32 count, dcpU32 value);
/**
 * @brief Writes up to 64 bits, MSB-first, to the output.
 * @param output Destination bit output.
 * @param count Number of low bits of value to write (0 to 64).
 * @param value Value whose bits are written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitOutputWriteBits64(DCP_BitOutput *output, dcpU32 count, dcpU64 value);
/**
 * @brief Writes one byte to the output.
 * @param output Destination bit output.
 * @param value Byte value to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitOutputWriteByte(DCP_BitOutput *output, dcpU8 value);
/**
 * @brief Writes a run of bytes to the output.
 * @param output Destination bit output.
 * @param source Source byte buffer.
 * @param length Number of bytes to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitOutputWriteBytes(DCP_BitOutput *output, const dcpU8 *source,
                                           dcpSize length);
/**
 * @brief Pads a partial byte with zero bits and flushes it.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitOutputFlushBits(DCP_BitOutput *output);
/**
 * @brief Flushes all buffered output to the sink.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BitOutputFlush(DCP_BitOutput *output);
/**
 * @brief Returns the number of bytes currently buffered.
 * @param output Bit output to inspect.
 * @return Number of bytes currently buffered.
 */
DCP_API dcpSize DCP_BitOutputSize(const DCP_BitOutput *output);
/**
 * @brief Returns a pointer to the buffered output bytes.
 * @param output Bit output to inspect.
 * @return Pointer to the internal output byte buffer.
 */
DCP_API const dcpU8 *DCP_BitOutputData(const DCP_BitOutput *output);
/**
 * @brief Destroys a bit output and releases its resources.
 * @param output Bit output to destroy; NULL is ignored.
 */
DCP_API void DCP_DestroyBitOutput(DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
