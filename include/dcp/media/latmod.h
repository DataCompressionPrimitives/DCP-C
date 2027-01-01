/*!
 * @file dcp/media/latmod.h
 * @brief Latent modulation model helpers.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_LATMOD_H
#define DCP_MEDIA_LATMOD_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_LatentEntropyModel DCP_LatentEntropyModel;

struct DCP_LatentEntropyModel
{
    dcpI32 (*alphabetSize)(const DCP_LatentEntropyModel *model);
    double (*probability)(const DCP_LatentEntropyModel *model, dcpI32 symbol);
};

DCP_Status DCP_LatentEntropyModelGetAlphabetSize(const DCP_LatentEntropyModel *model,
                                                 dcpI32 *outAlphabetSize);
DCP_Status DCP_LatentEntropyModelGetProbability(const DCP_LatentEntropyModel *model, dcpI32 symbol,
                                                double *outProbability);

DCP_END_EXTERN_C

#endif
