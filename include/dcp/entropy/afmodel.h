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

/**
 * @brief Opaque adaptive symbol frequency model.
 */
typedef struct DCP_AdaptiveFrequencyModel DCP_AdaptiveFrequencyModel;

/**
 * @brief Creates an adaptive frequency model.
 * @param out Receives the new model.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AdaptiveFrequencyModelCreate(DCP_AdaptiveFrequencyModel **out,
                                            const DCP_Allocator *allocator);
/**
 * @brief Destroys an adaptive frequency model.
 * @param model Model to destroy.
 */
void DCP_AdaptiveFrequencyModelDestroy(DCP_AdaptiveFrequencyModel *model);
/**
 * @brief Returns the total frequency of all symbols.
 * @param model Model to inspect.
 */
dcpU64 DCP_AdaptiveFrequencyModelTotal(const DCP_AdaptiveFrequencyModel *model);
/**
 * @brief Returns the frequency count of a symbol.
 * @param model Model to inspect.
 * @param symbol Symbol whose frequency is queried.
 */
dcpU32 DCP_AdaptiveFrequencyModelFrequency(const DCP_AdaptiveFrequencyModel *model, dcpU32 symbol);
/**
 * @brief Returns the cumulative frequency below a symbol.
 * @param model Model to inspect.
 * @param symbol Symbol whose cumulative frequency is queried.
 */
dcpU64 DCP_AdaptiveFrequencyModelCumulative(const DCP_AdaptiveFrequencyModel *model, dcpU32 symbol);
/**
 * @brief Finds the symbol containing a cumulative frequency value.
 * @param model Model to inspect.
 * @param value Cumulative frequency value.
 * @param symbol Receives the matching symbol.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AdaptiveFrequencyModelSymbolFor(const DCP_AdaptiveFrequencyModel *model,
                                               dcpU64 value, dcpU32 *symbol);
/**
 * @brief Increments the frequency of a symbol.
 * @param model Model to update.
 * @param symbol Symbol to increment.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AdaptiveFrequencyModelUpdate(DCP_AdaptiveFrequencyModel *model, dcpU32 symbol);

DCP_END_EXTERN_C

#endif
