#include "mp4bpc.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    dcpU8 frames[8 * EXAMPLE_MP4_FRAME_SIZE];
    DCP_BitOutput *encoded;
    dcpU8 *decoded;
    dcpSize decodedCount;
    dcpSize frame;
    int exact;
    DCP_Status status;

    for (frame = 0; frame < 8U; frame++)
    {
        status = ExampleMp4SampleFrame((dcpI32)frame, frames + frame * EXAMPLE_MP4_FRAME_SIZE,
                                       (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
        if (status != DCP_OK)
        {
            printf("sample frame failed: %s\n", DCP_StatusString(status));
            return 1;
        }
    }
    encoded = DCP_NULL;
    status = ExampleMp4Encode(frames, 8U, &encoded);
    if (status != DCP_OK)
    {
        printf("encode failed: %s\n", DCP_StatusString(status));
        return 1;
    }
    decoded = DCP_NULL;
    decodedCount = 0;
    status = ExampleMp4Decode(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), &decoded,
                              &decodedCount, DCP_NULL);
    if (status != DCP_OK)
    {
        printf("decode failed: %s\n", DCP_StatusString(status));
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    exact = decodedCount == 8U ? 1 : 0;
    for (frame = 0; exact != 0 && frame < 8U; frame++)
    {
        if (memcmp(frames + frame * EXAMPLE_MP4_FRAME_SIZE,
                   decoded + frame * EXAMPLE_MP4_FRAME_SIZE, EXAMPLE_MP4_FRAME_SIZE) != 0)
        {
            exact = 0;
        }
    }
    printf("MP4-style GOP: 8 frames (%lu bytes raw) -> %lu bytes, exact=%s\n",
           (unsigned long)(8U * EXAMPLE_MP4_FRAME_SIZE), (unsigned long)DCP_BitOutputSize(encoded),
           exact != 0 ? "true" : "false");
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
    DCP_DestroyBitOutput(encoded);
    return exact != 0 ? 0 : 1;
}
