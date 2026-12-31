#include "dcp/media/latmod.h"

DCP_Status DCP_LatentEntropyModelGetAlphabetSize(const DCP_LatentEntropyModel *model,
                                                 dcpI32 *outAlphabetSize)
{
    if (model == DCP_NULL || outAlphabetSize == DCP_NULL || model->alphabetSize == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outAlphabetSize = model->alphabetSize(model);
    return DCP_OK;
}

DCP_Status DCP_LatentEntropyModelGetProbability(const DCP_LatentEntropyModel *model, dcpI32 symbol,
                                                double *outProbability)
{
    if (model == DCP_NULL || outProbability == DCP_NULL || model->probability == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outProbability = model->probability(model, symbol);
    return DCP_OK;
}
