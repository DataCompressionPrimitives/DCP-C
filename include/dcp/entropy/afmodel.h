/*!
 * @file dcp/entropy/afmodel.h
 * @brief Adaptive frequency model over a symbol alphabet.
 * @ingroup dcp_entropy
 */

#ifndef DCP_ENTROPY_AFMODEL_H
#define DCP_ENTROPY_AFMODEL_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_AdaptiveFrequencyModel DCP_AdaptiveFrequencyModel;

DCP_Status DCP_AdaptiveFrequencyModelCreate(DCP_AdaptiveFrequencyModel **out,
                                            const DCP_Allocator *allocator);
void DCP_AdaptiveFrequencyModelDestroy(DCP_AdaptiveFrequencyModel *model);
dcpU64 DCP_AdaptiveFrequencyModelTotal(const DCP_AdaptiveFrequencyModel *model);
dcpU32 DCP_AdaptiveFrequencyModelFrequency(const DCP_AdaptiveFrequencyModel *model, dcpU32 symbol);
dcpU64 DCP_AdaptiveFrequencyModelCumulative(const DCP_AdaptiveFrequencyModel *model, dcpU32 symbol);
DCP_Status DCP_AdaptiveFrequencyModelSymbolFor(const DCP_AdaptiveFrequencyModel *model,
                                               dcpU64 value, dcpU32 *symbol);
DCP_Status DCP_AdaptiveFrequencyModelUpdate(DCP_AdaptiveFrequencyModel *model, dcpU32 symbol);

DCP_END_EXTERN_C

#endif
