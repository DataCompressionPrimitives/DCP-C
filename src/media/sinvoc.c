#include "dcp/media/sinvoc.h"

#include "internal/dcpmath.h"

#include "mathutil.h"

#define DCP_SINVOC_AMPLITUDE_MAX 65535.0
#define DCP_SINVOC_PHASE_MAX 65535U
#define DCP_SINVOC_FULL_TURN (2.0 * DCP_MATH_PI)
#define DCP_SINVOC_DECIHERTZ_PER_HERTZ 10.0

static dcpBool dcpSinvocFrameValid(const DCP_SinusoidalVocoderFrame *frame)
{
    dcpSize index;
    const DCP_SinusoidalVocoderSinusoid *sinusoid;

    if (frame == DCP_NULL)
    {
        return DCP_FALSE;
    }
    if (frame->sampleRate <= 0 || frame->sampleRate > DCP_SINUSOIDAL_MAX_SAMPLE_RATE ||
        frame->sampleCount <= 0 || frame->sinusoidCount > (dcpSize)DCP_SINUSOIDAL_MAX_SINUSOIDS)
    {
        return DCP_FALSE;
    }
    for (index = 0; index < frame->sinusoidCount; index++)
    {
        sinusoid = &frame->sinusoids[index];
        if (!(sinusoid->amplitude >= 0.0) || !dcpMediaDoubleFinite(sinusoid->amplitude))
        {
            return DCP_FALSE;
        }
        if (!(sinusoid->frequencyHz >= 0.0) || !dcpMediaDoubleFinite(sinusoid->frequencyHz))
        {
            return DCP_FALSE;
        }
        if (!dcpMediaDoubleFinite(sinusoid->phaseRadians))
        {
            return DCP_FALSE;
        }
    }
    return DCP_TRUE;
}

static dcpBool dcpSinvocPeakBefore(const double *magnitude, dcpSize left, dcpSize right)
{
    if (magnitude[left] > magnitude[right])
    {
        return DCP_TRUE;
    }
    if (magnitude[left] < magnitude[right])
    {
        return DCP_FALSE;
    }
    return left < right ? DCP_TRUE : DCP_FALSE;
}

static void dcpSinvocSortPeaks(dcpSize *peaks, dcpSize *scratch, dcpSize count,
                               const double *magnitude)
{
    dcpSize width;
    dcpSize left;
    dcpSize middle;
    dcpSize right;
    dcpSize i;
    dcpSize j;
    dcpSize k;

    width = 1;
    while (width < count)
    {
        left = 0;
        while (left < count)
        {
            middle = left + width;
            if (middle > count)
            {
                middle = count;
            }
            right = left + width * 2U;
            if (right > count)
            {
                right = count;
            }
            i = left;
            j = middle;
            k = left;
            while (i < middle && j < right)
            {
                if (dcpSinvocPeakBefore(magnitude, peaks[i], peaks[j]) != 0)
                {
                    scratch[k] = peaks[i];
                    i++;
                }
                else
                {
                    scratch[k] = peaks[j];
                    j++;
                }
                k++;
            }
            while (i < middle)
            {
                scratch[k] = peaks[i];
                i++;
                k++;
            }
            while (j < right)
            {
                scratch[k] = peaks[j];
                j++;
                k++;
            }
            left += width * 2U;
        }
        for (i = 0; i < count; i++)
        {
            peaks[i] = scratch[i];
        }
        if (width > count / 2U)
        {
            width = count;
        }
        else
        {
            width *= 2U;
        }
    }
}

