/*!
 * @file dcp/media/lathyp.h
 * @brief Latent hyperprior model helpers.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_LATHYP_H
#define DCP_MEDIA_LATHYP_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Latent hyperprior with a single scale parameter.
 */
typedef struct DCP_LatentHyperprior
{
    double scale;
} DCP_LatentHyperprior;

/**
 * @brief Initializes a latent hyperprior with a scale.
 * @param hyperprior Hyperprior to initialize.
 * @param scale Laplace scale parameter.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentHyperpriorInit(DCP_LatentHyperprior *hyperprior, double scale);
/**
 * @brief Returns the scale of a latent hyperprior.
 * @param hyperprior Hyperprior to inspect.
 * @return Configured scale value.
 */
double DCP_LatentHyperpriorScale(const DCP_LatentHyperprior *hyperprior);
/**
 * @brief Writes a latent hyperprior to a bit output.
 * @param hyperprior Hyperprior to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentHyperpriorWrite(const DCP_LatentHyperprior *hyperprior, DCP_BitOutput *output);
/**
 * @brief Reads a latent hyperprior from a bit input.
 * @param input Source bit input.
 * @param out Receives the decoded hyperprior.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentHyperpriorRead(DCP_BitInput *input, DCP_LatentHyperprior *out);

DCP_END_EXTERN_C

#endif
