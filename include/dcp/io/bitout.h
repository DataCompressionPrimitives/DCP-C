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

typedef struct DCP_BitOutput DCP_BitOutput;

typedef dcpSize (*DCP_WriteBytesFn)(void *userData, const dcpU8 *source, dcpSize length);

DCP_API DCP_Status DCP_BitOutputWriteBit(DCP_BitOutput *output, dcpU8 bit);
DCP_API DCP_Status DCP_BitOutputWriteBits(DCP_BitOutput *output, dcpU32 count, dcpU32 value);
DCP_API DCP_Status DCP_BitOutputWriteBits64(DCP_BitOutput *output, dcpU32 count, dcpU64 value);
DCP_API DCP_Status DCP_BitOutputWriteByte(DCP_BitOutput *output, dcpU8 value);
DCP_API DCP_Status DCP_BitOutputWriteBytes(DCP_BitOutput *output, const dcpU8 *source,
                                           dcpSize length);
DCP_API DCP_Status DCP_BitOutputFlushBits(DCP_BitOutput *output);
DCP_API DCP_Status DCP_BitOutputFlush(DCP_BitOutput *output);
DCP_API dcpSize DCP_BitOutputSize(const DCP_BitOutput *output);
DCP_API const dcpU8 *DCP_BitOutputData(const DCP_BitOutput *output);
DCP_API void DCP_DestroyBitOutput(DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
