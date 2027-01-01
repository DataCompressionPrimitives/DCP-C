/*!
 * @file dcp/entropy/ansfreq.h
 * @brief ANS frequency table normalization and lookup.
 * @ingroup dcp_entropy
 */

#ifndef DCP_ENTROPY_ANSFREQ_H
#define DCP_ENTROPY_ANSFREQ_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Number of symbols in an ANS alphabet.
 */
#define DCP_ANS_SYMBOL_COUNT 256U
/**
 * @brief Number of bits used for ANS frequency scaling.
 */
#define DCP_ANS_SCALE_BITS 12U
/**
 * @brief Total normalized ANS frequency (2^12).
 */
#define DCP_ANS_TOTAL_FREQUENCY 4096U

/**
 * @brief Normalizes symbol counts into ANS frequencies.
 * @param counts Per-symbol occurrence counts.
 * @param totalCount Sum of all counts.
 * @param frequencies Receives normalized frequencies.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AnsFrequencyNormalize(const dcpU64 *counts, dcpU64 totalCount, dcpU32 *frequencies);
/**
 * @brief Computes cumulative ANS frequencies from per-symbol frequencies.
 * @param frequencies Per-symbol frequencies.
 * @param cumulative Receives cumulative frequencies.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AnsFrequencyCumulative(const dcpU32 *frequencies, dcpU32 *cumulative);

DCP_END_EXTERN_C

#endif
