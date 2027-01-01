#include "mp4bpc.h"

#include <string.h>

#define EXAMPLE_MP4_TYPE_I 0
#define EXAMPLE_MP4_TYPE_P 1
#define EXAMPLE_MP4_TYPE_B 2
#define EXAMPLE_MP4_NONE ((dcpU64)0xFFFFFFFFU)

static const dcpU8 exampleMp4Magic[9] = {'D', 'C', 'P', 'M', 'P', '4', 'B', 'P', 1};

static DCP_Status exampleMp4WriteHeader(DCP_BitOutput *output, dcpI32 displayIndex, dcpI32 type,
                                        dcpI32 dx, dcpI32 dy, dcpI32 selector, dcpU64 referenceA,
                                        dcpU64 referenceB, dcpSize payloadLength)
{
    DCP_Status status;
    dcpU32 dxByte;
    dcpU32 dyByte;

    dxByte = (dcpU32)((dx + 128) & 0xFF);
    dyByte = (dcpU32)((dy + 128) & 0xFF);
    status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)(dcpU32)displayIndex);
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)(dcpU32)type);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)dxByte);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)dyByte);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)(dcpU32)selector);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, referenceA);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, referenceB);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)payloadLength);
    }
    return status;
}

static dcpI64 exampleMp4AbsoluteSum(const dcpU8 *values, dcpSize count)
{
    dcpSize index;
    dcpI64 sum;
    dcpI32 signedValue;

    sum = 0;
    for (index = 0; index < count; index++)
    {
        signedValue = (dcpI32)(dcpI8)values[index];
        if (signedValue < 0)
        {
            signedValue = -signedValue;
        }
        sum += (dcpI64)signedValue;
    }
    return sum;
}

static DCP_Status exampleMp4EncodeI(const dcpU8 *frame, dcpI32 displayIndex, DCP_BitOutput *output)
{
    DCP_BitOutput *payload;
    DCP_BitInput *input;
    DCP_Status status;
    const dcpU8 *data;
    dcpSize length;

    payload = DCP_NULL;
    input = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&payload, DCP_NULL);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_CreateByteArrayBitInput(&input, frame, (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(payload);
        return status;
    }
    status = DCP_LzEncode(payload, input, (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
    DCP_DestroyBitInput(input);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(payload);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(payload);
        return status;
    }
    data = DCP_BitOutputData(payload);
    length = DCP_BitOutputSize(payload);
    status = exampleMp4WriteHeader(output, displayIndex, EXAMPLE_MP4_TYPE_I, 0, 0, 0,
                                   EXAMPLE_MP4_NONE, EXAMPLE_MP4_NONE, length);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, data, length);
    }
    DCP_DestroyBitOutput(payload);
    return status;
}

static DCP_Status exampleMp4EncodeP(const dcpU8 *current, const dcpU8 *reference,
                                    dcpI32 referenceDisplayIndex, dcpI32 displayIndex,
                                    DCP_BitOutput *output)
{
    dcpU8 residual[EXAMPLE_MP4_FRAME_SIZE];
    dcpI32 dx;
    dcpI32 dy;
    dcpI64 sad;
    DCP_BitInput *input;
    DCP_BitOutput *payload;
    DCP_Status status;
    const dcpU8 *data;
    dcpSize length;

    input = DCP_NULL;
    payload = DCP_NULL;
    memset(residual, 0, sizeof(residual));
    status = DCP_MotionFindBest(reference, current, EXAMPLE_MP4_WIDTH, EXAMPLE_MP4_HEIGHT, 4, &dx,
                                &dy, &sad);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_MotionResidual(reference, current, EXAMPLE_MP4_WIDTH, EXAMPLE_MP4_HEIGHT, dx, dy,
                                residual);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_CreateByteArrayBitOutput(&payload, DCP_NULL);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_CreateByteArrayBitInput(&input, residual, sizeof(residual));
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(payload);
        return status;
    }
    status = DCP_RangeEncode(payload, input, sizeof(residual));
    DCP_DestroyBitInput(input);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(payload);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(payload);
        return status;
    }
    data = DCP_BitOutputData(payload);
    length = DCP_BitOutputSize(payload);
    status = exampleMp4WriteHeader(output, displayIndex, EXAMPLE_MP4_TYPE_P, dx, dy, 0,
                                   (dcpU64)(dcpU32)referenceDisplayIndex, EXAMPLE_MP4_NONE, length);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, data, length);
    }
    DCP_DestroyBitOutput(payload);
    return status;
}

