#include "dcp/codes/chain.h"

#include "dcp/io/bytearr.h"

#include <string.h>

typedef DCP_Status (*dcpPipeActionFn)(void *context, DCP_BitOutput *output, DCP_BitInput *input,
                                      const void *hint);

typedef struct dcpTransformPipeContext
{
    const DCP_Transform *transform;
    dcpBool inverse;
} dcpTransformPipeContext;

typedef struct dcpCodecPipeContext
{
    const DCP_Codec *codec;
} dcpCodecPipeContext;

struct DCP_ChainedCodec
{
    const DCP_Allocator *allocator;
    DCP_Codec terminal;
    DCP_Transform *stages;
    dcpSize stageCount;
};

static DCP_Status dcpChainSelectAllocator(const DCP_Allocator *requested,
                                          const DCP_Allocator **selected)
{
    const DCP_Allocator *choice;

    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    choice = requested;
    if (choice == DCP_NULL)
    {
        choice = DCP_DefaultAllocator();
    }
    if (choice == DCP_NULL || choice->allocate == DCP_NULL || choice->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *selected = choice;
    return DCP_OK;
}

static DCP_Status dcpTransformPipeAction(void *context, DCP_BitOutput *output, DCP_BitInput *input,
                                         const void *hint)
{
    const dcpTransformPipeContext *pipeContext;

    pipeContext = (const dcpTransformPipeContext *)context;
    if (pipeContext->inverse)
    {
        return pipeContext->transform->inverse(pipeContext->transform->userData, output, input,
                                               hint);
    }
    return pipeContext->transform->forward(pipeContext->transform->userData, output, input, hint);
}

static DCP_Status dcpCodecDecodePipeAction(void *context, DCP_BitOutput *output,
                                           DCP_BitInput *input, const void *hint)
{
    const dcpCodecPipeContext *pipeContext;

    pipeContext = (const dcpCodecPipeContext *)context;
    return pipeContext->codec->decode(pipeContext->codec->userData, input, output, hint);
}

static DCP_Status dcpChainPipe(dcpPipeActionFn action, void *context, const void *hint,
                               const DCP_Allocator *allocator, DCP_BitInput *input,
                               DCP_BitOutput **ownedOutput, DCP_BitInput **ownedInput)
{
    DCP_BitOutput *tempOutput;
    DCP_BitInput *tempInput;
    DCP_Status status;

    *ownedOutput = DCP_NULL;
    *ownedInput = DCP_NULL;
    tempOutput = DCP_NULL;
    tempInput = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&tempOutput, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    status = action(context, tempOutput, input, hint);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(tempOutput);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(tempOutput);
        return status;
    }
    status = DCP_CreateByteArrayBitInput(&tempInput, DCP_BitOutputData(tempOutput),
                                         DCP_BitOutputSize(tempOutput));
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(tempOutput);
        return status;
    }
    *ownedOutput = tempOutput;
    *ownedInput = tempInput;
    return DCP_OK;
}

static void dcpChainReleasePipe(DCP_BitInput **ownedInput, DCP_BitOutput **ownedOutput)
{
    if (*ownedInput != DCP_NULL)
    {
        DCP_DestroyBitInput(*ownedInput);
        *ownedInput = DCP_NULL;
    }
    if (*ownedOutput != DCP_NULL)
    {
        DCP_DestroyBitOutput(*ownedOutput);
        *ownedOutput = DCP_NULL;
    }
}

