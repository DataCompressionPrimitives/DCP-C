#include <dcp/dcp.h>

#include "jpgenc.h"

#include <stdio.h>

static void jpegSampleGrayscale(dcpI32 *pixels, dcpU32 width, dcpU32 height)
{
    dcpU32 x;
    dcpU32 y;
    dcpI32 dx;
    dcpI32 dy;
    dcpI32 circle;
    dcpI32 value;

    for (y = 0; y < height; y++)
    {
        for (x = 0; x < width; x++)
        {
            dx = (dcpI32)x - (dcpI32)(width / 2U);
            dy = (dcpI32)y - (dcpI32)(height / 2U);
            circle = dx * dx + dy * dy < 64 ? 80 : 0;
            value = 60 + (dcpI32)((x * 160U) / width) + (dcpI32)((y * 60U) / height) + circle;
            if (value < 0)
            {
                value = 0;
            }
            if (value > 255)
            {
                value = 255;
            }
            pixels[y * width + x] = value;
        }
    }
}

int main(void)
{
    const dcpU32 width = 64U;
    const dcpU32 height = 48U;
    const dcpSize pixelCount = 64U * 48U;
    dcpI32 *pixels;
    dcpU8 *jpeg;
    dcpSize jpegLength;
    DCP_Status status;
    int valid;

    pixels = (dcpI32 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), pixelCount * sizeof(dcpI32));
    if (pixels == DCP_NULL)
    {
        return 1;
    }
    jpegSampleGrayscale(pixels, width, height);
    jpeg = DCP_NULL;
    jpegLength = 0;
    status = JpegEncodeGrayscale(&jpeg, &jpegLength, width, height, pixels, DCP_NULL);
    printf("JPEG encoded %ux%u grayscale pixels -> %lu bytes (raw %lu bytes)\n",
           (unsigned int)width, (unsigned int)height, (unsigned long)jpegLength,
           (unsigned long)pixelCount);
    valid = status == DCP_OK && jpegLength > 4U && jpeg[0] == 0xFFU && jpeg[1] == 0xD8U &&
            jpeg[jpegLength - 2U] == 0xFFU && jpeg[jpegLength - 1U] == 0xD9U &&
            jpegLength < pixelCount;
    if (!valid)
    {
        printf("JPEG validation failed: %s\n", DCP_StatusString(status));
    }
    if (jpeg != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), jpeg);
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), pixels);
    return valid ? 0 : 1;
}
