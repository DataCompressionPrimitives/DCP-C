#include "dcp/media/latres.h"

#include "dcp/media/laplent.h"
#include "dcp/prim/decimal.h"
#include "dcp/util/zigzag.h"

#include "mathutil.h"

#define DCP_LATRES_DEFAULT_ALPHABET_SIZE 256
#define DCP_LATRES_WEIGHT_SCALE 1024.0
#define DCP_LATRES_MAXIMUM_TOTAL_WEIGHT (((dcpU64)1) << 40)
#define DCP_LATRES_INT_MAX 2147483647U
#define DCP_LATRES_ARITH_MASK ((((dcpU64)1) << 32) - (dcpU64)1)
#define DCP_LATRES_ARITH_HALF (((dcpU64)1) << 31)
#define DCP_LATRES_ARITH_QUARTER (((dcpU64)1) << 30)
#define DCP_LATRES_ARITH_THREE_QUARTERS (DCP_LATRES_ARITH_QUARTER * 3U)

typedef struct dcpLatentArithEncoder
{
    DCP_BitOutput *output;
    dcpU64 low;
    dcpU64 high;
    dcpU32 pendingBits;
} dcpLatentArithEncoder;

typedef struct dcpLatentArithDecoder
{
    DCP_BitInput *input;
    dcpU64 low;
    dcpU64 high;
    dcpU64 code;
} dcpLatentArithDecoder;

static dcpBool dcpLatresStepValid(double stepSize)
{
    if (!(stepSize > 0.0))
    {
        return DCP_FALSE;
    }
    return dcpMediaDoubleFinite(stepSize);
}

