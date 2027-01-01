#include "vvccodec.h"

#include <stdio.h>
#include <string.h>

static double exampleVvcLog(double value)
{
    dcpU64 bits;
    int exponent;
    double mantissa;
    double t;
    double t2;
    double term;
    double sum;
    dcpU32 exponentField;
    dcpU32 index;

    if (!(value > 0.0))
    {
        return 0.0;
    }
    if (value == 1.0)
    {
        return 0.0;
    }
    exponent = 0;
    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    exponentField = (dcpU32)((bits >> 52) & (dcpU64)0x7FFU);
    exponent += (int)exponentField - 1023;
    bits = (bits & ((((dcpU64)0x000FFFFFU) << 32) | (dcpU64)0xFFFFFFFFU)) | (((dcpU64)1023U) << 52);
    memcpy(&mantissa, &bits, sizeof(mantissa));
    if (mantissa > 1.4142135623730951)
    {
        mantissa *= 0.5;
        exponent += 1;
    }
    t = (mantissa - 1.0) / (mantissa + 1.0);
    t2 = t * t;
    term = t;
    sum = t;
    for (index = 3; index <= 31; index += 2)
    {
        term *= t2;
        sum += term / (double)index;
    }
    return 2.0 * sum + (double)exponent * 0.693147180559945309417232121458176568;
}

static double exampleVvcPsnr(const dcpI32 *original, const dcpI32 *reconstructed, dcpSize count)
{
    double error;
    double meanSquaredError;
    double difference;
    dcpSize index;

    error = 0.0;
    for (index = 0; index < count; index++)
    {
        difference = (double)original[index] - (double)reconstructed[index];
        error += difference * difference;
    }
    meanSquaredError = error / (double)count;
    if (meanSquaredError == 0.0)
    {
        return 0.0;
    }
    return 10.0 * exampleVvcLog((255.0 * 255.0) / meanSquaredError) / 2.30258509299404568402;
}

static void exampleVvcSampleGrayscale(dcpI32 width, dcpI32 height, dcpI32 *pixels)
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 dx;
    dcpI32 dy;
    dcpI32 circle;
    dcpI32 value;

    for (y = 0; y < height; y++)
    {
        for (x = 0; x < width; x++)
        {
            dx = x - width / 2;
            dy = y - height / 2;
            circle = dx * dx + dy * dy < 64 ? 80 : 0;
            value = 60 + (x * 160) / width + (y * 60) / height + circle;
            if (value < 0)
            {
                value = 0;
            }
            if (value > 255)
            {
                value = 255;
            }
            pixels[(dcpSize)y * (dcpSize)width + (dcpSize)x] = value;
        }
    }
}

int main(void)
{
    const dcpI32 width = 64;
    const dcpI32 height = 48;
    dcpI32 pixels[64 * 48];
    DCP_BitOutput *encoded;
    dcpI32 decodedWidth;
    dcpI32 decodedHeight;
    dcpI32 *decoded;
    DCP_Status status;
    double psnrValue;

    exampleVvcSampleGrayscale(width, height, pixels);
    encoded = DCP_NULL;
    status = ExampleVvcEncode(width, height, pixels, 6.0, &encoded);
    if (status != DCP_OK)
    {
        printf("VVC encode failed: %s\n", DCP_StatusString(status));
        return 1;
    }
    decoded = DCP_NULL;
    decodedWidth = 0;
    decodedHeight = 0;
    status = ExampleVvcDecode(DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded), &decodedWidth,
                              &decodedHeight, &decoded, DCP_NULL);
    if (status != DCP_OK || decoded == DCP_NULL || decodedWidth != width || decodedHeight != height)
    {
        printf("VVC decode failed: %s\n", DCP_StatusString(status));
        DCP_DestroyBitOutput(encoded);
        if (decoded != DCP_NULL)
        {
            DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
        }
        return 1;
    }
    psnrValue = exampleVvcPsnr(pixels, decoded, (dcpSize)width * (dcpSize)height);
    printf("VVC-style intra frame %lux%lu -> %lu bytes (raw %lu bytes), PSNR=%.2f dB\n",
           (unsigned long)width, (unsigned long)height, (unsigned long)DCP_BitOutputSize(encoded),
           (unsigned long)(width * height), psnrValue);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
    DCP_DestroyBitOutput(encoded);
    return 0;
}
