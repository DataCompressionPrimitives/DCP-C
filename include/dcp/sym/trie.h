/*!
 * @file dcp/sym/trie.h
 * @brief Generic symbol trie.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_TRIE_H
#define DCP_SYM_TRIE_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_Trie DCP_Trie;

DCP_API DCP_Status DCP_TrieCreate(DCP_Trie **out, const DCP_Allocator *allocator);
DCP_API void DCP_TrieDestroy(DCP_Trie *trie);
DCP_API DCP_Status DCP_TrieInsert(DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                                  dcpI32 code);
DCP_API DCP_Status DCP_TrieContains(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                                    dcpBool *contains);
DCP_API DCP_Status DCP_TrieStartsWith(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                                      dcpBool *startsWith);
DCP_API DCP_Status DCP_TrieCodeFor(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                                   dcpI32 *code);
DCP_API DCP_Status DCP_TrieLongestPrefixLength(const DCP_Trie *trie, const dcpI32 *tokens,
                                               dcpSize tokensLength, dcpSize offset,
                                               dcpSize *prefixLength);
DCP_API DCP_Status DCP_TrieClear(DCP_Trie *trie);
DCP_API DCP_Status DCP_TrieSize(const DCP_Trie *trie, dcpSize *size);

DCP_END_EXTERN_C

#endif
