#ifndef DCP_IO_BIT_INPUT_H
#define DCP_IO_BIT_INPUT_H

#include "../dcp_types.h"
#include "../dcp_status.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_BitInput DCP_BitInput;

typedef dcpSize (*DCP_ReadBytesFn)(void *userData, dcpU8 *destination, dcpSize capacity);

DCP_API DCP_Status DCP_BitInputReadBit(DCP_BitInput *input, dcpU8 *bit);
DCP_API DCP_Status DCP_BitInputReadBits(DCP_BitInput *input, dcpU32 count, dcpU32 *value);
DCP_API DCP_Status DCP_BitInputReadBits64(DCP_BitInput *input, dcpU32 count, dcpU64 *value);
DCP_API DCP_Status DCP_BitInputReadByte(DCP_BitInput *input, dcpU8 *value);
DCP_API DCP_Status DCP_BitInputReadBytes(DCP_BitInput *input, dcpU8 *destination, dcpSize length);
DCP_API DCP_Status DCP_BitInputAlignToByte(DCP_BitInput *input);
DCP_API void DCP_DestroyBitInput(DCP_BitInput *input);

DCP_END_EXTERN_C

#endif
