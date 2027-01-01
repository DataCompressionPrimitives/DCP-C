#ifndef EXAMPLE_VVCCODEC_H
#define EXAMPLE_VVCCODEC_H

#include "dcp/dcp.h"

DCP_Status ExampleVvcEncode(dcpI32 width, dcpI32 height, const dcpI32 *pixels,
                            double quantizationStep, DCP_BitOutput **encodedOut);
DCP_Status ExampleVvcDecode(const dcpU8 *encoded, dcpSize encodedLength, dcpI32 *widthOut,
                            dcpI32 *heightOut, dcpI32 **pixelsOut, const DCP_Allocator *allocator);

#endif
