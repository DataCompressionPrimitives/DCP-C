/*!
 * @file dcp/media/sinvoc.h
 * @brief Sinusoidal vocoder frame representation.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_SINVOC_H
#define DCP_MEDIA_SINVOC_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

/*!
 * Local double sin/cos/sqrt/atan2 helpers replace libm. Twiddles are
 * evaluated directly and atan2 uses range reduction plus a Taylor series, so
 * analysis frequencies/amplitudes agree with the reference to about 1e-12
 * relative error (the reference tests use 1 Hz / 50 amplitude tolerances).
 * Frame coding quantizes amplitude to 16 bits, frequency to deci-Hertz in
 * 32 bits and phase to 16 bits, giving the reference synthesis SNR limits
 * (>20 dB after coding, >25 dB uncoded) in double precision.
 */

DCP_BEGIN_EXTERN_C

#define DCP_SINUSOIDAL_MAX_SINUSOIDS 64U
#define DCP_SINUSOIDAL_MAX_SAMPLE_RATE 1000000

typedef struct DCP_SinusoidalVocoderSinusoid
{
    double amplitude;
    double frequencyHz;
    double phaseRadians;
} DCP_SinusoidalVocoderSinusoid;

typedef struct DCP_SinusoidalVocoderFrame
{
    dcpI32 sampleRate;
    dcpI32 sampleCount;
    dcpSize sinusoidCount;
    DCP_SinusoidalVocoderSinusoid sinusoids[DCP_SINUSOIDAL_MAX_SINUSOIDS];
} DCP_SinusoidalVocoderFrame;

DCP_Status DCP_SinusoidalVocoderAnalyze(const dcpI16 *samples, dcpSize sampleCount,
                                        dcpI32 sampleRate, dcpSize sinusoidCount,
                                        DCP_SinusoidalVocoderFrame *outFrame,
                                        const DCP_Allocator *allocator);
DCP_Status DCP_SinusoidalVocoderSynthesize(const DCP_SinusoidalVocoderFrame *frame, dcpI16 *samples,
                                           dcpSize sampleCapacity);
DCP_Status DCP_SinusoidalVocoderEncodeTo(DCP_BitOutput *output,
                                         const DCP_SinusoidalVocoderFrame *frame);
DCP_Status DCP_SinusoidalVocoderDecodeFrom(DCP_BitInput *input,
                                           DCP_SinusoidalVocoderFrame *outFrame);

DCP_END_EXTERN_C

#endif