DCP_Status DCP_SinusoidalVocoderAnalyze(const dcpI16 *samples, dcpSize sampleCount,
                                        dcpI32 sampleRate, dcpSize sinusoidCount,
                                        DCP_SinusoidalVocoderFrame *outFrame,
                                        const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize maximumBins;
    double *real;
    double *imaginary;
    double *magnitude;
    dcpSize *peaks;
    dcpSize *scratch;
    dcpSize peakCount;
    dcpSize selectedBins[DCP_SINUSOIDAL_MAX_SINUSOIDS];
    dcpSize selectedCount;
    dcpSize bin;
    dcpSize sample;
    dcpSize index;
    dcpSize candidate;
    dcpSize stage;
    double sumReal;
    double sumImaginary;
    double angle;
    double value;
    double left;
    double right;
    double scale;
    double amplitude;
    double frequency;
    double phase;
    dcpBool nearExisting;

    if (samples == DCP_NULL || sampleCount == 0 || outFrame == DCP_NULL || sampleRate <= 0 ||
        sampleRate > DCP_SINUSOIDAL_MAX_SAMPLE_RATE)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    maximumBins = sampleCount / 2U + 1U;
    if (sinusoidCount < 1U || sinusoidCount > (dcpSize)DCP_SINUSOIDAL_MAX_SINUSOIDS ||
        sinusoidCount > maximumBins)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (maximumBins > ((dcpSize)-1) / sizeof(double) ||
        maximumBins > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    real = (double *)DCP_AllocatorAllocate(selected, maximumBins * sizeof(double));
    imaginary = (double *)DCP_AllocatorAllocate(selected, maximumBins * sizeof(double));
    magnitude = (double *)DCP_AllocatorAllocate(selected, maximumBins * sizeof(double));
    peaks = (dcpSize *)DCP_AllocatorAllocate(selected, maximumBins * sizeof(dcpSize));
    scratch = (dcpSize *)DCP_AllocatorAllocate(selected, maximumBins * sizeof(dcpSize));
    if (real == DCP_NULL || imaginary == DCP_NULL || magnitude == DCP_NULL || peaks == DCP_NULL ||
        scratch == DCP_NULL)
    {
        if (real != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, real);
        }
        if (imaginary != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, imaginary);
        }
        if (magnitude != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, magnitude);
        }
        if (peaks != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, peaks);
        }
        if (scratch != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, scratch);
        }
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (bin = 0; bin < maximumBins; bin++)
    {
        sumReal = 0.0;
        sumImaginary = 0.0;
        for (sample = 0; sample < sampleCount; sample++)
        {
            angle = -2.0 * DCP_MATH_PI * (double)bin * (double)sample / (double)sampleCount;
            value = (double)samples[sample];
            sumReal += value * dcpMathCos(angle);
            sumImaginary += value * dcpMathSin(angle);
        }
        real[bin] = sumReal;
        imaginary[bin] = sumImaginary;
        magnitude[bin] = dcpMathSqrt(sumReal * sumReal + sumImaginary * sumImaginary);
    }
    peakCount = 0;
    for (bin = 0; bin < maximumBins; bin++)
    {
        left = bin > 0 ? magnitude[bin - 1U] : -1.0;
        right = bin + 1U < maximumBins ? magnitude[bin + 1U] : -1.0;
        if (magnitude[bin] > 0.0 && magnitude[bin] >= left && magnitude[bin] >= right)
        {
            peaks[peakCount] = bin;
            peakCount++;
        }
    }
    dcpSinvocSortPeaks(peaks, scratch, peakCount, magnitude);
    selectedCount = 0;
    for (index = 0; index < peakCount && selectedCount < sinusoidCount; index++)
    {
        candidate = peaks[index];
        nearExisting = DCP_FALSE;
        for (stage = 0; stage < selectedCount; stage++)
        {
            dcpSize distance;

            distance = selectedBins[stage] > candidate ? selectedBins[stage] - candidate
                                                       : candidate - selectedBins[stage];
            if (distance <= 1U)
            {
                nearExisting = DCP_TRUE;
                break;
            }
        }
        if (nearExisting == 0)
        {
            selectedBins[selectedCount] = candidate;
            selectedCount++;
        }
    }
    if (selectedCount < sinusoidCount)
    {
        for (index = 0; index < peakCount && selectedCount < sinusoidCount; index++)
        {
            candidate = peaks[index];
            nearExisting = DCP_FALSE;
            for (stage = 0; stage < selectedCount; stage++)
            {
                if (selectedBins[stage] == candidate)
                {
                    nearExisting = DCP_TRUE;
                    break;
                }
            }
            if (nearExisting == 0)
            {
                selectedBins[selectedCount] = candidate;
                selectedCount++;
            }
        }
    }
    for (index = 0; index < DCP_SINUSOIDAL_MAX_SINUSOIDS; index++)
    {
        outFrame->sinusoids[index].amplitude = 0.0;
        outFrame->sinusoids[index].frequencyHz = 0.0;
        outFrame->sinusoids[index].phaseRadians = 0.0;
    }
    outFrame->sampleRate = sampleRate;
    outFrame->sampleCount = (dcpI32)sampleCount;
    outFrame->sinusoidCount = selectedCount;
    for (index = 0; index < selectedCount; index++)
    {
        bin = selectedBins[index];
        scale = (bin == 0 || bin == maximumBins - 1U) ? 1.0 / (double)sampleCount
                                                      : 2.0 / (double)sampleCount;
        amplitude = magnitude[bin] * scale;
        frequency = (double)bin * (double)sampleRate / (double)sampleCount;
        phase = dcpMediaAtan2(imaginary[bin], real[bin]);
        outFrame->sinusoids[index].amplitude = amplitude;
        outFrame->sinusoids[index].frequencyHz = frequency;
        outFrame->sinusoids[index].phaseRadians = phase;
    }
    DCP_AllocatorDeallocate(selected, real);
    DCP_AllocatorDeallocate(selected, imaginary);
    DCP_AllocatorDeallocate(selected, magnitude);
    DCP_AllocatorDeallocate(selected, peaks);
    DCP_AllocatorDeallocate(selected, scratch);
    return DCP_OK;
}