static DCP_Status dcpLatresOutputPending(dcpLatentArithEncoder *encoder, dcpU8 bit)
{
    dcpU32 pending;
    DCP_Status status;

    for (pending = 0; pending < encoder->pendingBits; pending++)
    {
        status = DCP_BitOutputWriteBit(encoder->output, bit);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    encoder->pendingBits = 0;
    return DCP_OK;
}

static DCP_Status dcpLatresArithEncode(dcpLatentArithEncoder *encoder, dcpU64 symbolLow,
                                       dcpU64 symbolHigh, dcpU64 total)
{
    dcpU64 range;
    dcpU64 newLow;
    dcpU64 newHigh;
    DCP_Status status;

    range = encoder->high - encoder->low + 1U;
    newLow = encoder->low + (range * symbolLow) / total;
    newHigh = encoder->low + (range * symbolHigh) / total - 1U;
    encoder->low = newLow;
    encoder->high = newHigh;
    for (;;)
    {
        if (encoder->high < DCP_LATRES_ARITH_HALF)
        {
            status = DCP_BitOutputWriteBit(encoder->output, 0);
            if (status != DCP_OK)
            {
                return status;
            }
            status = dcpLatresOutputPending(encoder, 1);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        else if (encoder->low >= DCP_LATRES_ARITH_HALF)
        {
            status = DCP_BitOutputWriteBit(encoder->output, 1);
            if (status != DCP_OK)
            {
                return status;
            }
            status = dcpLatresOutputPending(encoder, 0);
            if (status != DCP_OK)
            {
                return status;
            }
            encoder->low -= DCP_LATRES_ARITH_HALF;
            encoder->high -= DCP_LATRES_ARITH_HALF;
        }
        else if (encoder->low >= DCP_LATRES_ARITH_QUARTER &&
                 encoder->high < DCP_LATRES_ARITH_THREE_QUARTERS)
        {
            encoder->pendingBits++;
            encoder->low -= DCP_LATRES_ARITH_QUARTER;
            encoder->high -= DCP_LATRES_ARITH_QUARTER;
        }
        else
        {
            break;
        }
        encoder->low = (encoder->low << 1) & DCP_LATRES_ARITH_MASK;
        encoder->high = ((encoder->high << 1) | 1U) & DCP_LATRES_ARITH_MASK;
    }
    return DCP_OK;
}

static DCP_Status dcpLatresArithFinish(dcpLatentArithEncoder *encoder)
{
    DCP_Status status;

    encoder->pendingBits++;
    if (encoder->low < DCP_LATRES_ARITH_QUARTER)
    {
        status = DCP_BitOutputWriteBit(encoder->output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
        return dcpLatresOutputPending(encoder, 1);
    }
    status = DCP_BitOutputWriteBit(encoder->output, 1);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpLatresOutputPending(encoder, 0);
}

static DCP_Status dcpLatresArithDecoderInit(dcpLatentArithDecoder *decoder, DCP_BitInput *input)
{
    dcpU32 bitIndex;
    dcpU8 bit;
    DCP_Status status;

    decoder->input = input;
    decoder->low = 0;
    decoder->high = DCP_LATRES_ARITH_MASK;
    decoder->code = 0;
    for (bitIndex = 0; bitIndex < 32U; bitIndex++)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        decoder->code = ((decoder->code << 1) | (dcpU64)bit) & DCP_LATRES_ARITH_MASK;
    }
    return DCP_OK;
}

static dcpBool dcpLatresArithDecoderValue(const dcpLatentArithDecoder *decoder, dcpU64 total,
                                          dcpU64 *value)
{
    dcpU64 range;

    if (decoder->code < decoder->low)
    {
        return DCP_FALSE;
    }
    range = decoder->high - decoder->low + 1U;
    *value = (((decoder->code - decoder->low + 1U) * total) - 1U) / range;
    return DCP_TRUE;
}

static DCP_Status dcpLatresArithDecoderUpdate(dcpLatentArithDecoder *decoder, dcpU64 symbolLow,
                                              dcpU64 symbolHigh, dcpU64 total)
{
    dcpU64 range;
    dcpU64 newLow;
    dcpU64 newHigh;
    dcpU8 bit;
    DCP_Status status;

    range = decoder->high - decoder->low + 1U;
    newLow = decoder->low + (range * symbolLow) / total;
    newHigh = decoder->low + (range * symbolHigh) / total - 1U;
    decoder->low = newLow;
    decoder->high = newHigh;
    for (;;)
    {
        if (decoder->high < DCP_LATRES_ARITH_HALF)
        {
        }
        else if (decoder->low >= DCP_LATRES_ARITH_HALF)
        {
            decoder->low -= DCP_LATRES_ARITH_HALF;
            decoder->high -= DCP_LATRES_ARITH_HALF;
            decoder->code -= DCP_LATRES_ARITH_HALF;
        }
        else if (decoder->low >= DCP_LATRES_ARITH_QUARTER &&
                 decoder->high < DCP_LATRES_ARITH_THREE_QUARTERS)
        {
            decoder->low -= DCP_LATRES_ARITH_QUARTER;
            decoder->high -= DCP_LATRES_ARITH_QUARTER;
            decoder->code -= DCP_LATRES_ARITH_QUARTER;
        }
        else
        {
            break;
        }
        decoder->low = (decoder->low << 1) & DCP_LATRES_ARITH_MASK;
        decoder->high = ((decoder->high << 1) | 1U) & DCP_LATRES_ARITH_MASK;
        status = DCP_BitInputReadBit(decoder->input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        decoder->code = ((decoder->code << 1) | (dcpU64)bit) & DCP_LATRES_ARITH_MASK;
    }
    return DCP_OK;
}

static const DCP_Allocator *dcpLatresSelectAllocator(const DCP_Allocator *allocator)
{
    if (allocator == DCP_NULL)
    {
        return DCP_DefaultAllocator();
    }
    return allocator;
}

static DCP_Status dcpLatresWeightsBuild(const DCP_LatentEntropyModel *model, dcpU64 **outWeights,
                                        dcpSize *outAlphabet, dcpU64 *outTotal,
                                        const DCP_Allocator *allocator)
{
    dcpI32 alphabetValue;
    dcpSize alphabet;
    dcpU64 *weights;
    dcpU64 total;
    dcpU64 weight;
    dcpU64 limit;
    dcpSize symbol;
    double probability;
    double scaled;
    dcpI64 rounded;
    DCP_Status status;

    if (model == DCP_NULL || model->alphabetSize == DCP_NULL || model->probability == DCP_NULL ||
        outWeights == DCP_NULL || outAlphabet == DCP_NULL || outTotal == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_LatentEntropyModelGetAlphabetSize(model, &alphabetValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (alphabetValue < 1 || alphabetValue > 65536)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    alphabet = (dcpSize)alphabetValue;
    if (alphabet > ((dcpSize)-1) / sizeof(dcpU64))
    {
        return DCP_ERROR_OVERFLOW;
    }
    weights = (dcpU64 *)DCP_AllocatorAllocate(allocator, alphabet * sizeof(dcpU64));
    if (weights == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    total = 0;
    limit = DCP_LATRES_MAXIMUM_TOTAL_WEIGHT;
    for (symbol = 0; symbol < alphabet; symbol++)
    {
        status = DCP_LatentEntropyModelGetProbability(model, (dcpI32)symbol, &probability);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, weights);
            return status;
        }
        if (!dcpMediaDoubleFinite(probability) || probability < 0.0)
        {
            DCP_AllocatorDeallocate(allocator, weights);
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        scaled = probability * DCP_LATRES_WEIGHT_SCALE;
        rounded = dcpMediaRoundToI64(scaled);
        weight = rounded < 1 ? (dcpU64)1 : (dcpU64)rounded;
        if (weight > limit || total > limit - weight)
        {
            DCP_AllocatorDeallocate(allocator, weights);
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        weights[symbol] = weight;
        total += weight;
    }
    if (total == 0 || total > limit)
    {
        DCP_AllocatorDeallocate(allocator, weights);
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outWeights = weights;
    *outAlphabet = alphabet;
    *outTotal = total;
    return DCP_OK;
}

DCP_Status DCP_LatentResidualCodecQuantizeResiduals(const double *latents,
                                                    const double *predictions, dcpSize count,
                                                    double stepSize, dcpI32 *residuals)
{
    dcpSize index;
    double residual;
    double ratio;
    double rounded;

    if (latents == DCP_NULL || predictions == DCP_NULL || residuals == DCP_NULL ||
        !dcpLatresStepValid(stepSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        residual = latents[index] - predictions[index];
        if (!dcpMediaDoubleFinite(residual))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        ratio = residual / stepSize;
        if (!dcpMediaDoubleFinite(ratio))
        {
            return DCP_ERROR_OVERFLOW;
        }
        rounded = dcpMediaFloorDouble(ratio + 0.5);
        if (rounded < -2147483648.0 || rounded > 2147483647.0)
        {
            return DCP_ERROR_OVERFLOW;
        }
        residuals[index] = (dcpI32)rounded;
    }
    return DCP_OK;
}

DCP_Status DCP_LatentResidualCodecReconstruct(const dcpI32 *residuals, const double *predictions,
                                              dcpSize count, double stepSize, double *values)
{
    dcpSize index;
    double dequantized;

    if (residuals == DCP_NULL || predictions == DCP_NULL || values == DCP_NULL ||
        !dcpLatresStepValid(stepSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        dequantized = (double)residuals[index] * stepSize;
        values[index] = predictions[index] + dequantized;
    }
    return DCP_OK;
}

DCP_Status DCP_LatentResidualCodecWriteResiduals(DCP_BitOutput *output, const dcpI32 *residuals,
                                                 dcpSize count, const DCP_LatentEntropyModel *model,
                                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU64 *weights;
    dcpU64 total;
    dcpSize alphabet;
    dcpSize index;
    dcpSize candidate;
    dcpU64 cumulative;
    dcpU32 encoded;
    dcpLatentArithEncoder encoder;
    DCP_Status status;

    if (output == DCP_NULL || residuals == DCP_NULL || model == DCP_NULL ||
        count > (dcpSize)DCP_LATRES_INT_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpLatresSelectAllocator(allocator);
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLatresWeightsBuild(model, &weights, &alphabet, &total, selected);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits(output, 32U, (dcpU32)count);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, weights);
        return status;
    }
    encoder.output = output;
    encoder.low = 0;
    encoder.high = DCP_LATRES_ARITH_MASK;
    encoder.pendingBits = 0;
    for (index = 0; index < count; index++)
    {
        encoded = DCP_ZigZagEncode32(residuals[index]);
        if ((dcpU64)encoded >= total || (dcpU64)encoded >= (dcpU64)alphabet)
        {
            DCP_AllocatorDeallocate(selected, weights);
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        cumulative = 0;
        for (candidate = 0; candidate < (dcpSize)encoded; candidate++)
        {
            cumulative += weights[candidate];
        }
        status = dcpLatresArithEncode(&encoder, cumulative, cumulative + weights[(dcpSize)encoded],
                                      total);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, weights);
            return status;
        }
    }
    status = dcpLatresArithFinish(&encoder);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits(output, 32U, 0U);
    }
    DCP_AllocatorDeallocate(selected, weights);
    return status;
}

static DCP_Status dcpLatresDecodeKnownCount(DCP_BitInput *input,
                                            const DCP_LatentEntropyModel *model, dcpI32 *residuals,
                                            dcpSize count, const DCP_Allocator *allocator)
{
    dcpU64 *weights;
    dcpU64 total;
    dcpU64 value;
    dcpU64 cumulative;
    dcpU64 next;
    dcpSize alphabet;
    dcpSize index;
    dcpSize candidate;
    dcpI32 symbol;
    dcpLatentArithDecoder decoder;
    DCP_Status status;

    if (count == 0)
    {
        return DCP_OK;
    }
    status = dcpLatresWeightsBuild(model, &weights, &alphabet, &total, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLatresArithDecoderInit(&decoder, input);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, weights);
        return status;
    }
    for (index = 0; index < count; index++)
    {
        if (!dcpLatresArithDecoderValue(&decoder, total, &value) || value >= total)
        {
            DCP_AllocatorDeallocate(allocator, weights);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        cumulative = 0;
        symbol = -1;
        for (candidate = 0; candidate < alphabet; candidate++)
        {
            next = cumulative + weights[candidate];
            if (value < next)
            {
                symbol = (dcpI32)candidate;
                status = dcpLatresArithDecoderUpdate(&decoder, cumulative, next, total);
                if (status != DCP_OK)
                {
                    DCP_AllocatorDeallocate(allocator, weights);
                    return status;
                }
                break;
            }
            cumulative = next;
        }
        if (symbol < 0)
        {
            DCP_AllocatorDeallocate(allocator, weights);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        residuals[index] = DCP_ZigZagDecode32((dcpU32)symbol);
    }
    DCP_AllocatorDeallocate(allocator, weights);
    return DCP_OK;
}

DCP_Status DCP_LatentResidualCodecReadResiduals(DCP_BitInput *input,
                                                const DCP_LatentEntropyModel *model,
                                                dcpI32 *residuals, dcpSize capacity, dcpSize *count,
                                                const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU32 countValue;
    dcpSize streamCount;
    DCP_Status status;

    if (input == DCP_NULL || model == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpLatresSelectAllocator(allocator);
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits(input, 32U, &countValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (countValue > DCP_LATRES_INT_MAX)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    streamCount = (dcpSize)countValue;
    *count = streamCount;
    if (capacity < streamCount)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (streamCount == 0)
    {
        return DCP_OK;
    }
    if (residuals == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpLatresDecodeKnownCount(input, model, residuals, streamCount, selected);
}

static DCP_Status dcpLatresReadStep(DCP_BitInput *input, double *stepSize)
{
    DCP_Decimal decimal;
    DCP_Status status;

    if (input == DCP_NULL || stepSize == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_DecimalInit(&decimal);
    status = DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &decimal);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_DecimalToDouble(&decimal, stepSize);
}

static DCP_Status dcpLatresWriteStep(DCP_BitOutput *output, double stepSize)
{
    DCP_Decimal decimal;
    DCP_Status status;

    status = DCP_DecimalInitFromDouble(&decimal, stepSize);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_DecimalWrite(output, &decimal);
}

static DCP_Status dcpLatresReadResidualsExpected(DCP_BitInput *input,
                                                 const DCP_LatentEntropyModel *model,
                                                 dcpI32 *residuals, dcpSize expectedCount,
                                                 const DCP_Allocator *allocator)
{
    dcpU32 countValue;
    DCP_Status status;

    status = DCP_BitInputReadBits(input, 32U, &countValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (countValue > DCP_LATRES_INT_MAX)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if ((dcpSize)countValue != expectedCount)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    return dcpLatresDecodeKnownCount(input, model, residuals, expectedCount, allocator);
}

static DCP_Status dcpLatresQuantizeAndWriteResiduals(DCP_BitOutput *output, const double *latents,
                                                     const double *predictions, dcpSize count,
                                                     double stepSize,
                                                     const DCP_LatentEntropyModel *model,
                                                     const DCP_Allocator *selected)
{
    dcpI32 *residuals;
    dcpI32 dummy;
    DCP_Status status;

    if (count > ((dcpSize)-1) / sizeof(dcpI32))
    {
        return DCP_ERROR_OVERFLOW;
    }
    residuals = &dummy;
    if (count != 0)
    {
        residuals = (dcpI32 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpI32));
        if (residuals == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    status =
        DCP_LatentResidualCodecQuantizeResiduals(latents, predictions, count, stepSize, residuals);
    if (status == DCP_OK)
    {
        status = DCP_LatentResidualCodecWriteResiduals(output, residuals, count, model, selected);
    }
    if (count != 0)
    {
        DCP_AllocatorDeallocate(selected, residuals);
    }
    return status;
}

DCP_Status DCP_LatentResidualCodecWriteWithModel(DCP_BitOutput *output, const double *latents,
                                                 const double *predictions, dcpSize count,
                                                 double stepSize,
                                                 const DCP_LatentEntropyModel *model,
                                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_Status status;

    if (output == DCP_NULL || latents == DCP_NULL || predictions == DCP_NULL || model == DCP_NULL ||
        !dcpLatresStepValid(stepSize) || count > (dcpSize)DCP_LATRES_INT_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpLatresSelectAllocator(allocator);
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLatresWriteStep(output, stepSize);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpLatresQuantizeAndWriteResiduals(output, latents, predictions, count, stepSize, model,
                                              selected);
}

DCP_Status DCP_LatentResidualCodecWriteWithHyperprior(DCP_BitOutput *output, const double *latents,
                                                      const double *predictions, dcpSize count,
                                                      double stepSize,
                                                      const DCP_LatentHyperprior *hyperprior,
                                                      const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_LaplaceLatentEntropyModel *laplace;
    DCP_Status status;

    if (output == DCP_NULL || latents == DCP_NULL || predictions == DCP_NULL ||
        hyperprior == DCP_NULL || !dcpLatresStepValid(stepSize) ||
        count > (dcpSize)DCP_LATRES_INT_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!(hyperprior->scale > 0.0) || !dcpMediaDoubleFinite(hyperprior->scale))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpLatresSelectAllocator(allocator);
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLatresWriteStep(output, stepSize);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_LatentHyperpriorWrite(hyperprior, output);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_LaplaceLatentEntropyModelCreateFromHyperprior(
        &laplace, DCP_LATRES_DEFAULT_ALPHABET_SIZE, hyperprior, selected);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLatresQuantizeAndWriteResiduals(
        output, latents, predictions, count, stepSize,
        DCP_LaplaceLatentEntropyModelConstInterface(laplace), selected);
    DCP_LaplaceLatentEntropyModelDestroy(laplace);
    return status;
}

static DCP_Status dcpLatresReadExpectedAndReconstruct(DCP_BitInput *input,
                                                      const double *predictions, dcpSize count,
                                                      double stepSize,
                                                      const DCP_LatentEntropyModel *model,
                                                      double *values, const DCP_Allocator *selected)
{
    dcpI32 *residuals;
    dcpI32 dummy;
    DCP_Status status;

    if (count > ((dcpSize)-1) / sizeof(dcpI32))
    {
        return DCP_ERROR_OVERFLOW;
    }
    residuals = &dummy;
    if (count != 0)
    {
        residuals = (dcpI32 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpI32));
        if (residuals == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    status = dcpLatresReadResidualsExpected(input, model, residuals, count, selected);
    if (status == DCP_OK)
    {
        status =
            DCP_LatentResidualCodecReconstruct(residuals, predictions, count, stepSize, values);
    }
    if (count != 0)
    {
        DCP_AllocatorDeallocate(selected, residuals);
    }
    return status;
}

DCP_Status DCP_LatentResidualCodecReadWithModel(DCP_BitInput *input, const double *predictions,
                                                dcpSize count, const DCP_LatentEntropyModel *model,
                                                double *values, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    double stepSize;
    DCP_Status status;

    if (input == DCP_NULL || predictions == DCP_NULL || model == DCP_NULL || values == DCP_NULL ||
        count > (dcpSize)DCP_LATRES_INT_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpLatresSelectAllocator(allocator);
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLatresReadStep(input, &stepSize);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpLatresReadExpectedAndReconstruct(input, predictions, count, stepSize, model, values,
                                               selected);
}

DCP_Status DCP_LatentResidualCodecReadWithHyperprior(DCP_BitInput *input, const double *predictions,
                                                     dcpSize count, double *values,
                                                     const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    double stepSize;
    DCP_LatentHyperprior hyperprior;
    DCP_LaplaceLatentEntropyModel *laplace;
    DCP_Status status;

    if (input == DCP_NULL || predictions == DCP_NULL || values == DCP_NULL ||
        count > (dcpSize)DCP_LATRES_INT_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpLatresSelectAllocator(allocator);
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLatresReadStep(input, &stepSize);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_LatentHyperpriorRead(input, &hyperprior);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_LaplaceLatentEntropyModelCreateFromHyperprior(
        &laplace, DCP_LATRES_DEFAULT_ALPHABET_SIZE, &hyperprior, selected);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLatresReadExpectedAndReconstruct(
        input, predictions, count, stepSize, DCP_LaplaceLatentEntropyModelConstInterface(laplace),
        values, selected);
    DCP_LaplaceLatentEntropyModelDestroy(laplace);
    return status;
}
