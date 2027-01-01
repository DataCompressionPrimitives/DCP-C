/*!
 * @file dcp/media/latres.h
 * @brief Latent residual coding helpers.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_LATRES_H
#define DCP_MEDIA_LATRES_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "latmod.h"
#include "lathyp.h"

/*!
 * The arithmetic coder is the same 32-bit range coder used by the reference
 * (carry-free low/high with 32 trailing zero bits). Bitstreams are identical
 * to the reference for identical model weights. Quantization dequantization
 * is double precision; reconstruction error is at most stepSize / 2 plus
 * floating-point rounding (tests allow 1e-9 beyond the half step).
 */

DCP_BEGIN_EXTERN_C

DCP_Status DCP_LatentResidualCodecQuantizeResiduals(const double *latents,
                                                    const double *predictions, dcpSize count,
                                                    double stepSize, dcpI32 *residuals);
DCP_Status DCP_LatentResidualCodecReconstruct(const dcpI32 *residuals, const double *predictions,
                                              dcpSize count, double stepSize, double *values);
DCP_Status DCP_LatentResidualCodecWriteWithHyperprior(DCP_BitOutput *output, const double *latents,
                                                      const double *predictions, dcpSize count,
                                                      double stepSize,
                                                      const DCP_LatentHyperprior *hyperprior,
                                                      const DCP_Allocator *allocator);
DCP_Status DCP_LatentResidualCodecWriteWithModel(DCP_BitOutput *output, const double *latents,
                                                 const double *predictions, dcpSize count,
                                                 double stepSize,
                                                 const DCP_LatentEntropyModel *model,
                                                 const DCP_Allocator *allocator);
DCP_Status DCP_LatentResidualCodecReadWithHyperprior(DCP_BitInput *input, const double *predictions,
                                                     dcpSize count, double *values,
                                                     const DCP_Allocator *allocator);
DCP_Status DCP_LatentResidualCodecReadWithModel(DCP_BitInput *input, const double *predictions,
                                                dcpSize count, const DCP_LatentEntropyModel *model,
                                                double *values, const DCP_Allocator *allocator);
DCP_Status DCP_LatentResidualCodecWriteResiduals(DCP_BitOutput *output, const dcpI32 *residuals,
                                                 dcpSize count, const DCP_LatentEntropyModel *model,
                                                 const DCP_Allocator *allocator);
DCP_Status DCP_LatentResidualCodecReadResiduals(DCP_BitInput *input,
                                                const DCP_LatentEntropyModel *model,
                                                dcpI32 *residuals, dcpSize capacity, dcpSize *count,
                                                const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
