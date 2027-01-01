#ifndef DCP_EXAMPLES_PNGWRT_H
#define DCP_EXAMPLES_PNGWRT_H

#include <dcp/dcp.h>

DCP_BEGIN_EXTERN_C

DCP_Status PngWriteRgb(dcpU8 **outData, dcpSize *outLength, dcpU32 width, dcpU32 height,
                       const dcpU32 *rgb, const dcpI32 *rowFilters, dcpSize rowFilterCount,
                       const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
