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

#define DCP_ANS_SYMBOL_COUNT 256U
#define DCP_ANS_SCALE_BITS 12U
#define DCP_ANS_TOTAL_FREQUENCY 4096U

DCP_Status DCP_AnsFrequencyNormalize(const dcpU64 *counts, dcpU64 totalCount, dcpU32 *frequencies);
DCP_Status DCP_AnsFrequencyCumulative(const dcpU32 *frequencies, dcpU32 *cumulative);

DCP_END_EXTERN_C

#endif