static DCP_Status exampleMp4EncodeB(const dcpU8 *current, const dcpU8 *pastReference,
                                    const dcpU8 *futureReference, dcpI32 pastIndex,
                                    dcpI32 futureIndex, dcpI32 displayIndex, DCP_BitOutput *output)
{
    dcpU8 pastResidual[EXAMPLE_MP4_FRAME_SIZE];
    dcpU8 futureResidual[EXAMPLE_MP4_FRAME_SIZE];
    dcpI32 pastDx;
    dcpI32 pastDy;
    dcpI32 futureDx;
    dcpI32 futureDy;
    dcpI64 sad;
    dcpBool usePast;
    const dcpU8 *residual;
    dcpI32 dx;
    dcpI32 dy;
    DCP_BitInput *input;
    DCP_BitOutput *payload;
    DCP_Status status;
    const dcpU8 *data;
    dcpSize length;

    input = DCP_NULL;
    payload = DCP_NULL;
    memset(pastResidual, 0, sizeof(pastResidual));
    memset(futureResidual, 0, sizeof(futureResidual));
    status = DCP_MotionFindBest(pastReference, current, EXAMPLE_MP4_WIDTH, EXAMPLE_MP4_HEIGHT, 4,
                                &pastDx, &pastDy, &sad);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_MotionFindBest(futureReference, current, EXAMPLE_MP4_WIDTH, EXAMPLE_MP4_HEIGHT, 4,
                                &futureDx, &futureDy, &sad);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_MotionResidual(pastReference, current, EXAMPLE_MP4_WIDTH, EXAMPLE_MP4_HEIGHT,
                                pastDx, pastDy, pastResidual);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_MotionResidual(futureReference, current, EXAMPLE_MP4_WIDTH, EXAMPLE_MP4_HEIGHT,
                                futureDx, futureDy, futureResidual);
    if (status != DCP_OK)
    {
        return status;
    }
    usePast = exampleMp4AbsoluteSum(pastResidual, sizeof(pastResidual)) <=
                      exampleMp4AbsoluteSum(futureResidual, sizeof(futureResidual))
                  ? DCP_TRUE
                  : DCP_FALSE;
    if (usePast != 0)
    {
        residual = pastResidual;
        dx = pastDx;
        dy = pastDy;
    }
    else
    {
        residual = futureResidual;
        dx = futureDx;
        dy = futureDy;
    }
    status = DCP_CreateByteArrayBitOutput(&payload, DCP_NULL);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_CreateByteArrayBitInput(&input, residual, (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(payload);
        return status;
    }
    status = DCP_RangeEncode(payload, input, (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
    DCP_DestroyBitInput(input);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(payload);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(payload);
        return status;
    }
    data = DCP_BitOutputData(payload);
    length = DCP_BitOutputSize(payload);
    status = exampleMp4WriteHeader(output, displayIndex, EXAMPLE_MP4_TYPE_B, dx, dy,
                                   usePast != 0 ? 0 : 1, (dcpU64)(dcpU32)pastIndex,
                                   (dcpU64)(dcpU32)futureIndex, length);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, data, length);
    }
    DCP_DestroyBitOutput(payload);
    return status;
}

DCP_Status ExampleMp4SampleFrame(dcpI32 frameIndex, dcpU8 *frame, dcpSize capacity)
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 shiftX;
    dcpI32 shiftY;
    dcpI32 sx;
    dcpI32 sy;
    dcpI32 checker;
    dcpI32 value;

    if (frame == DCP_NULL || capacity < (dcpSize)EXAMPLE_MP4_FRAME_SIZE)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    shiftX = frameIndex * 3;
    shiftY = frameIndex * 2;
    for (y = 0; y < EXAMPLE_MP4_HEIGHT; y++)
    {
        for (x = 0; x < EXAMPLE_MP4_WIDTH; x++)
        {
            sx = x + shiftX;
            sy = y + shiftY;
            checker = ((sx / 8) + (sy / 8)) & 1;
            if (checker == 0)
            {
                value = 40 + (sx * 3 + sy * 2) % 120;
            }
            else
            {
                value = 180 + (sx + sy) % 50;
            }
            frame[(dcpSize)y * EXAMPLE_MP4_WIDTH + (dcpSize)x] = (dcpU8)(value & 0xFF);
        }
    }
    return DCP_OK;
}

