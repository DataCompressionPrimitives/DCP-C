#include "mp4bpc.h"
#include "vvccodec.h"

#include "dcp/media/flmgrn.h"
#include "dcp/media/lattmp.h"

#include <stdio.h>
#include <string.h>

static double exampleNextGenLog(double value)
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

static double exampleNextGenPsnr(const dcpI32 *original, const dcpI32 *reconstructed, dcpSize count)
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
    return 10.0 * exampleNextGenLog((255.0 * 255.0) / meanSquaredError) / 2.30258509299404568402;
}

int main(void)
{
    dcpU8 frames[8 * EXAMPLE_MP4_FRAME_SIZE];
    DCP_BitOutput *mp4Encoded;
    dcpU8 *mp4Decoded;
    dcpSize decodedCount;
    dcpSize frame;
    dcpSize pixel;
    dcpSize index;
    int exact;
    dcpI16 temporalFrames[8 * EXAMPLE_MP4_FRAME_SIZE];
    dcpI32 latent[EXAMPLE_MP4_FRAME_SIZE];
    dcpI16 expanded[8 * EXAMPLE_MP4_FRAME_SIZE];
    int maxError;
    int difference;
    dcpI16 inter[EXAMPLE_MP4_FRAME_SIZE];
    dcpI16 intra[EXAMPLE_MP4_FRAME_SIZE];
    dcpU8 refreshedBlocks[EXAMPLE_MP4_FRAME_SIZE / 4];
    dcpI16 blended[EXAMPLE_MP4_FRAME_SIZE];
    DCP_FilmGrainSideChannel *grain;
    dcpU8 grainSamples[EXAMPLE_MP4_FRAME_SIZE];
    dcpI32 pixels[EXAMPLE_MP4_FRAME_SIZE];
    DCP_BitOutput *vvcEncoded;
    dcpI32 *vvcDecoded;
    dcpI32 vvcWidth;
    dcpI32 vvcHeight;
    double vvcPsnr;
    DCP_Status status;

    for (frame = 0; frame < 8U; frame++)
    {
        status = ExampleMp4SampleFrame((dcpI32)frame, frames + frame * EXAMPLE_MP4_FRAME_SIZE,
                                       (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
        if (status != DCP_OK)
        {
            return 1;
        }
    }
    mp4Encoded = DCP_NULL;
    status = ExampleMp4Encode(frames, 8U, &mp4Encoded);
    if (status != DCP_OK)
    {
        return 1;
    }
    mp4Decoded = DCP_NULL;
    decodedCount = 0;
    status = ExampleMp4Decode(DCP_BitOutputData(mp4Encoded), DCP_BitOutputSize(mp4Encoded),
                              &mp4Decoded, &decodedCount, DCP_NULL);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(mp4Encoded);
        return 1;
    }
    exact = decodedCount == 8U ? 1 : 0;
    for (frame = 0; exact != 0 && frame < 8U; frame++)
    {
        if (memcmp(frames + frame * EXAMPLE_MP4_FRAME_SIZE,
                   mp4Decoded + frame * EXAMPLE_MP4_FRAME_SIZE, EXAMPLE_MP4_FRAME_SIZE) != 0)
        {
            exact = 0;
        }
    }
    for (frame = 0; frame < 8U; frame++)
    {
        for (pixel = 0; pixel < EXAMPLE_MP4_FRAME_SIZE; pixel++)
        {
            temporalFrames[frame * EXAMPLE_MP4_FRAME_SIZE + pixel] =
                (dcpI16)(frames[frame * EXAMPLE_MP4_FRAME_SIZE + pixel] & 0xFF);
        }
    }
    status = DCP_LatentTemporalConditionerDownsample8(temporalFrames, 8U * EXAMPLE_MP4_FRAME_SIZE,
                                                      EXAMPLE_MP4_FRAME_SIZE, latent,
                                                      EXAMPLE_MP4_FRAME_SIZE);
    if (status != DCP_OK)
    {
        return 1;
    }
    status = DCP_LatentTemporalConditionerUpsample8(latent, EXAMPLE_MP4_FRAME_SIZE, 8U,
                                                    EXAMPLE_MP4_FRAME_SIZE, expanded,
                                                    8U * EXAMPLE_MP4_FRAME_SIZE);
    if (status != DCP_OK)
    {
        return 1;
    }
    maxError = 0;
    for (index = 0; index < 8U * EXAMPLE_MP4_FRAME_SIZE; index++)
    {
        difference = (int)temporalFrames[index] - (int)expanded[index];
        if (difference < 0)
        {
            difference = -difference;
        }
        if (difference > maxError)
        {
            maxError = difference;
        }
    }
    for (pixel = 0; pixel < EXAMPLE_MP4_FRAME_SIZE; pixel++)
    {
        inter[pixel] = temporalFrames[pixel];
        intra[pixel] = temporalFrames[EXAMPLE_MP4_FRAME_SIZE + pixel];
    }
    for (index = 0; index < EXAMPLE_MP4_FRAME_SIZE / 4; index++)
    {
        refreshedBlocks[index] = (index % 3U) == 0U ? 1 : 0;
    }
    status = DCP_LatentTemporalConditionerBlendRefresh(inter, intra, EXAMPLE_MP4_FRAME_SIZE, 4,
                                                       refreshedBlocks, EXAMPLE_MP4_FRAME_SIZE / 4,
                                                       blended, EXAMPLE_MP4_FRAME_SIZE);
    if (status != DCP_OK)
    {
        return 1;
    }
    grain = DCP_NULL;
    status = DCP_FilmGrainSideChannelCreate(&grain, 32, 96, (dcpU64)0x5EED, DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    status = DCP_FilmGrainSideChannelGenerate(grain, grainSamples, EXAMPLE_MP4_FRAME_SIZE);
    DCP_FilmGrainSideChannelDestroy(grain);
    if (status != DCP_OK)
    {
        return 1;
    }
    for (pixel = 0; pixel < EXAMPLE_MP4_FRAME_SIZE; pixel++)
    {
        pixels[pixel] = (dcpI32)(frames[pixel] & 0xFF);
    }
    vvcEncoded = DCP_NULL;
    status = ExampleVvcEncode(EXAMPLE_MP4_WIDTH, EXAMPLE_MP4_HEIGHT, pixels, 8.0, &vvcEncoded);
    if (status != DCP_OK)
    {
        return 1;
    }
    vvcDecoded = DCP_NULL;
    vvcWidth = 0;
    vvcHeight = 0;
    status = ExampleVvcDecode(DCP_BitOutputData(vvcEncoded), DCP_BitOutputSize(vvcEncoded),
                              &vvcWidth, &vvcHeight, &vvcDecoded, DCP_NULL);
    if (status != DCP_OK || vvcWidth != EXAMPLE_MP4_WIDTH || vvcHeight != EXAMPLE_MP4_HEIGHT)
    {
        return 1;
    }
    vvcPsnr = exampleNextGenPsnr(pixels, vvcDecoded, EXAMPLE_MP4_FRAME_SIZE);
    printf("Next-gen video: frames=8 MP4=%lu bytes exact=%s latent=%lu maxErr=%d grain=%lu "
           "VVC-PSNR=%.2f dB\n",
           (unsigned long)DCP_BitOutputSize(mp4Encoded), exact != 0 ? "true" : "false",
           (unsigned long)(EXAMPLE_MP4_FRAME_SIZE), maxError,
           (unsigned long)(EXAMPLE_MP4_FRAME_SIZE), vvcPsnr);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), vvcDecoded);
    DCP_DestroyBitOutput(vvcEncoded);
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), mp4Decoded);
    DCP_DestroyBitOutput(mp4Encoded);
    return exact != 0 ? 0 : 1;
}
