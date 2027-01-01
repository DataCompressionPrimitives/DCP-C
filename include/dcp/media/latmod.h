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

/**
 * @brief Entropy model vtable with alphabet size and probability callbacks.
 */
typedef struct DCP_LatentEntropyModel DCP_LatentEntropyModel;

/**
 * @brief Entropy model vtable with alphabet size and probability callbacks.
 */
struct DCP_LatentEntropyModel
{
    dcpI32 (*alphabetSize)(const DCP_LatentEntropyModel *model);
    double (*probability)(const DCP_LatentEntropyModel *model, dcpI32 symbol);
};

/**
 * @brief Reads the alphabet size from an entropy model vtable.
 * @param model Entropy model to query.
 * @param outAlphabetSize Receives the alphabet size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentEntropyModelGetAlphabetSize(const DCP_LatentEntropyModel *model,
                                                 dcpI32 *outAlphabetSize);
/**
 * @brief Reads a symbol probability from an entropy model vtable.
 * @param model Entropy model to query.
 * @param symbol Symbol to evaluate.
 * @param outProbability Receives the symbol probability.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentEntropyModelGetProbability(const DCP_LatentEntropyModel *model, dcpI32 symbol,
                                                double *outProbability);

DCP_END_EXTERN_C

#endif