DCP_Status ExampleMp4Encode(const dcpU8 *frames, dcpSize frameCount, DCP_BitOutput **encodedOut)
{
    DCP_BitOutput *output;
    DCP_Status status;
    dcpSize start;
    const dcpU8 *past;
    const dcpU8 *future;

    if (encodedOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *encodedOut = DCP_NULL;
    if (frames == DCP_NULL && frameCount != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (frameCount % 4 != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    output = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBytes(output, exampleMp4Magic, sizeof(exampleMp4Magic));
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 16U, (dcpU64)EXAMPLE_MP4_WIDTH);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 16U, (dcpU64)EXAMPLE_MP4_HEIGHT);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 16U, (dcpU64)frameCount);
    }
    for (start = 0; status == DCP_OK && start + 4 <= frameCount; start += 4)
    {
        past = frames + start * (dcpSize)EXAMPLE_MP4_FRAME_SIZE;
        future = frames + (start + 3) * (dcpSize)EXAMPLE_MP4_FRAME_SIZE;
        status = exampleMp4EncodeI(frames + start * (dcpSize)EXAMPLE_MP4_FRAME_SIZE, (dcpI32)start,
                                   output);
        if (status == DCP_OK)
        {
            status = exampleMp4EncodeP(frames + (start + 3) * (dcpSize)EXAMPLE_MP4_FRAME_SIZE, past,
                                       (dcpI32)start, (dcpI32)(start + 3), output);
        }
        if (status == DCP_OK)
        {
            status = exampleMp4EncodeB(frames + (start + 1) * (dcpSize)EXAMPLE_MP4_FRAME_SIZE, past,
                                       future, (dcpI32)start, (dcpI32)(start + 3),
                                       (dcpI32)(start + 1), output);
        }
        if (status == DCP_OK)
        {
            status = exampleMp4EncodeB(frames + (start + 2) * (dcpSize)EXAMPLE_MP4_FRAME_SIZE, past,
                                       future, (dcpI32)start, (dcpI32)(start + 3),
                                       (dcpI32)(start + 2), output);
        }
    }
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

static DCP_Status exampleMp4ReadUnsigned(DCP_BitInput *input, dcpU32 bits, dcpU64 *value)
{
    return DCP_UnsignedIntegerRead(input, bits, value);
}

