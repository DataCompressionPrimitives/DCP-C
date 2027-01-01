#ifndef DCP_EXAMPLES_PNGDEC_H
#define DCP_EXAMPLES_PNGDEC_H

#include <dcp/dcp.h>

DCP_BEGIN_EXTERN_C

typedef struct PngImage
{
    dcpU32 width;
    dcpU32 height;
    dcpU32 *argb;
} PngImage;

DCP_Status PngDecode(PngImage *image, const dcpU8 *png, dcpSize length,
                     const DCP_Allocator *allocator);
void PngImageDestroy(PngImage *image, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
