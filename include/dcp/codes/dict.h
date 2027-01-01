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

/**
 * @brief Shared dictionary bytes, digest and optional ownership.
 */
typedef struct DCP_SharedDictionaryHint
{
    const dcpU8 *dictionary;
    dcpSize dictionaryLength;
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    dcpU64 contentLength;
    dcpBool ownsDictionary;
    const DCP_Allocator *allocator;
} DCP_SharedDictionaryHint;

/**
 * @brief Initializes a hint referencing a caller-owned dictionary.
 * @param hint Hint to initialize.
 * @param dictionary Caller-owned dictionary bytes.
 * @param dictionaryLength Length of the dictionary in bytes.
 * @param contentLength Length of the uncompressed content.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SharedDictionaryHintInit(DCP_SharedDictionaryHint *hint, const dcpU8 *dictionary,
                                        dcpSize dictionaryLength, dcpU64 contentLength);
/**
 * @brief Initializes a hint with a copied dictionary.
 * @param hint Hint to initialize.
 * @param dictionary Dictionary bytes to copy.
 * @param dictionaryLength Length of the dictionary in bytes.
 * @param contentLength Length of the uncompressed content.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SharedDictionaryHintInitCopy(DCP_SharedDictionaryHint *hint, const dcpU8 *dictionary,
                                            dcpSize dictionaryLength, dcpU64 contentLength,
                                            const DCP_Allocator *allocator);
/**
 * @brief Destroys a hint and any dictionary it owns.
 * @param hint Hint to destroy.
 */
void DCP_SharedDictionaryHintDestroy(DCP_SharedDictionaryHint *hint);

/**
 * @brief Computes the dictionary header for available-dictionary matching.
 * @param dictionary Dictionary bytes.
 * @param dictionaryLength Length of the dictionary in bytes.
 * @param header Receives the header text.
 * @param headerCapacity Capacity of the header buffer in bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AvailableDictionaryHeader(const dcpU8 *dictionary, dcpSize dictionaryLength,
                                         char *header, dcpSize headerCapacity);
/**
 * @brief Checks whether a header matches a dictionary.
 * @param header Dictionary header text.
 * @param dictionary Dictionary bytes.
 * @param dictionaryLength Length of the dictionary in bytes.
 * @param matches Receives DCP_TRUE on a match.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MatchesAvailableDictionary(const char *header, const dcpU8 *dictionary,
                                          dcpSize dictionaryLength, dcpBool *matches);
/**
 * @brief Computes the header for a use-as-dictionary response.
 * @param matchPattern Request path pattern to match.
 * @param header Receives the header text.
 * @param headerCapacity Capacity of the header buffer in bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_UseAsDictionaryHeader(const char *matchPattern, char *header,
                                     dcpSize headerCapacity);
/**
 * @brief Checks whether a use-as-dictionary header matches a request path.
 * @param header Use-as-dictionary header text.
 * @param requestPath Request path to test.
 * @param matches Receives DCP_TRUE on a match.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_UseAsDictionaryMatches(const char *header, const char *requestPath,
                                      dcpBool *matches);
/**
 * @brief Computes the fraction of content covered by a shared dictionary.
 * @param dictionary Dictionary bytes.
 * @param dictionaryLength Length of the dictionary in bytes.
 * @param content Content bytes to compare.
 * @param contentLength Length of the content in bytes.
 * @param ratio Receives the matching ratio.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DictionaryMatchRatio(const dcpU8 *dictionary, dcpSize dictionaryLength,
                                    const dcpU8 *content, dcpSize contentLength, double *ratio);

DCP_END_EXTERN_C

#endif
