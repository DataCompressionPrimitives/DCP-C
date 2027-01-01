#ifndef DCP_EXAMPLES_JP2ENC_H
#define DCP_EXAMPLES_JP2ENC_H

#include <dcp/dcp.h>

DCP_BEGIN_EXTERN_C

DCP_Status Jp2kEncode(dcpU8 **outData, dcpSize *outLength, dcpU32 width, dcpU32 height,
                      const dcpI32 *pixels, dcpU32 levels, double step,
                      const DCP_Allocator *allocator);
DCP_Status Jp2kDecode(const dcpU8 *encoded, dcpSize encodedLength, dcpI32 **outPixels,
                      dcpU32 *outWidth, dcpU32 *outHeight, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
