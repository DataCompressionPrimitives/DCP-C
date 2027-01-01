#ifndef DCP_EXAMPLES_EXSTREAM_H
#define DCP_EXAMPLES_EXSTREAM_H

#include <dcp/dcp.h>

DCP_BEGIN_EXTERN_C

typedef struct EX_Buffer
{
    dcpU8 *data;
    dcpSize length;
} EX_Buffer;

typedef DCP_Status (*EX_CodecEncodeFn)(DCP_BitOutput *output, DCP_BitInput *input,
                                       dcpSize inputLength, void *userData);
typedef DCP_Status (*EX_CodecDecodeFn)(DCP_BitInput *input, DCP_BitOutput *output,
                                       dcpSize outputLength, void *userData);

DCP_Status EX_StreamEncode(EX_Buffer *out, EX_CodecEncodeFn encode, void *userData,
                           const dcpU8 *input, dcpSize inputLength);
DCP_Status EX_StreamDecode(EX_Buffer *out, EX_CodecDecodeFn decode, void *userData,
                           const dcpU8 *encoded, dcpSize encodedLength, dcpSize outputLength);
void EX_BufferFree(EX_Buffer *buffer);

DCP_Status EX_ToVarints(EX_Buffer *out, const dcpI32 *values, dcpSize count);
DCP_Status EX_FromVarints(const dcpU8 *data, dcpSize dataLength, dcpI32 *values, dcpSize count);
DCP_Status EX_WriteVarint(DCP_BitOutput *output, dcpI32 value);
DCP_Status EX_ReadVarintAt(const dcpU8 *data, dcpSize dataLength, dcpSize *position,
                           dcpI32 *value);

DCP_END_EXTERN_C

#endif
