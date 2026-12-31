#include "dcp/dcp.h"
#include "dcp/sym/symbol.h"
#include "dcp/sym/symtab.h"
#include "dcp/sym/symmult.h"
#include "dcp/sym/symiter.h"
#include "dcp/sym/symseq.h"
#include "dcp/sym/trie.h"
#include "dcp/sym/strie.h"
#include "dcp/obj/map.h"
#include "dcp/obj/obj.h"
#include "dcp/obj/text.h"
#include "dcp/prim/unsigned.h"
#include "dcp/prim/integer.h"

#include <stdio.h>
#include <string.h>

static int gFailures = 0;

#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                            \
            gFailures++;                                                                           \
        }                                                                                          \
    } while (0)

static void checkTextDecode(const dcpU8 *input, dcpSize inputLength, const dcpU8 *expected,
                            dcpSize expectedLength)
{
    char buffer[64];
    dcpSize required;
    dcpSize written;
    DCP_Status status;

    required = 0;
    status = DCP_TextDecodeUtf8(input, inputLength, DCP_NULL, 0, &required);
    CHECK(status == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(required == expectedLength);
    memset(buffer, 0x7F, sizeof(buffer));
    status = DCP_TextDecodeUtf8(input, inputLength, buffer, expectedLength, &written);
    CHECK(status == DCP_ERROR_BUFFER_TOO_SMALL);
    status = DCP_TextDecodeUtf8(input, inputLength, buffer, expectedLength + 1, &written);
    CHECK(status == DCP_OK);
    CHECK(written == expectedLength);
    CHECK(memcmp(buffer, expected, expectedLength) == 0);
    CHECK(buffer[expectedLength] == '\0');
}

static void testTextCodec(void)
{
    static const dcpU8 valid[] = {'A', 0xC3, 0xA9, 0xE2, 0x82, 0xAC, 0xF0, 0x9F, 0x98, 0x80};
    static const dcpU8 invalidSpace[] = {0xC3, 0x20};
    static const dcpU8 invalidSpaceExpected[] = {0xEF, 0xBF, 0xBD, 0x20};
    static const dcpU8 invalidTruncated[] = {0xC3};
    static const dcpU8 invalidTruncatedExpected[] = {0xEF, 0xBF, 0xBD};
    static const dcpU8 invalidContinuation[] = {0x80};
    static const dcpU8 invalidOverlong[] = {0xC0, 0x80};
    static const dcpU8 invalidOverlongExpected[] = {0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD};
    static const dcpU8 invalidThree[] = {0xE2, 0x28, 0xA1};
    static const dcpU8 invalidThreeExpected[] = {0xEF, 0xBF, 0xBD, 0x28, 0xEF, 0xBF, 0xBD};
    static const dcpU8 invalidTruncatedThree[] = {0xE2, 0x82};
    static const dcpU8 invalidTruncatedThreeExpected[] = {0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD};
    static const dcpU8 invalidMiddleThree[] = {0xE2, 0x82, 0x28};
    static const dcpU8 invalidMiddleThreeExpected[] = {0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD, 0x28};
    static const dcpU8 invalidSurrogate[] = {0xED, 0xA0, 0x80};
    static const dcpU8 invalidSurrogateExpected[] = {0xEF, 0xBF, 0xBD, 0xEF, 0xBF,
                                                     0xBD, 0xEF, 0xBF, 0xBD};
    static const dcpU8 invalidTruncatedFour[] = {0xF0, 0x9F, 0x98};
    static const dcpU8 invalidTruncatedFourExpected[] = {0xEF, 0xBF, 0xBD, 0xEF, 0xBF,
                                                         0xBD, 0xEF, 0xBF, 0xBD};
    static const dcpU8 invalidMiddleFour[] = {0xF0, 0x9F, 0x28, 0x80};
    static const dcpU8 invalidMiddleFourExpected[] = {0xEF, 0xBF, 0xBD, 0xEF, 0xBF,
                                                      0xBD, 0x28, 0xEF, 0xBF, 0xBD};
    static const dcpU8 invalidHighFour[] = {0xF4, 0x90, 0x80, 0x80};
    static const dcpU8 invalidHighFourExpected[] = {0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD,
                                                    0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD};
    static const dcpU8 invalidOverlongFour[] = {0xF0, 0x80, 0x80, 0x80};
    static const dcpU8 invalidOverlongFourExpected[] = {0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD,
                                                        0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD};
    dcpU8 buffer[64];
    char textBuffer[64];
    dcpSize length;
    DCP_Status status;

    length = 0;
    status =
        DCP_TextEncodeUtf8((const char *)valid, sizeof(valid), buffer, sizeof(buffer), &length);
    CHECK(status == DCP_OK);
    CHECK(length == sizeof(valid));
    CHECK(memcmp(buffer, valid, sizeof(valid)) == 0);

    checkTextDecode(valid, sizeof(valid), valid, sizeof(valid));
    checkTextDecode(invalidSpace, sizeof(invalidSpace), invalidSpaceExpected,
                    sizeof(invalidSpaceExpected));
    checkTextDecode(invalidTruncated, sizeof(invalidTruncated), invalidTruncatedExpected,
                    sizeof(invalidTruncatedExpected));
    checkTextDecode(invalidContinuation, sizeof(invalidContinuation), invalidTruncatedExpected,
                    sizeof(invalidTruncatedExpected));
    checkTextDecode(invalidOverlong, sizeof(invalidOverlong), invalidOverlongExpected,
                    sizeof(invalidOverlongExpected));
    checkTextDecode(invalidThree, sizeof(invalidThree), invalidThreeExpected,
                    sizeof(invalidThreeExpected));
    checkTextDecode(invalidTruncatedThree, sizeof(invalidTruncatedThree),
                    invalidTruncatedThreeExpected, sizeof(invalidTruncatedThreeExpected));
    checkTextDecode(invalidMiddleThree, sizeof(invalidMiddleThree), invalidMiddleThreeExpected,
                    sizeof(invalidMiddleThreeExpected));
    checkTextDecode(invalidSurrogate, sizeof(invalidSurrogate), invalidSurrogateExpected,
                    sizeof(invalidSurrogateExpected));
    checkTextDecode(invalidTruncatedFour, sizeof(invalidTruncatedFour),
                    invalidTruncatedFourExpected, sizeof(invalidTruncatedFourExpected));
    checkTextDecode(invalidMiddleFour, sizeof(invalidMiddleFour), invalidMiddleFourExpected,
                    sizeof(invalidMiddleFourExpected));
    checkTextDecode(invalidHighFour, sizeof(invalidHighFour), invalidHighFourExpected,
                    sizeof(invalidHighFourExpected));
    checkTextDecode(invalidOverlongFour, sizeof(invalidOverlongFour), invalidOverlongFourExpected,
                    sizeof(invalidOverlongFourExpected));

    length = 0;
    status = DCP_TextDecodeUtf8(valid, 0, textBuffer, sizeof(textBuffer), &length);
    CHECK(status == DCP_OK);
    CHECK(length == 0);
    CHECK(textBuffer[0] == '\0');

    length = 0;
    status = DCP_TextEncodeUtf8(DCP_NULL, 0, buffer, sizeof(buffer), &length);
    CHECK(status == DCP_ERROR_INVALID_ARGUMENT);
    status = DCP_TextDecodeUtf8(DCP_NULL, 0, textBuffer, sizeof(textBuffer), &length);
    CHECK(status == DCP_ERROR_INVALID_ARGUMENT);
    status = DCP_TextEncodeUtf8("A", 1, DCP_NULL, 0, &length);
    CHECK(status == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(length == 1);
    status = DCP_TextEncodeUtf8("A", 1, buffer, 1, &length);
    CHECK(status == DCP_OK);
    CHECK(length == 1 && buffer[0] == 'A');
}

static void testSymbolAndTable(void)
{
    static const dcpU8 expected[] = {0,   0,   0,   2, 0, 0, 0, 5, 'a', 'l', 'p', 'h', 'a',
                                     0,   0,   0,   0, 0, 0, 0, 2, 0,   0,   0,   4,   'b',
                                     'e', 't', 'a', 0, 0, 0, 0, 0, 0,   0,   1};
    static const dcpU8 malformedCount[] = {0xFF, 0xFF, 0xFF, 0xFF};
    static const dcpU8 malformedLength[] = {0, 0, 0, 1, 0xFF, 0xFF, 0xFF, 0xFF};
    static const dcpU8 truncatedLength[] = {0, 0, 0, 1, 0, 0};
    DCP_Symbol symbol;
    DCP_SymbolTable *table;
    DCP_SymbolTable *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI32 code;
    dcpBool found;
    dcpSize size;
    dcpU64 occurrences;
    const char *text;
    dcpSize textLength;
    DCP_Status status;

    DCP_SymbolInit(&symbol, 7);
    CHECK(DCP_SymbolIndexValue(&symbol) == 7);
    CHECK(DCP_SymbolNumberOfOccurrences(&symbol) == 0);
    CHECK(DCP_SymbolIncrementAndGet(&symbol) == 1);
    CHECK(DCP_SymbolIncrementAndGet(&symbol) == 2);
    CHECK(DCP_SymbolNumberOfOccurrences(&symbol) == 2);
    CHECK(DCP_SymbolKey(&symbol) == 7);
    CHECK(DCP_SymbolIndexValue(DCP_NULL) == 0);
    CHECK(DCP_SymbolIncrementAndGet(DCP_NULL) == 0);

    CHECK(DCP_SymbolTableCreate(&table, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolTableAdd(table, "alpha", &code) == DCP_OK && code == 0);
    CHECK(DCP_SymbolTableAdd(table, "beta", &code) == DCP_OK && code == 1);
    CHECK(DCP_SymbolTableAdd(table, "alpha", &code) == DCP_OK && code == 0);
    CHECK(DCP_SymbolTableSize(table, &size) == DCP_OK && size == 2);
    CHECK(DCP_SymbolTableGetOccurrences(table, 0, &occurrences) == DCP_OK && occurrences == 2);
    CHECK(DCP_SymbolTableGetOccurrences(table, 1, &occurrences) == DCP_OK && occurrences == 1);
    CHECK(DCP_SymbolTableGetSymbol(table, 1, &text, &textLength) == DCP_OK);
    CHECK(textLength == 4 && memcmp(text, "beta", 4) == 0);
    CHECK(DCP_SymbolTableGetCode(table, "alpha", &code, &found) == DCP_OK);
    CHECK(found != 0 && code == 0);
    CHECK(DCP_SymbolTableGetCode(table, "missing", &code, &found) == DCP_OK && found == 0);
    CHECK(DCP_SymbolTableGetCode(table, DCP_NULL, &code, &found) == DCP_OK && found == 0);
    CHECK(DCP_SymbolTableGetSymbol(table, -1, &text, &textLength) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymbolTableGetSymbol(table, 2, &text, &textLength) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymbolTableGetOccurrences(table, 2, &occurrences) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolTableWrite(table, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == sizeof(expected));
    CHECK(memcmp(DCP_BitOutputData(output), expected, sizeof(expected)) == 0);

    CHECK(DCP_SymbolTableRead(&decoded, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SymbolTableRead(&decoded, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_SymbolTableSize(decoded, &size) == DCP_OK && size == 2);
    CHECK(DCP_SymbolTableGetCode(decoded, "beta", &code, &found) == DCP_OK);
    CHECK(found != 0 && code == 1);
    CHECK(DCP_SymbolTableGetOccurrences(decoded, 0, &occurrences) == DCP_OK && occurrences == 2);
    CHECK(DCP_SymbolTableGetSymbol(decoded, 0, &text, &textLength) == DCP_OK);
    CHECK(textLength == 5 && memcmp(text, "alpha", 5) == 0);
    DCP_SymbolTableDestroy(decoded);

    CHECK(DCP_CreateByteArrayBitInput(&input, expected, sizeof(expected)) == DCP_OK);
    CHECK(DCP_SymbolTableRead(&decoded, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_SymbolTableSize(decoded, &size) == DCP_OK && size == 2);
    DCP_SymbolTableDestroy(decoded);

    CHECK(DCP_CreateByteArrayBitInput(&input, expected, 3) == DCP_OK);
    status = DCP_SymbolTableRead(&decoded, DCP_NULL, input);
    CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformedCount, sizeof(malformedCount)) == DCP_OK);
    status = DCP_SymbolTableRead(&decoded, DCP_NULL, input);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformedLength, sizeof(malformedLength)) == DCP_OK);
    CHECK(DCP_SymbolTableRead(&decoded, DCP_NULL, input) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, truncatedLength, sizeof(truncatedLength)) == DCP_OK);
    CHECK(DCP_SymbolTableRead(&decoded, DCP_NULL, input) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    DCP_SymbolTableDestroy(table);

    {
        DCP_SymbolTable *empty;
        dcpI32 emptyCode;

        CHECK(DCP_SymbolTableCreate(&empty, DCP_NULL) == DCP_OK);
        CHECK(DCP_SymbolTableAdd(empty, "", &emptyCode) == DCP_OK && emptyCode == 0);
        CHECK(DCP_SymbolTableGetSymbol(empty, 0, &text, &textLength) == DCP_OK);
        CHECK(textLength == 0 && text[0] == '\0');
        DCP_SymbolTableDestroy(empty);
    }
}

typedef struct TestCreatorState
{
    DCP_Symbol symbols[4];
    int used;
    int released;
} TestCreatorState;

static DCP_Status testCreator(void *userData, dcpI32 key, DCP_Symbol **symbol)
{
    TestCreatorState *state;

    state = (TestCreatorState *)userData;
    if (state->used >= 4)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    DCP_SymbolInit(&state->symbols[state->used], key);
    *symbol = &state->symbols[state->used];
    state->used++;
    return DCP_OK;
}

static void testReleaser(void *userData, DCP_Symbol *symbol)
{
    TestCreatorState *state;

    (void)symbol;
    state = (TestCreatorState *)userData;
    state->released++;
}

typedef struct TestKeySource
{
    dcpI32 keys[3];
    dcpSize count;
    dcpSize position;
} TestKeySource;

static DCP_Status testKeySourceNext(void *userData, dcpI32 *key, dcpBool *hasNext)
{
    TestKeySource *source;

    source = (TestKeySource *)userData;
    if (source->position >= source->count)
    {
        *hasNext = DCP_FALSE;
        return DCP_OK;
    }
    *key = source->keys[source->position];
    source->position++;
    *hasNext = DCP_TRUE;
    return DCP_OK;
}

static void testMultitonAndIterator(void)
{
    DCP_SymbolMultiton *multiton;
    DCP_Symbol *symbol5;
    DCP_Symbol *symbol7;
    DCP_Symbol other;
    DCP_Symbol *fetched;
    DCP_Symbol *list[2];
    DCP_SymbolIterator *iterator;
    dcpI32 key;
    dcpBool found;
    dcpSize size;
    dcpI32 keys[2];
    TestCreatorState creatorState;

    CHECK(DCP_SymbolMultitonCreate(&multiton, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolMultitonIntern(multiton, 5, &symbol5) == DCP_OK);
    CHECK(DCP_SymbolMultitonIntern(multiton, 7, &symbol7) == DCP_OK);
    CHECK(DCP_SymbolMultitonIntern(multiton, 5, &fetched) == DCP_OK);
    CHECK(fetched == symbol5);
    CHECK(symbol5 != symbol7);
    CHECK(DCP_SymbolKey(symbol5) == 5 && DCP_SymbolKey(symbol7) == 7);
    CHECK(DCP_SymbolMultitonSize(multiton, &size) == DCP_OK && size == 2);
    CHECK(DCP_SymbolMultitonSymbolAt(multiton, 0, &fetched) == DCP_OK && fetched == symbol5);
    CHECK(DCP_SymbolMultitonSymbolAt(multiton, 1, &fetched) == DCP_OK && fetched == symbol7);
    CHECK(DCP_SymbolMultitonSymbolAt(multiton, 2, &fetched) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymbolMultitonGet(multiton, 7, &fetched, &found) == DCP_OK);
    CHECK(found != 0 && fetched == symbol7);
    CHECK(DCP_SymbolMultitonGet(multiton, 9, &fetched, &found) == DCP_OK);
    CHECK(found == 0 && fetched == DCP_NULL);
    CHECK(DCP_SymbolMultitonContainsKey(multiton, 5, &found) == DCP_OK && found != 0);
    CHECK(DCP_SymbolMultitonContainsKey(multiton, 9, &found) == DCP_OK && found == 0);
    CHECK(DCP_SymbolMultitonContains(multiton, symbol5, &found) == DCP_OK && found != 0);
    CHECK(DCP_SymbolMultitonContains(multiton, DCP_NULL, &found) == DCP_OK && found == 0);
    CHECK(DCP_SymbolMultitonKeyOf(multiton, symbol7, &key) == DCP_OK && key == 7);
    DCP_SymbolInit(&other, 5);
    CHECK(DCP_SymbolMultitonContains(multiton, &other, &found) == DCP_OK && found == 0);
    CHECK(DCP_SymbolMultitonKeyOf(multiton, &other, &key) == DCP_ERROR_INVALID_ARGUMENT);

    keys[0] = 2;
    keys[1] = 3;
    CHECK(DCP_SymbolIteratorCreate(&iterator, multiton, keys, 2, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolIteratorHasNext(iterator, &found) == DCP_OK && found != 0);
    CHECK(DCP_SymbolIteratorNext(iterator, &fetched) == DCP_OK);
    CHECK(DCP_SymbolKey(fetched) == 2);
    CHECK(DCP_SymbolIteratorNext(iterator, &fetched) == DCP_OK);
    CHECK(DCP_SymbolKey(fetched) == 3);
    CHECK(DCP_SymbolIteratorHasNext(iterator, &found) == DCP_OK && found == 0);
    CHECK(DCP_SymbolIteratorNext(iterator, &fetched) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_SymbolIteratorDestroy(iterator);
    CHECK(DCP_SymbolMultitonContainsKey(multiton, 2, &found) == DCP_OK && found != 0);
    CHECK(DCP_SymbolMultitonContainsKey(multiton, 3, &found) == DCP_OK && found != 0);

    {
        TestKeySource source;

        source.keys[0] = 4;
        source.keys[1] = 4;
        source.keys[2] = 5;
        source.count = 3;
        source.position = 0;
        CHECK(DCP_SymbolIteratorCreateCallback(&iterator, multiton, testKeySourceNext, &source,
                                               DCP_NULL) == DCP_OK);
        CHECK(DCP_SymbolIteratorNext(iterator, &list[0]) == DCP_OK);
        CHECK(DCP_SymbolIteratorNext(iterator, &list[1]) == DCP_OK);
        CHECK(list[0] == list[1]);
        CHECK(DCP_SymbolIteratorNext(iterator, &list[1]) == DCP_OK);
        CHECK(DCP_SymbolKey(list[1]) == 5);
        CHECK(DCP_SymbolIteratorHasNext(iterator, &found) == DCP_OK && found == 0);
        DCP_SymbolIteratorDestroy(iterator);
    }
    CHECK(DCP_SymbolIteratorCreate(&iterator, multiton, DCP_NULL, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymbolIteratorCreate(&iterator, DCP_NULL, keys, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_SymbolIteratorDestroy(DCP_NULL);

    DCP_SymbolMultitonDestroy(multiton);

    creatorState.used = 0;
    creatorState.released = 0;
    CHECK(DCP_SymbolMultitonCreateWithCreator(&multiton, DCP_NULL, testCreator, testReleaser,
                                              &creatorState) == DCP_OK);
    CHECK(DCP_SymbolMultitonIntern(multiton, 11, &symbol5) == DCP_OK);
    CHECK(DCP_SymbolIndexValue(symbol5) == 11);
    CHECK(DCP_SymbolMultitonIntern(multiton, 11, &fetched) == DCP_OK && fetched == symbol5);
    CHECK(DCP_SymbolMultitonKeyOf(multiton, symbol5, &key) == DCP_OK && key == 11);
    DCP_SymbolMultitonDestroy(multiton);
    CHECK(creatorState.released == 1);
}

static void testTrieAndStringTrie(void)
{
    static const dcpU8 expectedTrie[] = {0,   0,   0,   4,   0,   0,   0,   3, 'c', 'a', 'r',
                                         0,   0,   0,   3,   'c', 'a', 't', 0, 0,   0,   4,
                                         'c', 'a', 'r', 't', 0,   0,   0,   3, 'd', 'o', 'g'};
    static const dcpU8 malformedCount[] = {0xFF, 0xFF, 0xFF, 0xFF};
    static const dcpU8 malformedLength[] = {0, 0, 0, 1, 0xFF, 0xFF, 0xFF, 0xFF};
    DCP_Trie *trie;
    DCP_StringTrie *stringTrie;
    DCP_StringTrie *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI32 tokens[4];
    dcpI32 code;
    dcpSize size;
    dcpSize prefixLength;
    dcpBool contains;
    dcpBool startsWith;
    const char *word;
    dcpSize wordLength;
    DCP_Status status;

    CHECK(DCP_TrieCreate(&trie, DCP_NULL) == DCP_OK);
    tokens[0] = 1;
    tokens[1] = 2;
    CHECK(DCP_TrieInsert(trie, tokens, 2, 7) == DCP_OK);
    tokens[2] = 3;
    CHECK(DCP_TrieInsert(trie, tokens, 3, 8) == DCP_OK);
    tokens[0] = 5;
    CHECK(DCP_TrieInsert(trie, tokens, 1, 9) == DCP_OK);
    CHECK(DCP_TrieSize(trie, &size) == DCP_OK && size == 3);
    tokens[0] = 1;
    tokens[1] = 2;
    CHECK(DCP_TrieContains(trie, tokens, 2, &contains) == DCP_OK && contains != 0);
    CHECK(DCP_TrieContains(trie, tokens, 1, &contains) == DCP_OK && contains == 0);
    CHECK(DCP_TrieStartsWith(trie, tokens, 1, &startsWith) == DCP_OK && startsWith != 0);
    CHECK(DCP_TrieCodeFor(trie, tokens, 2, &code) == DCP_OK && code == 7);
    CHECK(DCP_TrieCodeFor(trie, tokens, 1, &code) == DCP_OK && code == -1);
    tokens[2] = 3;
    tokens[3] = 4;
    CHECK(DCP_TrieLongestPrefixLength(trie, tokens, 4, 0, &prefixLength) == DCP_OK &&
          prefixLength == 3);
    CHECK(DCP_TrieLongestPrefixLength(trie, tokens, 4, 1, &prefixLength) == DCP_OK &&
          prefixLength == 0);
    CHECK(DCP_TrieLongestPrefixLength(trie, tokens, 4, 5, &prefixLength) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TrieLongestPrefixLength(trie, DCP_NULL, 0, 0, &prefixLength) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TrieInsert(trie, DCP_NULL, 1, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TrieContains(trie, DCP_NULL, 0, &contains) == DCP_OK && contains == 0);
    CHECK(DCP_TrieStartsWith(trie, DCP_NULL, 0, &startsWith) == DCP_OK && startsWith == 0);
    CHECK(DCP_TrieCodeFor(trie, DCP_NULL, 0, &code) == DCP_OK && code == -1);
    tokens[0] = 1;
    tokens[1] = 2;
    CHECK(DCP_TrieInsert(trie, tokens, 2, 99) == DCP_OK);
    CHECK(DCP_TrieSize(trie, &size) == DCP_OK && size == 3);
    CHECK(DCP_TrieCodeFor(trie, tokens, 2, &code) == DCP_OK && code == 99);
    CHECK(DCP_TrieInsert(trie, tokens, 0, 42) == DCP_OK);
    CHECK(DCP_TrieContains(trie, tokens, 0, &contains) == DCP_OK && contains != 0);
    CHECK(DCP_TrieCodeFor(trie, tokens, 0, &code) == DCP_OK && code == 42);
    CHECK(DCP_TrieClear(trie) == DCP_OK);
    CHECK(DCP_TrieSize(trie, &size) == DCP_OK && size == 0);
    CHECK(DCP_TrieContains(trie, tokens, 2, &contains) == DCP_OK && contains == 0);
    DCP_TrieDestroy(trie);

    CHECK(DCP_StringTrieCreate(&stringTrie, DCP_NULL) == DCP_OK);
    CHECK(DCP_StringTrieInsert(stringTrie, "car") == DCP_OK);
    CHECK(DCP_StringTrieInsert(stringTrie, "cat") == DCP_OK);
    CHECK(DCP_StringTrieInsert(stringTrie, "cart") == DCP_OK);
    CHECK(DCP_StringTrieInsert(stringTrie, "dog") == DCP_OK);
    CHECK(DCP_StringTrieSize(stringTrie, &size) == DCP_OK && size == 4);
    CHECK(DCP_StringTrieContains(stringTrie, "car", &contains) == DCP_OK && contains != 0);
    CHECK(DCP_StringTrieContains(stringTrie, "cart", &contains) == DCP_OK && contains != 0);
    CHECK(DCP_StringTrieContains(stringTrie, "ca", &contains) == DCP_OK && contains == 0);
    CHECK(DCP_StringTrieStartsWith(stringTrie, "ca", &startsWith) == DCP_OK && startsWith != 0);
    CHECK(DCP_StringTrieStartsWith(stringTrie, "do", &startsWith) == DCP_OK && startsWith != 0);
    CHECK(DCP_StringTrieStartsWith(stringTrie, "dx", &startsWith) == DCP_OK && startsWith == 0);
    CHECK(DCP_StringTrieStartsWith(stringTrie, "ca", &startsWith) == DCP_OK);
    CHECK(DCP_StringTrieCodeFor(stringTrie, "car", &code) == DCP_OK && code == -1);
    CHECK(DCP_StringTrieInsert(stringTrie, "car") == DCP_OK);
    CHECK(DCP_StringTrieSize(stringTrie, &size) == DCP_OK && size == 4);
    CHECK(DCP_StringTrieWordAt(stringTrie, 0, &word, &wordLength) == DCP_OK);
    CHECK(wordLength == 3 && memcmp(word, "car", 3) == 0);
    CHECK(DCP_StringTrieWordAt(stringTrie, 3, &word, &wordLength) == DCP_OK);
    CHECK(wordLength == 3 && memcmp(word, "dog", 3) == 0);
    CHECK(DCP_StringTrieWordAt(stringTrie, 4, &word, &wordLength) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_StringTrieInsert(stringTrie, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_StringTrieContains(stringTrie, DCP_NULL, &contains) == DCP_OK && contains == 0);
    CHECK(DCP_StringTrieStartsWith(stringTrie, DCP_NULL, &startsWith) == DCP_OK && startsWith == 0);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_StringTrieWrite(stringTrie, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == sizeof(expectedTrie));
    CHECK(memcmp(DCP_BitOutputData(output), expectedTrie, sizeof(expectedTrie)) == 0);

    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_StringTrieRead(&decoded, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_StringTrieSize(decoded, &size) == DCP_OK && size == 4);
    CHECK(DCP_StringTrieContains(decoded, "cat", &contains) == DCP_OK && contains != 0);
    CHECK(DCP_StringTrieContains(decoded, "ca", &contains) == DCP_OK && contains == 0);
    DCP_StringTrieDestroy(decoded);

    CHECK(DCP_CreateByteArrayBitInput(&input, expectedTrie, sizeof(expectedTrie)) == DCP_OK);
    CHECK(DCP_StringTrieRead(&decoded, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_StringTrieWordAt(decoded, 2, &word, &wordLength) == DCP_OK);
    CHECK(wordLength == 4 && memcmp(word, "cart", 4) == 0);
    DCP_StringTrieDestroy(decoded);

    CHECK(DCP_CreateByteArrayBitInput(&input, expectedTrie, 5) == DCP_OK);
    status = DCP_StringTrieRead(&decoded, DCP_NULL, input);
    CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    CHECK(DCP_CreateByteArrayBitInput(&input, malformedCount, sizeof(malformedCount)) == DCP_OK);
    status = DCP_StringTrieRead(&decoded, DCP_NULL, input);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    CHECK(DCP_CreateByteArrayBitInput(&input, malformedLength, sizeof(malformedLength)) == DCP_OK);
    status = DCP_StringTrieRead(&decoded, DCP_NULL, input);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_StringTrieInsert(stringTrie, "") == DCP_OK);
    CHECK(DCP_StringTrieContains(stringTrie, "", &contains) == DCP_OK && contains != 0);
    CHECK(DCP_StringTrieClear(stringTrie) == DCP_OK);
    CHECK(DCP_StringTrieSize(stringTrie, &size) == DCP_OK && size == 0);
    CHECK(DCP_StringTrieContains(stringTrie, "car", &contains) == DCP_OK && contains == 0);
    CHECK(DCP_StringTrieInsert(stringTrie, "caf\xC3\xA9") == DCP_OK);
    CHECK(DCP_StringTrieContains(stringTrie, "caf\xC3\xA9", &contains) == DCP_OK && contains != 0);
    CHECK(DCP_StringTrieStartsWith(stringTrie, "caf", &startsWith) == DCP_OK && startsWith != 0);
    DCP_StringTrieDestroy(stringTrie);
}

static DCP_Status customSymbolKey(void *userData, const DCP_Symbol *symbol, dcpI32 *key)
{
    dcpI32 offset;

    offset = *(const dcpI32 *)userData;
    *key = DCP_SymbolKey(symbol) + offset;
    return DCP_OK;
}

static void checkSymbolSequenceGolden(const DCP_Symbol *const *symbols, dcpSize count,
                                      const dcpU8 *expected, dcpSize expectedLength)
{
    DCP_BitOutput *output;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolSequenceWrite(output, symbols, count) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == expectedLength);
    CHECK(memcmp(DCP_BitOutputData(output), expected, expectedLength) == 0);
    DCP_DestroyBitOutput(output);
}

static void testSymbolSequenceCODEC(void)
{
    DCP_Symbol symbols[4];
    const DCP_Symbol *pointers[4];
    DCP_SymbolSequence *sequence;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI32 keys[4];
    dcpI32 key;
    dcpI32 offset;
    dcpSize count;
    dcpSize size;
    DCP_Symbol symbol;
    DCP_Status status;
    dcpU32 i;

    DCP_SymbolInit(&symbols[0], 0);
    DCP_SymbolInit(&symbols[1], 1);
    DCP_SymbolInit(&symbols[2], -5);
    DCP_SymbolInit(&symbols[3], 2);
    pointers[0] = &symbols[0];
    pointers[1] = &symbols[1];
    pointers[2] = &symbols[2];
    pointers[3] = &symbols[3];

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolSequenceWrite(output, pointers, 3) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SymbolSequenceRead(&sequence, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_SymbolSequenceCount(sequence, &count) == DCP_OK && count == 3);
    CHECK(DCP_SymbolSequenceKeyAt(sequence, 0, &key) == DCP_OK && key == 0);
    CHECK(DCP_SymbolSequenceKeyAt(sequence, 1, &key) == DCP_OK && key == 1);
    CHECK(DCP_SymbolSequenceKeyAt(sequence, 2, &key) == DCP_OK && key == -5);
    CHECK(DCP_SymbolSequenceKeyAt(sequence, 3, &key) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymbolSequenceSymbolAt(sequence, 2, &symbol) == DCP_OK);
    CHECK(DCP_SymbolKey(&symbol) == -5);
    CHECK(DCP_SymbolNumberOfOccurrences(&symbol) == 0);
    DCP_SymbolSequenceDestroy(sequence);

    offset = 10;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolSequenceWriteWithKey(output, pointers, 3, customSymbolKey, &offset) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SymbolSequenceRead(&sequence, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_SymbolSequenceCount(sequence, &count) == DCP_OK && count == 3);
    CHECK(DCP_SymbolSequenceKeyAt(sequence, 0, &key) == DCP_OK && key == 10);
    CHECK(DCP_SymbolSequenceKeyAt(sequence, 1, &key) == DCP_OK && key == 11);
    CHECK(DCP_SymbolSequenceKeyAt(sequence, 2, &key) == DCP_OK && key == 5);
    DCP_SymbolSequenceDestroy(sequence);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolSequenceWrite(output, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 4);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SymbolSequenceRead(&sequence, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_SymbolSequenceCount(sequence, &count) == DCP_OK && count == 0);
    CHECK(DCP_SymbolSequenceKeyAt(sequence, 0, &key) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_SymbolSequenceDestroy(sequence);

    pointers[0] = &symbols[3];
    pointers[1] = &symbols[3];
    pointers[2] = &symbols[3];
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolSequenceWrite(output, pointers, 3) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SymbolSequenceRead(&sequence, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_SymbolSequenceCount(sequence, &count) == DCP_OK && count == 3);
    for (i = 0; i < 3; i++)
    {
        CHECK(DCP_SymbolSequenceKeyAt(sequence, (dcpSize)i, &key) == DCP_OK && key == 2);
    }
    DCP_SymbolSequenceDestroy(sequence);

    DCP_SymbolInit(&symbols[0], -2147483647 - 1);
    DCP_SymbolInit(&symbols[1], -1);
    DCP_SymbolInit(&symbols[2], 0);
    DCP_SymbolInit(&symbols[3], 2147483647);
    pointers[0] = &symbols[0];
    pointers[1] = &symbols[1];
    pointers[2] = &symbols[2];
    pointers[3] = &symbols[3];
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SymbolSequenceWrite(output, pointers, 4) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SymbolSequenceRead(&sequence, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_SymbolSequenceCount(sequence, &count) == DCP_OK && count == 4);
    keys[0] = -2147483647 - 1;
    keys[1] = -1;
    keys[2] = 0;
    keys[3] = 2147483647;
    for (i = 0; i < 4; i++)
    {
        CHECK(DCP_SymbolSequenceKeyAt(sequence, (dcpSize)i, &key) == DCP_OK);
        CHECK(key == keys[i]);
    }
    DCP_SymbolSequenceDestroy(sequence);

    {
        static const dcpU8 expectedSimple[] = {0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 5, 0,   1,
                                               0, 0, 0, 0, 0, 2, 0, 0, 0, 1, 0, 2, 0xB0};
        static const dcpU8 expectedWeighted[] = {0, 0, 0, 7, 0, 0, 0, 4, 0,    0,   0, 8,
                                                 0, 1, 0, 0, 0, 5, 0, 2, 0,    0,   0, 1,
                                                 0, 3, 0, 0, 0, 3, 0, 3, 0xBB, 0x40};
        static const dcpU8 expectedSingle[] = {0, 0, 0, 3, 0, 0, 0, 1, 0, 0, 0, 2, 0, 1, 0};
        DCP_Symbol goldenSymbols[4];
        const DCP_Symbol *goldenPointers[7];

        DCP_SymbolInit(&goldenSymbols[0], 0);
        DCP_SymbolInit(&goldenSymbols[1], 1);
        DCP_SymbolInit(&goldenSymbols[2], 5);
        goldenPointers[0] = &goldenSymbols[0];
        goldenPointers[1] = &goldenSymbols[1];
        goldenPointers[2] = &goldenSymbols[2];
        checkSymbolSequenceGolden(goldenPointers, 3, expectedSimple, sizeof(expectedSimple));

        DCP_SymbolInit(&goldenSymbols[0], 5);
        DCP_SymbolInit(&goldenSymbols[1], 3);
        DCP_SymbolInit(&goldenSymbols[2], 8);
        DCP_SymbolInit(&goldenSymbols[3], 1);
        goldenPointers[0] = &goldenSymbols[0];
        goldenPointers[1] = &goldenSymbols[1];
        goldenPointers[2] = &goldenSymbols[2];
        goldenPointers[3] = &goldenSymbols[3];
        goldenPointers[4] = &goldenSymbols[0];
        goldenPointers[5] = &goldenSymbols[2];
        goldenPointers[6] = &goldenSymbols[2];
        checkSymbolSequenceGolden(goldenPointers, 7, expectedWeighted, sizeof(expectedWeighted));

        DCP_SymbolInit(&goldenSymbols[0], 2);
        goldenPointers[0] = &goldenSymbols[0];
        goldenPointers[1] = &goldenSymbols[0];
        goldenPointers[2] = &goldenSymbols[0];
        checkSymbolSequenceGolden(goldenPointers, 3, expectedSingle, sizeof(expectedSingle));
    }

    {
        static const dcpU8 malformedCount[] = {0xFF, 0xFF, 0xFF, 0xFF};
        static const dcpU8 malformedAlphabet[] = {0, 0, 0, 1, 0, 0, 0, 0};
        static const dcpU8 unsupportedAlphabet[] = {0, 0, 0, 1, 0, 0, 1, 1};
        static const dcpU8 truncated[] = {0, 0, 0, 1};

        CHECK(DCP_CreateByteArrayBitInput(&input, malformedCount, sizeof(malformedCount)) ==
              DCP_OK);
        status = DCP_SymbolSequenceRead(&sequence, DCP_NULL, input);
        CHECK(status == DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(input);
        CHECK(DCP_CreateByteArrayBitInput(&input, malformedAlphabet, sizeof(malformedAlphabet)) ==
              DCP_OK);
        status = DCP_SymbolSequenceRead(&sequence, DCP_NULL, input);
        CHECK(status == DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(input);
        CHECK(DCP_CreateByteArrayBitInput(&input, unsupportedAlphabet,
                                          sizeof(unsupportedAlphabet)) == DCP_OK);
        status = DCP_SymbolSequenceRead(&sequence, DCP_NULL, input);
        CHECK(status == DCP_ERROR_UNSUPPORTED);
        DCP_DestroyBitInput(input);
        CHECK(DCP_CreateByteArrayBitInput(&input, truncated, sizeof(truncated)) == DCP_OK);
        status = DCP_SymbolSequenceRead(&sequence, DCP_NULL, input);
        CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitInput(input);
    }

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 1) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 3) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 0) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 16, 1) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 1) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 16, 1) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 2) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 16, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_SymbolSequenceRead(&sequence, DCP_NULL, input);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 1) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 1) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 0) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 16, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(output, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_SymbolSequenceRead(&sequence, DCP_NULL, input);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_SymbolSequenceRead(&sequence, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SymbolSequenceCount(DCP_NULL, &size) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_SymbolSequenceDestroy(DCP_NULL);
}

typedef struct TestMapOpsState
{
    dcpU32 bits;
} TestMapOpsState;

static DCP_Status mapValueRead(void *userData, DCP_BitInput *input, void *value)
{
    TestMapOpsState *state;
    dcpU64 decoded;
    DCP_Status status;

    state = (TestMapOpsState *)userData;
    status = DCP_UnsignedIntegerRead(input, state->bits, &decoded);
    if (status != DCP_OK)
    {
        return status;
    }
    *(dcpU32 *)value = (dcpU32)decoded;
    return DCP_OK;
}

static DCP_Status mapValueWrite(void *userData, DCP_BitOutput *output, const void *value)
{
    TestMapOpsState *state;

    state = (TestMapOpsState *)userData;
    return DCP_UnsignedIntegerWrite(output, state->bits, (dcpU64)(*(const dcpU32 *)value));
}

static void testMapSerDe(void)
{
    TestMapOpsState state;
    DCP_ValueOps ops;
    DCP_MapSerDe *map;
    DCP_MapSerDe *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU32 key;
    dcpU32 value;
    dcpU32 previous;
    dcpSize size;
    dcpBool found;
    dcpBool replaced;
    DCP_Status status;

    state.bits = 32;
    ops.userData = &state;
    ops.valueSize = sizeof(dcpU32);
    ops.read = mapValueRead;
    ops.write = mapValueWrite;
    ops.copy = DCP_NULL;
    ops.equals = DCP_NULL;

    CHECK(DCP_MapSerDeCreate(&map, DCP_NULL, &ops, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MapSerDeCreate(&map, &ops, &ops, DCP_NULL) == DCP_OK);
    key = 1;
    value = 10;
    CHECK(DCP_MapSerDePut(map, &key, &value, DCP_NULL, &replaced) == DCP_OK && replaced == 0);
    key = 2;
    value = 20;
    CHECK(DCP_MapSerDePut(map, &key, &value, DCP_NULL, &replaced) == DCP_OK && replaced == 0);
    key = 1;
    value = 11;
    previous = 0;
    CHECK(DCP_MapSerDePut(map, &key, &value, &previous, &replaced) == DCP_OK && replaced != 0);
    CHECK(previous == 10);
    CHECK(DCP_MapSerDeSize(map, &size) == DCP_OK && size == 2);
    key = 1;
    CHECK(DCP_MapSerDeGet(map, &key, &value, &found) == DCP_OK && found != 0 && value == 11);
    key = 3;
    CHECK(DCP_MapSerDeGet(map, &key, &value, &found) == DCP_OK && found == 0);
    CHECK(DCP_MapSerDeGet(map, DCP_NULL, &value, &found) == DCP_OK && found == 0);
    CHECK(DCP_MapSerDeEntryAt(map, 0, &key, &value) == DCP_OK && key == 1 && value == 11);
    CHECK(DCP_MapSerDeEntryAt(map, 1, &key, &value) == DCP_OK && key == 2 && value == 20);
    CHECK(DCP_MapSerDeEntryAt(map, 2, &key, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MapSerDePut(map, DCP_NULL, &value, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_MapSerDeWrite(map, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 20);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_MapSerDeRead(&decoded, &ops, &ops, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_MapSerDeSize(decoded, &size) == DCP_OK && size == 2);
    CHECK(DCP_MapSerDeEntryAt(decoded, 0, &key, &value) == DCP_OK && key == 1 && value == 11);
    CHECK(DCP_MapSerDeEntryAt(decoded, 1, &key, &value) == DCP_OK && key == 2 && value == 20);
    DCP_MapSerDeDestroy(decoded);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 2) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 1) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 10) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 1) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 20) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_MapSerDeRead(&decoded, &ops, &ops, DCP_NULL, input) == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_MapSerDeSize(decoded, &size) == DCP_OK && size == 1);
    key = 1;
    CHECK(DCP_MapSerDeGet(decoded, &key, &value, &found) == DCP_OK && found != 0 && value == 20);
    DCP_MapSerDeDestroy(decoded);

    {
        static const dcpU8 malformedCount[] = {0xFF, 0xFF, 0xFF, 0xFF};
        static const dcpU8 truncated[] = {0, 0};

        CHECK(DCP_CreateByteArrayBitInput(&input, malformedCount, sizeof(malformedCount)) ==
              DCP_OK);
        status = DCP_MapSerDeRead(&decoded, &ops, &ops, DCP_NULL, input);
        CHECK(status == DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(input);
        CHECK(DCP_CreateByteArrayBitInput(&input, truncated, sizeof(truncated)) == DCP_OK);
        status = DCP_MapSerDeRead(&decoded, &ops, &ops, DCP_NULL, input);
        CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitInput(input);
    }

    DCP_MapSerDeDestroy(map);
}

static void testObjectValueRoundTrip(const DCP_ObjectValue *value)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_ObjectValue decoded;
    dcpU64 leftBits;
    dcpU64 rightBits;
    DCP_Status status;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ObjectSerDeWrite(output, value) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_ObjectSerDeRead(input, DCP_NULL, &decoded);
    CHECK(status == DCP_OK);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(decoded.type == value->type);
    switch (value->type)
    {
    case DCP_OBJECT_NULL:
        break;
    case DCP_OBJECT_BOOLEAN:
        CHECK(decoded.value.booleanValue == value->value.booleanValue);
        break;
    case DCP_OBJECT_INTEGER:
        CHECK(decoded.value.integerValue == value->value.integerValue);
        break;
    case DCP_OBJECT_LONG:
        CHECK(decoded.value.longValue == value->value.longValue);
        break;
    case DCP_OBJECT_DOUBLE:
        leftBits = 0;
        rightBits = 0;
        memcpy(&leftBits, &value->value.doubleValue, sizeof(double));
        memcpy(&rightBits, &decoded.value.doubleValue, sizeof(double));
        CHECK(leftBits == rightBits);
        break;
    case DCP_OBJECT_STRING:
        CHECK(decoded.value.text.length == value->value.text.length);
        if (value->value.text.length == 0)
        {
            CHECK(decoded.value.text.data != DCP_NULL);
        }
        else
        {
            CHECK(memcmp(decoded.value.text.data, value->value.text.data,
                         value->value.text.length) == 0);
        }
        break;
    case DCP_OBJECT_BYTES:
        CHECK(decoded.value.bytes.length == value->value.bytes.length);
        if (value->value.bytes.length != 0)
        {
            CHECK(decoded.value.bytes.data != DCP_NULL);
            CHECK(memcmp(decoded.value.bytes.data, value->value.bytes.data,
                         value->value.bytes.length) == 0);
        }
        break;
    default:
        CHECK(0);
        break;
    }
    DCP_ObjectValueDestroy(&decoded, DCP_NULL);
}

static void checkObjectGolden(const DCP_ObjectValue *value, const dcpU8 *expected,
                              dcpSize expectedLength)
{
    DCP_BitOutput *output;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ObjectSerDeWrite(output, value) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == expectedLength);
    CHECK(memcmp(DCP_BitOutputData(output), expected, expectedLength) == 0);
    DCP_DestroyBitOutput(output);
}

static void testObjectSerDe(void)
{
    DCP_ObjectValue value;
    DCP_ObjectValue decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI32 intValues[4];
    dcpI64 longValues[5];
    double doubleValues[3];
    static const dcpU8 byteData[] = {1, 2, 3};
    static const dcpU8 invalidUtf8[] = {0xC3, 0x20};
    static const char invalidUtf8Expected[] = "\xEF\xBF\xBD ";
    dcpU32 i;
    DCP_Status status;

    DCP_ObjectValueInit(&value);
    testObjectValueRoundTrip(&value);

    value.type = DCP_OBJECT_BOOLEAN;
    value.value.booleanValue = DCP_TRUE;
    testObjectValueRoundTrip(&value);
    value.value.booleanValue = DCP_FALSE;
    testObjectValueRoundTrip(&value);

    intValues[0] = 0;
    intValues[1] = -42;
    intValues[2] = 2147483647;
    intValues[3] = -2147483647 - 1;
    for (i = 0; i < 4; i++)
    {
        value.type = DCP_OBJECT_INTEGER;
        value.value.integerValue = intValues[i];
        testObjectValueRoundTrip(&value);
    }

    longValues[0] = 0;
    longValues[1] = -1;
    longValues[2] = (dcpI64)1234567890L * (dcpI64)1000 + (dcpI64)123;
    longValues[3] = DCP_I64_MAX;
    longValues[4] = DCP_I64_MIN;
    for (i = 0; i < 5; i++)
    {
        value.type = DCP_OBJECT_LONG;
        value.value.longValue = longValues[i];
        testObjectValueRoundTrip(&value);
    }

    doubleValues[0] = 0.0;
    doubleValues[1] = -2.5;
    doubleValues[2] = 3.141592653589793;
    for (i = 0; i < 3; i++)
    {
        value.type = DCP_OBJECT_DOUBLE;
        value.value.doubleValue = doubleValues[i];
        testObjectValueRoundTrip(&value);
    }

    value.type = DCP_OBJECT_STRING;
    value.value.text.data = "hello";
    value.value.text.length = 5;
    testObjectValueRoundTrip(&value);
    value.value.text.data = "";
    value.value.text.length = 0;
    testObjectValueRoundTrip(&value);
    value.value.text.data = "caf\xC3\xA9 \xE2\x82\xAC \xF0\x9F\x98\x80";
    value.value.text.length = strlen(value.value.text.data);
    testObjectValueRoundTrip(&value);

    value.type = DCP_OBJECT_BYTES;
    value.value.bytes.data = byteData;
    value.value.bytes.length = sizeof(byteData);
    testObjectValueRoundTrip(&value);
    value.value.bytes.data = DCP_NULL;
    value.value.bytes.length = 0;
    testObjectValueRoundTrip(&value);

    {
        static const dcpU8 expectedNull[] = {0x00};
        static const dcpU8 expectedBoolean[] = {0x01, 0x80};
        static const dcpU8 expectedInteger[] = {0x02, 0x80, 0x00, 0x00, 0x15, 0x00};
        static const dcpU8 expectedLong[] = {0x03, 0x00, 0x00, 0x00, 0x8F,
                                             0xB8, 0xFD, 0x82, 0x65, 0x80};
        static const dcpU8 expectedDouble[] = {0x04, 0xC0, 0x04, 0x00, 0x00,
                                               0x00, 0x00, 0x00, 0x00};
        static const dcpU8 expectedString[] = {0x05, 0x00, 0x00, 0x00, 0x05,
                                               0x68, 0x65, 0x6C, 0x6C, 0x6F};
        static const dcpU8 expectedBytes[] = {0x06, 0x00, 0x00, 0x00, 0x03, 0x01, 0x02, 0x03};
        DCP_ObjectValue golden;

        DCP_ObjectValueInit(&golden);
        checkObjectGolden(&golden, expectedNull, sizeof(expectedNull));
        golden.type = DCP_OBJECT_BOOLEAN;
        golden.value.booleanValue = DCP_TRUE;
        checkObjectGolden(&golden, expectedBoolean, sizeof(expectedBoolean));
        golden.type = DCP_OBJECT_INTEGER;
        golden.value.integerValue = -42;
        checkObjectGolden(&golden, expectedInteger, sizeof(expectedInteger));
        golden.type = DCP_OBJECT_LONG;
        golden.value.longValue = (dcpI64)1234567890L * (dcpI64)1000 + (dcpI64)123;
        checkObjectGolden(&golden, expectedLong, sizeof(expectedLong));
        golden.type = DCP_OBJECT_DOUBLE;
        golden.value.doubleValue = -2.5;
        checkObjectGolden(&golden, expectedDouble, sizeof(expectedDouble));
        golden.type = DCP_OBJECT_STRING;
        golden.value.text.data = "hello";
        golden.value.text.length = 5;
        checkObjectGolden(&golden, expectedString, sizeof(expectedString));
        golden.type = DCP_OBJECT_BYTES;
        golden.value.bytes.data = byteData;
        golden.value.bytes.length = sizeof(byteData);
        checkObjectGolden(&golden, expectedBytes, sizeof(expectedBytes));
    }

    DCP_ObjectValueInit(DCP_NULL);
    DCP_ObjectValueDestroy(DCP_NULL, DCP_NULL);
    CHECK(DCP_ObjectSerDeWrite(DCP_NULL, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ObjectSerDeWrite(DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ObjectSerDeRead(DCP_NULL, DCP_NULL, &decoded) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ObjectSerDeRead(DCP_NULL, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    {
        static const dcpU8 unknownTag[] = {99};
        static const dcpU8 emptyData[] = {0};

        CHECK(DCP_CreateByteArrayBitInput(&input, unknownTag, sizeof(unknownTag)) == DCP_OK);
        status = DCP_ObjectSerDeRead(input, DCP_NULL, &decoded);
        CHECK(status == DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(input);
        CHECK(DCP_CreateByteArrayBitInput(&input, emptyData, 0) == DCP_OK);
        status = DCP_ObjectSerDeRead(input, DCP_NULL, &decoded);
        CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitInput(input);
    }

    DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
    CHECK(DCP_UnsignedIntegerWrite(output, 8, 5) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 0xFFFFFFFFU) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_ObjectSerDeRead(input, DCP_NULL, &decoded);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 8, 3) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(output, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 64, ((dcpU64)1 << 63)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_ObjectSerDeRead(input, DCP_NULL, &decoded);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 8, 2) == DCP_OK);
    CHECK(DCP_IntegerWrite(output, 33, (dcpI64)((((dcpU64)1) << 32) - 1)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ObjectSerDeRead(input, DCP_NULL, &decoded) == DCP_OK);
    CHECK(decoded.type == DCP_OBJECT_INTEGER && decoded.value.integerValue == -1);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 8, 5) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, sizeof(invalidUtf8)) == DCP_OK);
    CHECK(DCP_BitOutputWriteBytes(output, invalidUtf8, sizeof(invalidUtf8)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ObjectSerDeRead(input, DCP_NULL, &decoded) == DCP_OK);
    CHECK(decoded.type == DCP_OBJECT_STRING);
    CHECK(decoded.value.text.length == strlen(invalidUtf8Expected));
    CHECK(memcmp(decoded.value.text.data, invalidUtf8Expected, decoded.value.text.length) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_ObjectValueDestroy(&decoded, DCP_NULL);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 8, 5) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 32, 5) == DCP_OK);
    CHECK(DCP_BitOutputWriteByte(output, 'a') == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_ObjectSerDeRead(input, DCP_NULL, &decoded);
    CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

int main(void)
{
    testTextCodec();
    testSymbolAndTable();
    testMultitonAndIterator();
    testTrieAndStringTrie();
    testSymbolSequenceCODEC();
    testMapSerDe();
    testObjectSerDe();

    if (gFailures != 0)
    {
        printf("%d symbol/object test(s) failed\n", gFailures);
        return 1;
    }
    printf("all symbol/object tests passed\n");
    return 0;
}
