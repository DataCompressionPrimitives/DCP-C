#include <dcp/dcp.h>

#include "pngdec.h"
#include "pngwrt.h"

#include <stdio.h>

static void pngSampleImage(dcpU32 *pixels, dcpU32 width, dcpU32 height)
{
    dcpU32 x;
    dcpU32 y;
    dcpU32 r;
    dcpU32 g;
    dcpU32 b;
    dcpU32 widthDivisor;
    dcpU32 heightDivisor;
    dcpU32 diagonalDivisor;

    widthDivisor = width > 1U ? width - 1U : 1U;
    heightDivisor = height > 1U ? height - 1U : 1U;
    diagonalDivisor = width + height > 2U ? width + height - 2U : 1U;
    for (y = 0; y < height; y++)
    {
        for (x = 0; x < width; x++)
        {
            r = (x * 255U) / widthDivisor;
            g = (y * 255U) / heightDivisor;
            b = ((x + y) * 255U) / diagonalDivisor;
            pixels[y * width + x] = (r << 16) | (g << 8) | b;
        }
    }
}

int main(void)
{
    static const dcpI32 rowFilters[5] = {0, 1, 2, 3, 4};
    const dcpU32 width = 16U;
    const dcpU32 height = 12U;
    dcpU32 pixels[16U * 12U];
    dcpU8 *pngData;
    dcpSize pngLength;
    PngImage decoded;
    DCP_Status status;
    dcpSize index;
    int match;

    pngSampleImage(pixels, width, height);
    pngData = DCP_NULL;
    pngLength = 0;
    status = PngWriteRgb(&pngData, &pngLength, width, height, pixels, rowFilters, 5U, DCP_NULL);
    if (status != DCP_OK)
    {
        printf("PNG encode failed: %s\n", DCP_StatusString(status));
        return 1;
    }
    status = PngDecode(&decoded, pngData, pngLength, DCP_NULL);
    if (status != DCP_OK)
    {
        printf("PNG decode failed: %s\n", DCP_StatusString(status));
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), pngData);
        return 1;
    }
    match = decoded.width == width && decoded.height == height ? 1 : 0;
    for (index = 0; match && index < (dcpSize)width * (dcpSize)height; index++)
    {
        if ((decoded.argb[index] & 0xFFFFFFU) != pixels[index] ||
            (decoded.argb[index] >> 24) != 0xFFU)
        {
            match = 0;
        }
    }
    printf("PNG decoded %ux%u RGB (%lu bytes), pixels match=%s\n", (unsigned int)decoded.width,
           (unsigned int)decoded.height, (unsigned long)pngLength, match ? "true" : "false");
    PngImageDestroy(&decoded, DCP_NULL);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), pngData);
    return match ? 0 : 1;
}
