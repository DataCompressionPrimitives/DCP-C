/*!
 * @file dcp/media/laplent.h
 * @brief Latent entropy model helpers.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_LAPLENT_H
#define DCP_MEDIA_LAPLENT_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "latmod.h"
#include "lathyp.h"

/*!
 * Probabilities use a local range-reduced exp implementation (no libm).
 * Over the non-negative symbol range it agrees with IEEE exp to roughly
 * 1e-14 relative error; tests check probabilities at 1e-9..1e-12 tolerance.
 * The residual codec rounds probability * 1024 to integer weights, matching
 * the reference byte stream wherever that rounding is unambiguous.
 */

DCP_BEGIN_EXTERN_C

typedef struct DCP_LaplaceLatentEntropyModel DCP_LaplaceLatentEntropyModel;

DCP_Status DCP_LaplaceLatentEntropyModelCreate(DCP_LaplaceLatentEntropyModel **out,
                                               dcpI32 alphabetSize, double scale,
                                               const DCP_Allocator *allocator);
DCP_Status DCP_LaplaceLatentEntropyModelCreateFromHyperprior(DCP_LaplaceLatentEntropyModel **out,
                                                             dcpI32 alphabetSize,
                                                             const DCP_LatentHyperprior *hyperprior,
                                                             const DCP_Allocator *allocator);
void DCP_LaplaceLatentEntropyModelDestroy(DCP_LaplaceLatentEntropyModel *model);
dcpI32 DCP_LaplaceLatentEntropyModelAlphabetSize(const DCP_LaplaceLatentEntropyModel *model);
double DCP_LaplaceLatentEntropyModelProbability(const DCP_LaplaceLatentEntropyModel *model,
                                                dcpI32 symbol);
DCP_LatentEntropyModel *
DCP_LaplaceLatentEntropyModelInterface(DCP_LaplaceLatentEntropyModel *model);
const DCP_LatentEntropyModel *
DCP_LaplaceLatentEntropyModelConstInterface(const DCP_LaplaceLatentEntropyModel *model);

DCP_END_EXTERN_C

#endif