DCP_Status ExampleMp4Decode(const dcpU8 *encoded, dcpSize encodedLength, dcpU8 **framesOut,
                            dcpSize *frameCountOut, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_BitInput *payloadInput;
    DCP_Status status;
    dcpU8 magic[9];
    dcpU64 widthValue;
    dcpU64 heightValue;
    dcpU64 frameCountValue;
    dcpU64 displayValue;
    dcpU64 typeValue;
    dcpU64 dxValue;
    dcpU64 dyValue;
    dcpU64 selectorValue;
    dcpU64 refAValue;
    dcpU64 refBValue;
    dcpU64 payloadValue;
    dcpU8 *frames;
    dcpU8 *decoded;
    dcpU8 *payload;
    dcpSize frameCount;
    dcpSize decodedFrames;
    dcpSize displayIndex;
    dcpSize payloadLength;
    dcpSize referenceIndex;
    dcpSize index;
    dcpU32 type;
    dcpI32 dx;
    dcpI32 dy;
    const dcpU8 *reference;
    dcpU8 *destination;

    if (framesOut == DCP_NULL || frameCountOut == DCP_NULL || encoded == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *framesOut = DCP_NULL;
    *frameCountOut = 0;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    if (selected == DCP_NULL || selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    input = DCP_NULL;
    status = DCP_CreateByteArrayBitInput(&input, encoded, encodedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBytes(input, magic, sizeof(magic));
    if (status == DCP_OK && memcmp(magic, exampleMp4Magic, sizeof(magic)) != 0)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        status = exampleMp4ReadUnsigned(input, 16U, &widthValue);
    }
    if (status == DCP_OK)
    {
        status = exampleMp4ReadUnsigned(input, 16U, &heightValue);
    }
    if (status == DCP_OK)
    {
        status = exampleMp4ReadUnsigned(input, 16U, &frameCountValue);
    }
    if (status == DCP_OK &&
        (widthValue != (dcpU64)EXAMPLE_MP4_WIDTH || heightValue != (dcpU64)EXAMPLE_MP4_HEIGHT ||
         frameCountValue == 0 || frameCountValue > 65535U))
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitInput(input);
        return status;
    }
    frameCount = (dcpSize)frameCountValue;
    if (frameCount > ((dcpSize)-1) / (dcpSize)EXAMPLE_MP4_FRAME_SIZE)
    {
        DCP_DestroyBitInput(input);
        return DCP_ERROR_OVERFLOW;
    }
    frames = (dcpU8 *)DCP_AllocatorAllocate(selected, frameCount * (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
    decoded = (dcpU8 *)DCP_AllocatorAllocate(selected, frameCount);
    if (frames == DCP_NULL || decoded == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, frames);
        DCP_AllocatorDeallocate(selected, decoded);
        DCP_DestroyBitInput(input);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < frameCount; index++)
    {
        decoded[index] = 0;
    }
    decodedFrames = 0;
    payload = DCP_NULL;
    output = DCP_NULL;
    payloadInput = DCP_NULL;
    while (status == DCP_OK && decodedFrames < frameCount)
    {
        status = exampleMp4ReadUnsigned(input, 32U, &displayValue);
        if (status == DCP_OK)
        {
            status = exampleMp4ReadUnsigned(input, 8U, &typeValue);
        }
        if (status == DCP_OK)
        {
            status = exampleMp4ReadUnsigned(input, 8U, &dxValue);
        }
        if (status == DCP_OK)
        {
            status = exampleMp4ReadUnsigned(input, 8U, &dyValue);
        }
        if (status == DCP_OK)
        {
            status = exampleMp4ReadUnsigned(input, 8U, &selectorValue);
        }
        if (status == DCP_OK)
        {
            status = exampleMp4ReadUnsigned(input, 32U, &refAValue);
        }
        if (status == DCP_OK)
        {
            status = exampleMp4ReadUnsigned(input, 32U, &refBValue);
        }
        if (status == DCP_OK)
        {
            status = exampleMp4ReadUnsigned(input, 32U, &payloadValue);
        }
        if (status != DCP_OK)
        {
            break;
        }
        displayIndex = (dcpSize)displayValue;
        if (displayIndex >= frameCount || decoded[displayIndex] != 0)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        if (payloadValue > (dcpU64)encodedLength + 65536U)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        payloadLength = (dcpSize)payloadValue;
        payload = (dcpU8 *)DCP_AllocatorAllocate(selected, payloadLength == 0 ? 1 : payloadLength);
        if (payload == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
            break;
        }
        status = DCP_BitInputReadBytes(input, payload, payloadLength);
        if (status != DCP_OK)
        {
            break;
        }
        type = (dcpU32)typeValue;
        dx = (dcpI32)dxValue - 128;
        dy = (dcpI32)dyValue - 128;
        destination = frames + displayIndex * (dcpSize)EXAMPLE_MP4_FRAME_SIZE;
        output = DCP_NULL;
        payloadInput = DCP_NULL;
        status = DCP_CreateByteArrayBitInput(&payloadInput, payload, payloadLength);
        if (status == DCP_OK)
        {
            status = DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
        }
        if (status != DCP_OK)
        {
            DCP_DestroyBitInput(payloadInput);
            DCP_DestroyBitOutput(output);
            break;
        }
        if (type == (dcpU32)EXAMPLE_MP4_TYPE_I)
        {
            status = DCP_LzDecode(payloadInput, output, (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputFlushBits(output);
            }
            if (status == DCP_OK && DCP_BitOutputSize(output) != (dcpSize)EXAMPLE_MP4_FRAME_SIZE)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            if (status == DCP_OK)
            {
                memcpy(destination, DCP_BitOutputData(output), (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
            }
        }
        else if (type == (dcpU32)EXAMPLE_MP4_TYPE_P || type == (dcpU32)EXAMPLE_MP4_TYPE_B)
        {
            if (type == (dcpU32)EXAMPLE_MP4_TYPE_P)
            {
                referenceIndex = (dcpSize)refAValue;
            }
            else
            {
                referenceIndex = selectorValue == 0 ? (dcpSize)refAValue : (dcpSize)refBValue;
            }
            if (referenceIndex >= frameCount || decoded[referenceIndex] == 0)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            else
            {
                reference = frames + referenceIndex * (dcpSize)EXAMPLE_MP4_FRAME_SIZE;
                status = DCP_RangeDecode(payloadInput, output, (dcpSize)EXAMPLE_MP4_FRAME_SIZE);
                if (status == DCP_OK)
                {
                    status = DCP_BitOutputFlushBits(output);
                }
                if (status == DCP_OK &&
                    DCP_BitOutputSize(output) != (dcpSize)EXAMPLE_MP4_FRAME_SIZE)
                {
                    status = DCP_ERROR_MALFORMED_INPUT;
                }
                if (status == DCP_OK)
                {
                    status = DCP_MotionReconstruct(reference, DCP_BitOutputData(output),
                                                   EXAMPLE_MP4_WIDTH, EXAMPLE_MP4_HEIGHT, dx, dy,
                                                   destination);
                }
            }
        }
        else
        {
            status = DCP_ERROR_MALFORMED_INPUT;
        }
        DCP_DestroyBitInput(payloadInput);
        DCP_DestroyBitOutput(output);
        DCP_AllocatorDeallocate(selected, payload);
        payload = DCP_NULL;
        if (status != DCP_OK)
        {
            break;
        }
        decoded[displayIndex] = 1;
        decodedFrames++;
    }
    if (payload != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, payload);
    }
    DCP_DestroyBitInput(input);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, frames);
        DCP_AllocatorDeallocate(selected, decoded);
        return status;
    }
    DCP_AllocatorDeallocate(selected, decoded);
    *framesOut = frames;
    *frameCountOut = frameCount;
    return DCP_OK;
}