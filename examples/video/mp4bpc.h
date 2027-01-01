#ifndef EXAMPLE_MP4BPC_H
#define EXAMPLE_MP4BPC_H

#include "dcp/dcp.h"

#define EXAMPLE_MP4_WIDTH 32
#define EXAMPLE_MP4_HEIGHT 32
#define EXAMPLE_MP4_FRAME_SIZE (EXAMPLE_MP4_WIDTH * EXAMPLE_MP4_HEIGHT)

DCP_Status ExampleMp4SampleFrame(dcpI32 frameIndex, dcpU8 *frame, dcpSize capacity);
DCP_Status ExampleMp4Encode(const dcpU8 *frames, dcpSize frameCount, DCP_BitOutput **encodedOut);
DCP_Status ExampleMp4Decode(const dcpU8 *encoded, dcpSize encodedLength, dcpU8 **framesOut,
                            dcpSize *frameCountOut, const DCP_Allocator *allocator);

#endif
