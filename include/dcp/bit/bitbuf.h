/*!
 * @file dcp/bit/bitbuf.h
 * @brief Fixed-width bit buffer packing and unpacking helpers.
 * @ingroup dcp_bit
 */

#ifndef DCP_BIT_BITBUF_H
#define DCP_BIT_BITBUF_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "bit.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_BitBuffer DCP_BitBuffer;

DCP_Status DCP_BitBufferCreate(DCP_BitBuffer **out, dcpSize sizeInBits,
                               const DCP_Allocator *allocator);
DCP_Status DCP_BitBufferCreateFromString(DCP_BitBuffer **out, const char *bits,
                                         const DCP_Allocator *allocator);
void DCP_BitBufferDestroy(DCP_BitBuffer *buffer);
dcpSize DCP_BitBufferSizeInBits(const DCP_BitBuffer *buffer);
DCP_Status DCP_BitBufferGet(const DCP_BitBuffer *buffer, dcpSize index, DCP_Bit *out);
DCP_Status DCP_BitBufferSet(DCP_BitBuffer *buffer, dcpSize index, DCP_Bit value);
DCP_Status DCP_BitBufferSubBuffer(const DCP_BitBuffer *buffer, dcpSize startIndex,
                                  dcpSize endIndexExclusive, DCP_BitBuffer **out,
                                  const DCP_Allocator *allocator);
DCP_Status DCP_BitBufferAppend(const DCP_BitBuffer *first, const DCP_BitBuffer *second,
                               DCP_BitBuffer **out, const DCP_Allocator *allocator);
DCP_Status DCP_BitBufferToString(const DCP_BitBuffer *buffer, char *text, dcpSize capacity,
                                 dcpSize *length);

DCP_END_EXTERN_C

#endif