DCP_Status DCP_ChainedCodecCreate(DCP_ChainedCodec **out, const DCP_Codec *terminal,
                                  const DCP_Transform *stages, dcpSize stageCount,
                                  const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_ChainedCodec *codec;
    dcpSize index;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = DCP_CodecValidate(terminal);
    if (status != DCP_OK)
    {
        return status;
    }
    if (stageCount != 0 && stages == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < stageCount; index++)
    {
        status = DCP_TransformValidate(&stages[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    status = dcpChainSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    codec = (DCP_ChainedCodec *)DCP_AllocatorAllocate(selected, sizeof(DCP_ChainedCodec));
    if (codec == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    codec->allocator = selected;
    codec->terminal = *terminal;
    codec->stages = DCP_NULL;
    codec->stageCount = stageCount;
    if (stageCount != 0)
    {
        if (stageCount > ((dcpSize)-1) / sizeof(DCP_Transform))
        {
            DCP_AllocatorDeallocate(selected, codec);
            return DCP_ERROR_OVERFLOW;
        }
        codec->stages =
            (DCP_Transform *)DCP_AllocatorAllocate(selected, stageCount * sizeof(DCP_Transform));
        if (codec->stages == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, codec);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        memcpy(codec->stages, stages, stageCount * sizeof(DCP_Transform));
    }
    *out = codec;
    return DCP_OK;
}

void DCP_ChainedCodecDestroy(DCP_ChainedCodec *codec)
{
    if (codec == DCP_NULL)
    {
        return;
    }
    if (codec->stages != DCP_NULL)
    {
        DCP_AllocatorDeallocate(codec->allocator, codec->stages);
    }
    DCP_AllocatorDeallocate(codec->allocator, codec);
}

DCP_Status DCP_ChainedCodecStageCount(const DCP_ChainedCodec *codec, dcpSize *count)
{
    if (codec == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *count = codec->stageCount;
    return DCP_OK;
}

DCP_Status DCP_ChainedCodecEncode(DCP_ChainedCodec *codec, DCP_BitOutput *output,
                                  DCP_BitInput *input, const void *hint)
{
    dcpTransformPipeContext context;
    DCP_BitInput *current;
    DCP_BitOutput *ownedOutput;
    DCP_BitInput *ownedInput;
    DCP_BitOutput *nextOutput;
    DCP_BitInput *nextInput;
    dcpSize index;
    DCP_Status status;

    if (codec == DCP_NULL || output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (codec->stageCount == 0)
    {
        return codec->terminal.encode(codec->terminal.userData, output, input, hint);
    }
    current = input;
    ownedOutput = DCP_NULL;
    ownedInput = DCP_NULL;
    for (index = 0; index < codec->stageCount; index++)
    {
        context.transform = &codec->stages[index];
        context.inverse = DCP_FALSE;
        status = dcpChainPipe(dcpTransformPipeAction, &context, hint, codec->allocator, current,
                              &nextOutput, &nextInput);
        if (status != DCP_OK)
        {
            dcpChainReleasePipe(&ownedInput, &ownedOutput);
            return status;
        }
        dcpChainReleasePipe(&ownedInput, &ownedOutput);
        ownedOutput = nextOutput;
        ownedInput = nextInput;
        current = ownedInput;
    }
    status = codec->terminal.encode(codec->terminal.userData, output, current, hint);
    dcpChainReleasePipe(&ownedInput, &ownedOutput);
    return status;
}

DCP_Status DCP_ChainedCodecDecode(DCP_ChainedCodec *codec, DCP_BitInput *input,
                                  DCP_BitOutput *output, const void *hint)
{
    dcpCodecPipeContext codecContext;
    dcpTransformPipeContext transformContext;
    DCP_BitInput *current;
    DCP_BitOutput *ownedOutput;
    DCP_BitInput *ownedInput;
    DCP_BitOutput *nextOutput;
    DCP_BitInput *nextInput;
    dcpSize index;
    DCP_Status status;

    if (codec == DCP_NULL || input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (codec->stageCount == 0)
    {
        return codec->terminal.decode(codec->terminal.userData, input, output, hint);
    }
    codecContext.codec = &codec->terminal;
    status = dcpChainPipe(dcpCodecDecodePipeAction, &codecContext, hint, codec->allocator, input,
                          &ownedOutput, &ownedInput);
    if (status != DCP_OK)
    {
        return status;
    }
    current = ownedInput;
    index = codec->stageCount;
    while (index > 1)
    {
        index--;
        transformContext.transform = &codec->stages[index];
        transformContext.inverse = DCP_TRUE;
        status = dcpChainPipe(dcpTransformPipeAction, &transformContext, hint, codec->allocator,
                              current, &nextOutput, &nextInput);
        if (status != DCP_OK)
        {
            dcpChainReleasePipe(&ownedInput, &ownedOutput);
            return status;
        }
        dcpChainReleasePipe(&ownedInput, &ownedOutput);
        ownedOutput = nextOutput;
        ownedInput = nextInput;
        current = ownedInput;
    }
    status = codec->stages[0].inverse(codec->stages[0].userData, output, current, hint);
    dcpChainReleasePipe(&ownedInput, &ownedOutput);
    return status;
}
