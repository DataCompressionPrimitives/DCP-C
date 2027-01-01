#include "dcp/dcp.h"
#include "dcp/codes/dcb.h"
#include "dcp/codes/dcz.h"
#include "dcp/codes/dict.h"

#include <stdio.h>
#include <string.h>

#define SHARED_FRAME_SIZE 4096
#define SHARED_FRAME_COUNT 4
#define SHARED_UPDATE_WIDTH 24

static DCP_Status sharedEncode(dcpBool useDcz, const DCP_SharedDictionaryHint *hint,
                               const dcpU8 *inputData, dcpSize inputLength,
                               DCP_BitOutput **encodedOut)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_Status status;

    if (encodedOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *encodedOut = DCP_NULL;
    output = DCP_NULL;
    input = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_CreateByteArrayBitInput(&input, inputData, inputLength);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        return status;
    }
    if (useDcz != 0)
    {
        status = DCP_DczEncode(output, input, hint);
    }
    else
    {
        status = DCP_DcbEncode(output, input, hint);
    }
    DCP_DestroyBitInput(input);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        return status;
    }
    *encodedOut = output;
    return DCP_OK;
}

static DCP_Status sharedDecode(dcpBool useDcz, const DCP_SharedDictionaryHint *hint,
                               const DCP_BitOutput *encoded, dcpU8 *outputData,
                               dcpSize outputCapacity, dcpSize *outputLength)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_Status status;
    dcpSize length;

    if (outputLength == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outputLength = 0;
    input = DCP_NULL;
    output = DCP_NULL;
    status =
        DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded));
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
    if (status != DCP_OK)
    {
        DCP_DestroyBitInput(input);
        return status;
    }
    if (useDcz != 0)
    {
        status = DCP_DczDecode(input, output, hint);
    }
    else
    {
        status = DCP_DcbDecode(input, output, hint);
    }
    DCP_DestroyBitInput(input);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        length = DCP_BitOutputSize(output);
        if (length > outputCapacity)
        {
            status = DCP_ERROR_BUFFER_TOO_SMALL;
        }
        else
        {
            if (length != 0)
            {
                memcpy(outputData, DCP_BitOutputData(output), length);
            }
            *outputLength = length;
        }
    }
    DCP_DestroyBitOutput(output);
    return status;
}

int main(void)
{
    dcpU8 dictionary[SHARED_FRAME_SIZE];
    dcpU8 frames[SHARED_FRAME_COUNT][SHARED_FRAME_SIZE];
    dcpU8 residuals[SHARED_FRAME_COUNT][SHARED_FRAME_SIZE];
    dcpU8 decodedResidual[SHARED_FRAME_SIZE];
    dcpU8 reconstructed[SHARED_FRAME_SIZE];
    DCP_SharedDictionaryHint hint;
    DCP_Status status;
    dcpSize index;
    dcpSize frame;
    dcpSize offset;
    dcpSize start;
    dcpSize updateStart;
    dcpSize encodedBytes;
    dcpSize fullFrameEncodedBytes;
    dcpSize decodedLength;
    dcpSize rawFrameBytes;
    dcpSize wireBytes;
    int roundTrip;
    dcpI32 delta;
    dcpBool useDcz;
    DCP_BitOutput *encodedResidual;
    DCP_BitOutput *encodedFull;
    dcpSize encodedResidualLength;
    dcpSize encodedFullLength;

    for (index = 0; index < SHARED_FRAME_SIZE; index++)
    {
        dictionary[index] = (dcpU8)(40 + (index % 16U) * 3U);
    }
    memset(residuals, 0, sizeof(residuals));
    updateStart = SHARED_FRAME_SIZE - SHARED_UPDATE_WIDTH;
    for (frame = 0; frame < SHARED_FRAME_COUNT; frame++)
    {
        memcpy(frames[frame], dictionary, SHARED_FRAME_SIZE);
        start = (frame * 53U) % (updateStart + 1U);
        for (offset = 0; offset < SHARED_UPDATE_WIDTH; offset++)
        {
            index = start + offset;
            delta = (dcpI32)(((index * 3U + frame) % 7U)) - 3;
            frames[frame][index] = (dcpU8)(dictionary[index] + (dcpU8)delta);
            residuals[frame][index] = (dcpU8)delta;
        }
    }
    status = DCP_SharedDictionaryHintInit(&hint, dictionary, SHARED_FRAME_SIZE, SHARED_FRAME_SIZE);
    if (status != DCP_OK)
    {
        return 1;
    }
    encodedBytes = 0;
    fullFrameEncodedBytes = 0;
    roundTrip = 1;
    for (frame = 0; frame < SHARED_FRAME_COUNT; frame++)
    {
        useDcz = (frame & 1U) == 0U ? DCP_TRUE : DCP_FALSE;
        encodedResidual = DCP_NULL;
        status = sharedEncode(useDcz, &hint, residuals[frame], SHARED_FRAME_SIZE, &encodedResidual);
        if (status != DCP_OK)
        {
            return 1;
        }
        encodedResidualLength = DCP_BitOutputSize(encodedResidual);
        encodedBytes += encodedResidualLength;
        encodedFull = DCP_NULL;
        status = sharedEncode(useDcz, &hint, frames[frame], SHARED_FRAME_SIZE, &encodedFull);
        if (status != DCP_OK)
        {
            DCP_DestroyBitOutput(encodedResidual);
            return 1;
        }
        encodedFullLength = DCP_BitOutputSize(encodedFull);
        fullFrameEncodedBytes += encodedFullLength;
        decodedLength = 0;
        status = sharedDecode(useDcz, &hint, encodedResidual, decodedResidual, SHARED_FRAME_SIZE,
                              &decodedLength);
        if (status != DCP_OK)
        {
            DCP_DestroyBitOutput(encodedFull);
            DCP_DestroyBitOutput(encodedResidual);
            return 1;
        }
        if (decodedLength != SHARED_FRAME_SIZE)
        {
            roundTrip = 0;
        }
        else
        {
            for (index = 0; index < SHARED_FRAME_SIZE; index++)
            {
                reconstructed[index] = (dcpU8)(dictionary[index] + decodedResidual[index]);
            }
            if (memcmp(reconstructed, frames[frame], SHARED_FRAME_SIZE) != 0)
            {
                roundTrip = 0;
            }
        }
        DCP_DestroyBitOutput(encodedFull);
        DCP_DestroyBitOutput(encodedResidual);
    }
    rawFrameBytes = SHARED_FRAME_COUNT * SHARED_FRAME_SIZE;
    wireBytes = SHARED_FRAME_SIZE + encodedBytes;
    printf("Shared-dictionary telemetry: dictionary=%lu bytes frames=%lu raw=%lu "
           "residualFrames=%lu fullFrames=%lu wire=%lu exact=%s\n",
           (unsigned long)SHARED_FRAME_SIZE, (unsigned long)SHARED_FRAME_COUNT,
           (unsigned long)rawFrameBytes, (unsigned long)encodedBytes,
           (unsigned long)fullFrameEncodedBytes, (unsigned long)wireBytes,
           roundTrip != 0 ? "true" : "false");
    DCP_SharedDictionaryHintDestroy(&hint);
    return roundTrip != 0 ? 0 : 1;
}
