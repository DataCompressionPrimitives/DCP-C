/*!
 * @file dcp/spec/wavegen.h
 * @brief Waveform generation primitives.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_WAVE_GENERATOR_H
#define DCP_SPEC_WAVE_GENERATOR_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

DCP_API DCP_Status DCP_WaveGeneratorSine(dcpSize sampleCount, double frequency, double sampleRate,
                                         double amplitude, double *samples);
DCP_API DCP_Status DCP_WaveGeneratorSquare(dcpSize sampleCount, double frequency, double sampleRate,
                                           double amplitude, double *samples);
DCP_API DCP_Status DCP_WaveGeneratorTriangle(dcpSize sampleCount, double frequency,
                                             double sampleRate, double amplitude, double *samples);

DCP_END_EXTERN_C

#endif
