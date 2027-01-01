/*!
 * @file dcp/sym/strie.h
 * @brief String trie over byte strings.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_STRIE_H
#define DCP_SYM_STRIE_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "trie.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_StringTrie DCP_StringTrie;

DCP_API DCP_Status DCP_StringTrieCreate(DCP_StringTrie **out, const DCP_Allocator *allocator);
DCP_API void DCP_StringTrieDestroy(DCP_StringTrie *trie);
DCP_API DCP_Status DCP_StringTrieInsert(DCP_StringTrie *trie, const char *word);
DCP_API DCP_Status DCP_StringTrieInsertN(DCP_StringTrie *trie, const char *word, dcpSize length);
DCP_API DCP_Status DCP_StringTrieContains(const DCP_StringTrie *trie, const char *word,
                                          dcpBool *contains);
DCP_API DCP_Status DCP_StringTrieStartsWith(const DCP_StringTrie *trie, const char *prefix,
                                            dcpBool *startsWith);
DCP_API DCP_Status DCP_StringTrieCodeFor(const DCP_StringTrie *trie, const char *word,
                                         dcpI32 *code);
DCP_API DCP_Status DCP_StringTrieClear(DCP_StringTrie *trie);
DCP_API DCP_Status DCP_StringTrieSize(const DCP_StringTrie *trie, dcpSize *size);
DCP_API DCP_Status DCP_StringTrieWordAt(const DCP_StringTrie *trie, dcpSize ordinal,
                                        const char **word, dcpSize *length);
DCP_API DCP_Status DCP_StringTrieRead(DCP_StringTrie **out, const DCP_Allocator *allocator,
                                      DCP_BitInput *input);
DCP_API DCP_Status DCP_StringTrieWrite(const DCP_StringTrie *trie, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
