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

/**
 * @brief Quantizes latent residuals relative to predictions.
 * @param latents Latent values.
 * @param predictions Predicted values.
 * @param count Number of values.
 * @param stepSize Quantization step size.
 * @param residuals Receives quantized residuals.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentResidualCodecQuantizeResiduals(const double *latents,
                                                    const double *predictions, dcpSize count,
                                                    double stepSize, dcpI32 *residuals);
/**
 * @brief Reconstructs latent values from quantized residuals.
 * @param residuals Quantized residuals.
 * @param predictions Predicted values.
 * @param count Number of values.
 * @param stepSize Quantization step size.
 * @param values Receives reconstructed values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentResidualCodecReconstruct(const dcpI32 *residuals, const double *predictions,
                                              dcpSize count, double stepSize, double *values);
/**
 * @brief Writes latent residuals using a hyperprior entropy model.
 * @param output Destination bit output.
 * @param latents Latent values to encode.
 * @param predictions Predicted values.
 * @param count Number of values.
 * @param stepSize Quantization step size.
 * @param hyperprior Entropy hyperprior.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentResidualCodecWriteWithHyperprior(DCP_BitOutput *output, const double *latents,
                                                      const double *predictions, dcpSize count,
                                                      double stepSize,
                                                      const DCP_LatentHyperprior *hyperprior,
                                                      const DCP_Allocator *allocator);
/**
 * @brief Writes latent residuals using an entropy model interface.
 * @param output Destination bit output.
 * @param latents Latent values to encode.
 * @param predictions Predicted values.
 * @param count Number of values.
 * @param stepSize Quantization step size.
 * @param model Entropy model to use.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentResidualCodecWriteWithModel(DCP_BitOutput *output, const double *latents,
                                                 const double *predictions, dcpSize count,
                                                 double stepSize,
                                                 const DCP_LatentEntropyModel *model,
                                                 const DCP_Allocator *allocator);
/**
 * @brief Reads latent values using a hyperprior entropy model.
 * @param input Source bit input.
 * @param predictions Predicted values.
 * @param count Number of values.
 * @param values Receives reconstructed values.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentResidualCodecReadWithHyperprior(DCP_BitInput *input, const double *predictions,
                                                     dcpSize count, double *values,
                                                     const DCP_Allocator *allocator);
/**
 * @brief Reads latent values using an entropy model interface.
 * @param input Source bit input.
 * @param predictions Predicted values.
 * @param count Number of values.
 * @param model Entropy model to use.
 * @param values Receives reconstructed values.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentResidualCodecReadWithModel(DCP_BitInput *input, const double *predictions,
                                                dcpSize count, const DCP_LatentEntropyModel *model,
                                                double *values, const DCP_Allocator *allocator);
/**
 * @brief Writes quantized residuals using an entropy model interface.
 * @param output Destination bit output.
 * @param residuals Quantized residuals to encode.
 * @param count Number of values.
 * @param model Entropy model to use.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentResidualCodecWriteResiduals(DCP_BitOutput *output, const dcpI32 *residuals,
                                                 dcpSize count, const DCP_LatentEntropyModel *model,
                                                 const DCP_Allocator *allocator);
/**
 * @brief Reads quantized residuals using an entropy model interface.
 * @param input Source bit input.
 * @param model Entropy model to use.
 * @param residuals Receives decoded residuals.
 * @param capacity Capacity of the residuals array.
 * @param count Receives the number of residuals.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentResidualCodecReadResiduals(DCP_BitInput *input,
                                                const DCP_LatentEntropyModel *model,
                                                dcpI32 *residuals, dcpSize capacity, dcpSize *count,
                                                const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
