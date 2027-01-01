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

typedef struct DCP_LatentHyperprior
{
    double scale;
} DCP_LatentHyperprior;

DCP_Status DCP_LatentHyperpriorInit(DCP_LatentHyperprior *hyperprior, double scale);
double DCP_LatentHyperpriorScale(const DCP_LatentHyperprior *hyperprior);
DCP_Status DCP_LatentHyperpriorWrite(const DCP_LatentHyperprior *hyperprior, DCP_BitOutput *output);
DCP_Status DCP_LatentHyperpriorRead(DCP_BitInput *input, DCP_LatentHyperprior *out);

DCP_END_EXTERN_C

#endif
