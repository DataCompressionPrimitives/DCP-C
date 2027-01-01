#ifndef DCP_EXAMPLES_JPGENC_H
#define DCP_EXAMPLES_JPGENC_H

#include <dcp/dcp.h>

DCP_BEGIN_EXTERN_C

DCP_Status JpegEncodeGrayscale(dcpU8 **outData, dcpSize *outLength, dcpU32 width, dcpU32 height,
                               const dcpI32 *pixels, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
