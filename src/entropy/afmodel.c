#include "dcp/entropy/afmodel.h"

#include "dcp/entropy/ansfreq.h"

struct DCP_AdaptiveFrequencyModel
{
    const DCP_Allocator *allocator;
    dcpU32 frequencies[DCP_ANS_SYMBOL_COUNT];
    dcpU64 total;
};

DCP_Status DCP_AdaptiveFrequencyModelCreate(DCP_AdaptiveFrequencyModel **out,
                                            const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_AdaptiveFrequencyModel *model;
    dcpU32 symbol;
    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    model = (DCP_AdaptiveFrequencyModel *)DCP_AllocatorAllocate(selected,
                                                                sizeof(DCP_AdaptiveFrequencyModel));
    if (model == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    model->allocator = selected;
    model->total = 0;
    for (symbol = 0; symbol < 256U; symbol++)
    {
        model->frequencies[symbol] = 1;
        model->total += 1;
    }
    *out = model;
    return DCP_OK;
}

void DCP_AdaptiveFrequencyModelDestroy(DCP_AdaptiveFrequencyModel *model)
{
    if (model != DCP_NULL)
    {
        DCP_AllocatorDeallocate(model->allocator, model);
    }
}

dcpU64 DCP_AdaptiveFrequencyModelTotal(const DCP_AdaptiveFrequencyModel *model)
{
    return model == DCP_NULL ? 0 : model->total;
}

dcpU32 DCP_AdaptiveFrequencyModelFrequency(const DCP_AdaptiveFrequencyModel *model, dcpU32 symbol)
{
    if (model == DCP_NULL || symbol >= 256U)
    {
        return 0;
    }
    return model->frequencies[symbol];
}

dcpU64 DCP_AdaptiveFrequencyModelCumulative(const DCP_AdaptiveFrequencyModel *model, dcpU32 symbol)
{
    dcpU64 sum;
    dcpU32 index;
    if (model == DCP_NULL || symbol > 256U)
    {
        return 0;
    }
    sum = 0;
    for (index = 0; index < symbol; index++)
    {
        sum += model->frequencies[index];
    }
    return sum;
}

DCP_Status DCP_AdaptiveFrequencyModelSymbolFor(const DCP_AdaptiveFrequencyModel *model,
                                               dcpU64 value, dcpU32 *symbol)
{
    dcpU64 cumulative;
    dcpU32 index;
    if (model == DCP_NULL || symbol == DCP_NULL || value >= model->total)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    cumulative = 0;
    for (index = 0; index < 256U; index++)
    {
        cumulative += model->frequencies[index];
        if (value < cumulative)
        {
            *symbol = index;
            return DCP_OK;
        }
    }
    return DCP_ERROR_INVALID_ARGUMENT;
}

DCP_Status DCP_AdaptiveFrequencyModelUpdate(DCP_AdaptiveFrequencyModel *model, dcpU32 symbol)
{
    dcpU32 index;
    if (model == DCP_NULL || symbol >= 256U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    model->frequencies[symbol]++;
    model->total++;
    if (model->total >= 32768U)
    {
        model->total = 0;
        for (index = 0; index < 256U; index++)
        {
            model->frequencies[index] = (model->frequencies[index] + 1U) >> 1;
            model->total += model->frequencies[index];
        }
    }
    return DCP_OK;
}
