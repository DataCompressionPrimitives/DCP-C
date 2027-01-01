/*!
 * @file dcp/codes/dict.h
 * @brief Shared dictionary representation and helpers.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_DICT_H
#define DCP_CODES_DICT_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../util/sha.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_SharedDictionaryHint
{
    const dcpU8 *dictionary;
    dcpSize dictionaryLength;
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    dcpU64 contentLength;
    dcpBool ownsDictionary;
    const DCP_Allocator *allocator;
} DCP_SharedDictionaryHint;

DCP_Status DCP_SharedDictionaryHintInit(DCP_SharedDictionaryHint *hint, const dcpU8 *dictionary,
                                        dcpSize dictionaryLength, dcpU64 contentLength);
DCP_Status DCP_SharedDictionaryHintInitCopy(DCP_SharedDictionaryHint *hint, const dcpU8 *dictionary,
                                            dcpSize dictionaryLength, dcpU64 contentLength,
                                            const DCP_Allocator *allocator);
void DCP_SharedDictionaryHintDestroy(DCP_SharedDictionaryHint *hint);

DCP_Status DCP_AvailableDictionaryHeader(const dcpU8 *dictionary, dcpSize dictionaryLength,
                                         char *header, dcpSize headerCapacity);
DCP_Status DCP_MatchesAvailableDictionary(const char *header, const dcpU8 *dictionary,
                                          dcpSize dictionaryLength, dcpBool *matches);
DCP_Status DCP_UseAsDictionaryHeader(const char *matchPattern, char *header,
                                     dcpSize headerCapacity);
DCP_Status DCP_UseAsDictionaryMatches(const char *header, const char *requestPath,
                                      dcpBool *matches);
DCP_Status DCP_DictionaryMatchRatio(const dcpU8 *dictionary, dcpSize dictionaryLength,
                                    const dcpU8 *content, dcpSize contentLength, double *ratio);

DCP_END_EXTERN_C

#endif
