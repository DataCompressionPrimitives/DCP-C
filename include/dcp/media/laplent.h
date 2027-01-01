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

/**
 * @brief Opaque Laplace latent entropy model.
 */
typedef struct DCP_LaplaceLatentEntropyModel DCP_LaplaceLatentEntropyModel;

/**
 * @brief Creates a Laplace latent entropy model with a scale.
 * @param out Receives the new model.
 * @param alphabetSize Number of alphabet symbols.
 * @param scale Laplace scale parameter.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LaplaceLatentEntropyModelCreate(DCP_LaplaceLatentEntropyModel **out,
                                               dcpI32 alphabetSize, double scale,
                                               const DCP_Allocator *allocator);
/**
 * @brief Creates a Laplace latent entropy model from a hyperprior.
 * @param out Receives the new model.
 * @param alphabetSize Number of alphabet symbols.
 * @param hyperprior Hyperprior supplying the scale.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LaplaceLatentEntropyModelCreateFromHyperprior(DCP_LaplaceLatentEntropyModel **out,
                                                             dcpI32 alphabetSize,
                                                             const DCP_LatentHyperprior *hyperprior,
                                                             const DCP_Allocator *allocator);
/**
 * @brief Destroys a Laplace latent entropy model.
 * @param model Model to destroy.
 */
void DCP_LaplaceLatentEntropyModelDestroy(DCP_LaplaceLatentEntropyModel *model);
/**
 * @brief Returns the alphabet size of a Laplace entropy model.
 * @param model Model to inspect.
 * @return Alphabet size of the model.
 */
dcpI32 DCP_LaplaceLatentEntropyModelAlphabetSize(const DCP_LaplaceLatentEntropyModel *model);
/**
 * @brief Returns the probability of a symbol under a Laplace entropy model.
 * @param model Model to inspect.
 * @param symbol Symbol to evaluate.
 * @return Probability of the symbol.
 */
double DCP_LaplaceLatentEntropyModelProbability(const DCP_LaplaceLatentEntropyModel *model,
                                                dcpI32 symbol);
/**
 * @brief Returns the mutable entropy model interface for a Laplace model.
 * @param model Model to expose.
 */
DCP_LatentEntropyModel *
DCP_LaplaceLatentEntropyModelInterface(DCP_LaplaceLatentEntropyModel *model);
/**
 * @brief Returns the const entropy model interface for a Laplace model.
 * @param model Model to expose.
 */
const DCP_LatentEntropyModel *
DCP_LaplaceLatentEntropyModelConstInterface(const DCP_LaplaceLatentEntropyModel *model);

DCP_END_EXTERN_C

#endif
