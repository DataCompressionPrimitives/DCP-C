/*!
 * @file dcp/sym/symseq.h
 * @brief Symbol sequence container.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_SYMSEQ_H
#define DCP_SYM_SYMSEQ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "symbol.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_SymbolSequence DCP_SymbolSequence;

typedef DCP_Status (*DCP_SymbolKeyFn)(void *userData, const DCP_Symbol *symbol, dcpI32 *key);

DCP_API DCP_Status DCP_SymbolSequenceWrite(DCP_BitOutput *output, const DCP_Symbol *const *symbols,
                                           dcpSize symbolCount);
DCP_API DCP_Status DCP_SymbolSequenceWriteWithKey(DCP_BitOutput *output,
                                                  const DCP_Symbol *const *symbols,
                                                  dcpSize symbolCount, DCP_SymbolKeyFn keyFn,
                                                  void *userData);
DCP_API DCP_Status DCP_SymbolSequenceRead(DCP_SymbolSequence **out, const DCP_Allocator *allocator,
                                          DCP_BitInput *input);
DCP_API void DCP_SymbolSequenceDestroy(DCP_SymbolSequence *sequence);
DCP_API DCP_Status DCP_SymbolSequenceCount(const DCP_SymbolSequence *sequence, dcpSize *count);
DCP_API DCP_Status DCP_SymbolSequenceKeyAt(const DCP_SymbolSequence *sequence, dcpSize index,
                                           dcpI32 *key);
DCP_API DCP_Status DCP_SymbolSequenceSymbolAt(const DCP_SymbolSequence *sequence, dcpSize index,
                                              DCP_Symbol *symbol);

DCP_END_EXTERN_C

#endif
