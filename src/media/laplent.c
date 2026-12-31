#include "dcp/media/laplent.h"

#include "mathutil.h"

struct DCP_LaplaceLatentEntropyModel
{
    DCP_LatentEntropyModel base;
    const DCP_Allocator *allocator;
    dcpI32 alphabetSize;
    double scale;
};

static dcpI32 dcpLaplaceLatentAlphabetSize(const DCP_LatentEntropyModel *model)
{
    const DCP_LaplaceLatentEntropyModel *laplace;

    laplace = (const DCP_LaplaceLatentEntropyModel *)model;
    return laplace->alphabetSize;
}

static double dcpLaplaceLatentProbability(const DCP_LatentEntropyModel *model, dcpI32 symbol)
{
    const DCP_LaplaceLatentEntropyModel *laplace;

    laplace = (const DCP_LaplaceLatentEntropyModel *)model;
    if (symbol < 0 || symbol >= laplace->alphabetSize)
    {
        return 0.0;
    }
    return dcpMediaExp(-(double)symbol / laplace->scale);
}

static dcpBool dcpLaplaceLatentScaleIsValid(double scale)
{
    if (!(scale > 0.0))
    {
        return DCP_FALSE;
    }
    return dcpMediaDoubleFinite(scale);
}

DCP_Status DCP_LaplaceLatentEntropyModelCreate(DCP_LaplaceLatentEntropyModel **out,
                                               dcpI32 alphabetSize, double scale,
                                               const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_LaplaceLatentEntropyModel *model;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (alphabetSize < 1 || !dcpLaplaceLatentScaleIsValid(scale))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    model = (DCP_LaplaceLatentEntropyModel *)DCP_AllocatorAllocate(
        selected, sizeof(DCP_LaplaceLatentEntropyModel));
    if (model == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    model->base.alphabetSize = dcpLaplaceLatentAlphabetSize;
    model->base.probability = dcpLaplaceLatentProbability;
    model->allocator = selected;
    model->alphabetSize = alphabetSize;
    model->scale = scale;
    *out = model;
    return DCP_OK;
}

DCP_Status DCP_LaplaceLatentEntropyModelCreateFromHyperprior(DCP_LaplaceLatentEntropyModel **out,
                                                             dcpI32 alphabetSize,
                                                             const DCP_LatentHyperprior *hyperprior,
                                                             const DCP_Allocator *allocator)
{
    if (hyperprior == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_LaplaceLatentEntropyModelCreate(out, alphabetSize, hyperprior->scale, allocator);
}

void DCP_LaplaceLatentEntropyModelDestroy(DCP_LaplaceLatentEntropyModel *model)
{
    if (model == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(model->allocator, model);
}

dcpI32 DCP_LaplaceLatentEntropyModelAlphabetSize(const DCP_LaplaceLatentEntropyModel *model)
{
    return model == DCP_NULL ? 0 : model->alphabetSize;
}

double DCP_LaplaceLatentEntropyModelProbability(const DCP_LaplaceLatentEntropyModel *model,
                                                dcpI32 symbol)
{
    if (model == DCP_NULL)
    {
        return 0.0;
    }
    return dcpLaplaceLatentProbability(&model->base, symbol);
}

DCP_LatentEntropyModel *DCP_LaplaceLatentEntropyModelInterface(DCP_LaplaceLatentEntropyModel *model)
{
    return model == DCP_NULL ? DCP_NULL : &model->base;
}

const DCP_LatentEntropyModel *
DCP_LaplaceLatentEntropyModelConstInterface(const DCP_LaplaceLatentEntropyModel *model)
{
    return model == DCP_NULL ? DCP_NULL : &model->base;
}
