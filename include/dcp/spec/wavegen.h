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

/**
 * @brief Generates a sine waveform.
 * @param sampleCount Number of samples to process.
 * @param frequency Frequency in Hz.
 * @param sampleRate Sampling rate in Hz.
 * @param amplitude Signal amplitude.
 * @param samples Receives generated samples.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_WaveGeneratorSine(dcpSize sampleCount, double frequency, double sampleRate,
                                         double amplitude, double *samples);
/**
 * @brief Generates a square waveform.
 * @param sampleCount Number of samples to process.
 * @param frequency Frequency in Hz.
 * @param sampleRate Sampling rate in Hz.
 * @param amplitude Signal amplitude.
 * @param samples Receives generated samples.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_WaveGeneratorSquare(dcpSize sampleCount, double frequency, double sampleRate,
                                           double amplitude, double *samples);
/**
 * @brief Generates a triangle waveform.
 * @param sampleCount Number of samples to process.
 * @param frequency Frequency in Hz.
 * @param sampleRate Sampling rate in Hz.
 * @param amplitude Signal amplitude.
 * @param samples Receives generated samples.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_WaveGeneratorTriangle(dcpSize sampleCount, double frequency,
                                             double sampleRate, double amplitude, double *samples);

DCP_END_EXTERN_C

#endif
