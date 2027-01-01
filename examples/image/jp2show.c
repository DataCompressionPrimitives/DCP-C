#include <dcp/dcp.h>

#include "exmetric.h"
#include "jp2enc.h"

#include <stdio.h>

static void jp2kSampleGrayscale(dcpI32 *pixels, dcpU32 width, dcpU32 height)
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
    dcpU8 *encoded;
    dcpSize encodedLength;
    dcpI32 *decoded;
    dcpU32 decodedWidth;
    dcpU32 decodedHeight;
    double psnr;
    DCP_Status status;
    int ok;

    pixels = (dcpI32 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), pixelCount * sizeof(dcpI32));
    if (pixels == DCP_NULL)
    {
        return 1;
    }
    jp2kSampleGrayscale(pixels, width, height);
    encoded = DCP_NULL;
    encodedLength = 0;
    status = Jp2kEncode(&encoded, &encodedLength, width, height, pixels, 3U, 6.0, DCP_NULL);
    decoded = DCP_NULL;
    decodedWidth = 0;
    decodedHeight = 0;
    if (status == DCP_OK)
    {
        status =
            Jp2kDecode(encoded, encodedLength, &decoded, &decodedWidth, &decodedHeight, DCP_NULL);
    }
    psnr = 0.0;
    if (status == DCP_OK && decodedWidth == width && decodedHeight == height)
    {
        psnr = EX_Psnr(pixels, decoded, pixelCount);
    }
    printf("JPEG 2000-style wavelet image %ux%u -> %lu bytes (raw %lu bytes), PSNR=%.2f dB\n",
           (unsigned int)width, (unsigned int)height, (unsigned long)encodedLength,
           (unsigned long)pixelCount, psnr);
    ok = status == DCP_OK && decodedWidth == width && decodedHeight == height && psnr > 25.0 &&
         encodedLength < pixelCount;
    if (!ok)
    {
        printf("JPEG 2000 validation failed: %s\n", DCP_StatusString(status));
    }
    if (decoded != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
    }
    if (encoded != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), encoded);
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), pixels);
    return ok ? 0 : 1;
}