DCP_Status DCP_SinusoidalVocoderSynthesize(const DCP_SinusoidalVocoderFrame *frame, dcpI16 *samples,
                                           dcpSize sampleCapacity)
{
    dcpSize sample;
    dcpSize index;
    double value;
    double angle;
    dcpI64 rounded;
    const DCP_SinusoidalVocoderSinusoid *sinusoid;

    if (!dcpSinvocFrameValid(frame) || samples == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sampleCapacity < (dcpSize)frame->sampleCount)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (sample = 0; sample < (dcpSize)frame->sampleCount; sample++)
    {
        value = 0.0;
        for (index = 0; index < frame->sinusoidCount; index++)
        {
            sinusoid = &frame->sinusoids[index];
            angle = 2.0 * DCP_MATH_PI * sinusoid->frequencyHz * (double)sample /
                        (double)frame->sampleRate +
                    sinusoid->phaseRadians;
            value += sinusoid->amplitude * dcpMathCos(angle);
        }
        rounded = dcpMediaRoundToI64(value);
        if (rounded < -32768)
        {
            rounded = -32768;
        }
        if (rounded > 32767)
        {
            rounded = 32767;
        }
        samples[sample] = (dcpI16)rounded;
    }
    return DCP_OK;
}

DCP_Status DCP_SinusoidalVocoderEncodeTo(DCP_BitOutput *output,
                                         const DCP_SinusoidalVocoderFrame *frame)
{
    DCP_Status status;
    dcpSize index;
    const DCP_SinusoidalVocoderSinusoid *sinusoid;
    double amplitudeValue;
    double frequencyValue;
    dcpI64 amplitudeQuantized;
    dcpI64 frequencyQuantized;
    dcpI64 phaseQuantized;
    double wrappedTurns;
    double wrappedPhase;
    dcpU32 phaseBits;

    if (output == DCP_NULL || !dcpSinvocFrameValid(frame))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitOutputWriteBits(output, 32U, (dcpU32)frame->sampleRate);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits(output, 32U, (dcpU32)frame->sampleCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits(output, 8U, (dcpU32)frame->sinusoidCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < frame->sinusoidCount; index++)
    {
        sinusoid = &frame->sinusoids[index];
        amplitudeValue = sinusoid->amplitude < DCP_SINVOC_AMPLITUDE_MAX ? sinusoid->amplitude
                                                                        : DCP_SINVOC_AMPLITUDE_MAX;
        amplitudeQuantized = dcpMediaRoundToI64(amplitudeValue);
        if (amplitudeQuantized < 0 || amplitudeQuantized > 65535)
        {
            return DCP_ERROR_OVERFLOW;
        }
        frequencyValue = sinusoid->frequencyHz * DCP_SINVOC_DECIHERTZ_PER_HERTZ;
        if (!dcpMediaDoubleFinite(frequencyValue))
        {
            return DCP_ERROR_OVERFLOW;
        }
        frequencyQuantized = dcpMediaRoundToI64(frequencyValue);
        if (frequencyQuantized < 0 || frequencyQuantized > (dcpI64)4294967295UL)
        {
            return DCP_ERROR_OVERFLOW;
        }
        wrappedTurns =
            dcpMediaFloorDouble((sinusoid->phaseRadians + DCP_MATH_PI) / DCP_SINVOC_FULL_TURN);
        wrappedPhase = sinusoid->phaseRadians - DCP_SINVOC_FULL_TURN * wrappedTurns;
        phaseQuantized = dcpMediaRoundToI64((wrappedPhase + DCP_MATH_PI) / DCP_SINVOC_FULL_TURN *
                                            DCP_SINVOC_AMPLITUDE_MAX);
        phaseBits = (dcpU32)((dcpU64)phaseQuantized & (dcpU64)DCP_SINVOC_PHASE_MAX);
        status = DCP_BitOutputWriteBits(output, 16U, (dcpU32)amplitudeQuantized);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBits(output, 32U, (dcpU32)frequencyQuantized);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBits(output, 16U, phaseBits);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_SinusoidalVocoderDecodeFrom(DCP_BitInput *input,
                                           DCP_SinusoidalVocoderFrame *outFrame)
{
    DCP_Status status;
    dcpU32 sampleRateValue;
    dcpU32 sampleCountValue;
    dcpU32 countValue;
    dcpU32 amplitudeValue;
    dcpU32 frequencyValue;
    dcpU32 phaseValue;
    dcpSize index;

    if (input == DCP_NULL || outFrame == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits(input, 32U, &sampleRateValue);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits(input, 32U, &sampleCountValue);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits(input, 8U, &countValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (sampleRateValue == 0 || sampleRateValue > (dcpU32)DCP_SINUSOIDAL_MAX_SAMPLE_RATE ||
        sampleCountValue == 0 || sampleCountValue > 2147483647U ||
        countValue > (dcpU32)DCP_SINUSOIDAL_MAX_SINUSOIDS)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    outFrame->sampleRate = (dcpI32)sampleRateValue;
    outFrame->sampleCount = (dcpI32)sampleCountValue;
    outFrame->sinusoidCount = (dcpSize)countValue;
    for (index = 0; index < (dcpSize)countValue; index++)
    {
        status = DCP_BitInputReadBits(input, 16U, &amplitudeValue);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadBits(input, 32U, &frequencyValue);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadBits(input, 16U, &phaseValue);
        if (status != DCP_OK)
        {
            return status;
        }
        outFrame->sinusoids[index].amplitude = (double)amplitudeValue;
        outFrame->sinusoids[index].frequencyHz =
            (double)frequencyValue / DCP_SINVOC_DECIHERTZ_PER_HERTZ;
        outFrame->sinusoids[index].phaseRadians =
            (double)phaseValue * DCP_SINVOC_FULL_TURN / DCP_SINVOC_AMPLITUDE_MAX - DCP_MATH_PI;
    }
    for (index = (dcpSize)countValue; index < (dcpSize)DCP_SINUSOIDAL_MAX_SINUSOIDS; index++)
    {
        outFrame->sinusoids[index].amplitude = 0.0;
        outFrame->sinusoids[index].frequencyHz = 0.0;
        outFrame->sinusoids[index].phaseRadians = 0.0;
    }
    return dcpSinvocFrameValid(outFrame) != 0 ? DCP_OK : DCP_ERROR_MALFORMED_INPUT;
}
