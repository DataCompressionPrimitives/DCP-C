#include "dcp/dcp.h"
#include "dcp/cont/vops.h"
#include "dcp/cont/array.h"
#include "dcp/cont/iarray.h"
#include "dcp/cont/sarray.h"
#include "dcp/codes/xform.h"
#include "dcp/codes/chain.h"
#include "dcp/codes/graph.h"

#include <stdio.h>
#include <string.h>

static int gFailures = 0;
static dcpU32 gValueBits = 8;

#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                            \
            gFailures++;                                                                           \
        }                                                                                          \
    } while (0)

typedef struct TestKey
{
    int key;
} TestKey;

static DCP_Status testValueRead(void *userData, DCP_BitInput *input, void *value)
{
    dcpU32 bits;
    dcpU64 decoded;
    DCP_Status status;

    bits = *(const dcpU32 *)userData;
    status = DCP_UnsignedIntegerRead(input, bits, &decoded);
    if (status != DCP_OK)
    {
        return status;
    }
    *(dcpU32 *)value = (dcpU32)decoded;
    return DCP_OK;
}

static DCP_Status testValueWrite(void *userData, DCP_BitOutput *output, const void *value)
{
    dcpU32 bits;

    bits = *(const dcpU32 *)userData;
    return DCP_UnsignedIntegerWrite(output, bits, (dcpU64)(*(const dcpU32 *)value));
}

static DCP_Status testValueCopy(void *userData, void *destination, const void *source)
{
    (void)userData;
    *(dcpU32 *)destination = *(const dcpU32 *)source;
    return DCP_OK;
}

static dcpBool testValueEquals(void *userData, const void *left, const void *right)
{
    (void)userData;
    return *(const dcpU32 *)left == *(const dcpU32 *)right ? DCP_TRUE : DCP_FALSE;
}

static void testMakeValueOps(DCP_ValueOps *ops)
{
    ops->userData = &gValueBits;
    ops->valueSize = sizeof(dcpU32);
    ops->read = testValueRead;
    ops->write = testValueWrite;
    ops->copy = testValueCopy;
    ops->equals = testValueEquals;
}

static DCP_Status testCheckedLength(const void *hint, dcpU64 *length)
{
    const dcpU64 *lengthValue;

    if (hint == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    lengthValue = (const dcpU64 *)hint;
    *length = *lengthValue;
    return DCP_OK;
}

static DCP_Status testXorForward(void *userData, DCP_BitOutput *output, DCP_BitInput *input,
                                 const void *hint)
{
    const TestKey *key;
    dcpU64 length;
    dcpU64 index;
    dcpU8 value;
    dcpU8 encoded;
    DCP_Status status;

    key = (const TestKey *)userData;
    status = testCheckedLength(hint, &length);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        status = DCP_BitInputReadByte(input, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        encoded = (dcpU8)((((dcpU32)value) ^ ((dcpU32)key->key)) & 0xFFU);
        status = DCP_BitOutputWriteByte(output, encoded);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static DCP_Status testXorInverse(void *userData, DCP_BitOutput *output, DCP_BitInput *input,
                                 const void *hint)
{
    return testXorForward(userData, output, input, hint);
}

static DCP_Status testAddForward(void *userData, DCP_BitOutput *output, DCP_BitInput *input,
                                 const void *hint)
{
    const TestKey *key;
    dcpU64 length;
    dcpU64 index;
    dcpU8 value;
    dcpU8 encoded;
    DCP_Status status;

    key = (const TestKey *)userData;
    status = testCheckedLength(hint, &length);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        status = DCP_BitInputReadByte(input, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        encoded = (dcpU8)((((dcpU32)value) + ((dcpU32)key->key)) & 0xFFU);
        status = DCP_BitOutputWriteByte(output, encoded);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static DCP_Status testAddInverse(void *userData, DCP_BitOutput *output, DCP_BitInput *input,
                                 const void *hint)
{
    const TestKey *key;
    dcpU64 length;
    dcpU64 index;
    dcpU8 value;
    dcpU8 decoded;
    DCP_Status status;

    key = (const TestKey *)userData;
    status = testCheckedLength(hint, &length);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        status = DCP_BitInputReadByte(input, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        decoded = (dcpU8)((((dcpU32)value) + 256U - (((dcpU32)key->key) & 0xFFU)) & 0xFFU);
        status = DCP_BitOutputWriteByte(output, decoded);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static DCP_Status testTerminalEncode(void *userData, DCP_BitOutput *output, DCP_BitInput *input,
                                     const void *hint)
{
    dcpU64 length;
    dcpU64 index;
    dcpU8 value;
    DCP_Status status;

    (void)userData;
    status = testCheckedLength(hint, &length);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        status = DCP_BitInputReadByte(input, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteByte(output, value);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static DCP_Status testTerminalDecode(void *userData, DCP_BitInput *input, DCP_BitOutput *output,
                                     const void *hint)
{
    return testTerminalEncode(userData, output, input, hint);
}

static void testArray(void)
{
    DCP_ValueOps ops;
    DCP_Array *array;
    DCP_Array *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize size;
    dcpU32 value;
    dcpU32 restored;
    static const dcpU8 expected[] = {0x00, 0x00, 0x00, 0x03, 0x01, 0x02, 0xFF};
    static const dcpU8 malformed[] = {0x80, 0x00, 0x00, 0x00};
    static const dcpU8 truncated[] = {0x00, 0x00, 0x00, 0x01};

    testMakeValueOps(&ops);
    CHECK(DCP_ArrayCreate(DCP_NULL, &ops, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ArrayCreate(&array, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ArrayCreate(&array, &ops, DCP_NULL) == DCP_OK);
    value = 1;
    CHECK(DCP_ArrayAdd(array, &value) == DCP_OK);
    value = 2;
    CHECK(DCP_ArrayAdd(array, &value) == DCP_OK);
    value = 255;
    CHECK(DCP_ArrayAdd(array, &value) == DCP_OK);
    CHECK(DCP_ArrayAdd(array, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ArraySize(array, &size) == DCP_OK);
    CHECK(size == 3);
    value = 0;
    CHECK(DCP_ArrayGet(array, 1, &value) == DCP_OK);
    CHECK(value == 2);
    CHECK(DCP_ArrayGet(array, 3, &value) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ArrayWrite(array, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == sizeof(expected));
    CHECK(memcmp(DCP_BitOutputData(output), expected, sizeof(expected)) == 0);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ArrayWrite(array, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_OK);
    CHECK(DCP_ArraySize(decoded, &size) == DCP_OK);
    CHECK(size == 3);
    restored = 0;
    CHECK(DCP_ArrayGet(decoded, 0, &restored) == DCP_OK);
    CHECK(restored == 1);
    CHECK(DCP_ArrayGet(decoded, 1, &restored) == DCP_OK);
    CHECK(restored == 2);
    CHECK(DCP_ArrayGet(decoded, 2, &restored) == DCP_OK);
    CHECK(restored == 255);
    DCP_ArrayDestroy(decoded);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_ArrayDestroy(array);

    CHECK(DCP_CreateByteArrayBitInput(&input, malformed, sizeof(malformed)) == DCP_OK);
    decoded = (DCP_Array *)(size_t)1;
    CHECK(DCP_ArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_ERROR_MALFORMED_INPUT);
    CHECK(decoded == DCP_NULL);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, truncated, sizeof(truncated)) == DCP_OK);
    CHECK(DCP_ArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_ArrayCreate(&array, &ops, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ArrayWrite(array, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 4);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_OK);
    CHECK(DCP_ArraySize(decoded, &size) == DCP_OK);
    CHECK(size == 0);
    DCP_ArrayDestroy(decoded);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_ArrayDestroy(array);
}

static void testIndexedArray(void)
{
    DCP_ValueOps ops;
    DCP_IndexedArray *array;
    DCP_IndexedArray *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize size;
    dcpU32 value;
    dcpU32 entryIndex;
    dcpBool found;
    static const dcpU8 badIndex[] = {0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x0C};
    static const dcpU8 badCount[] = {0x80, 0x00, 0x00, 0x00};
    static const dcpU8 truncated[] = {0x00, 0x00, 0x00, 0x01};

    testMakeValueOps(&ops);
    CHECK(DCP_IndexedArrayCreate(DCP_NULL, &ops, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_IndexedArrayCreate(&array, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_IndexedArrayCreate(&array, &ops, DCP_NULL) == DCP_OK);
    value = 12;
    CHECK(DCP_IndexedArrayPut(array, 5, &value) == DCP_OK);
    value = 34;
    CHECK(DCP_IndexedArrayPut(array, 2, &value) == DCP_OK);
    CHECK(DCP_IndexedArrayPut(array, (dcpU32)0x80000000U, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_IndexedArrayPut(array, 6, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_IndexedArraySize(array, &size) == DCP_OK);
    CHECK(size == 2);
    CHECK(DCP_IndexedArrayContainsIndex(array, 5, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(DCP_IndexedArrayContainsIndex(array, 3, &found) == DCP_OK);
    CHECK(found == DCP_FALSE);
    value = 99;
    CHECK(DCP_IndexedArrayGet(array, 3, &value, &found) == DCP_OK);
    CHECK(found == DCP_FALSE);
    CHECK(value == 99);
    CHECK(DCP_IndexedArrayGet(array, 5, &value, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(value == 12);
    CHECK(DCP_IndexedArrayEntryAt(array, 0, &entryIndex, &value, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(entryIndex == 2);
    CHECK(value == 34);
    CHECK(DCP_IndexedArrayEntryAt(array, 1, &entryIndex, &value, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(entryIndex == 5);
    CHECK(value == 12);
    CHECK(DCP_IndexedArrayEntryAt(array, 2, &entryIndex, &value, &found) == DCP_OK);
    CHECK(found == DCP_FALSE);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_IndexedArrayWrite(array, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 14);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_IndexedArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_OK);
    CHECK(DCP_IndexedArraySize(decoded, &size) == DCP_OK);
    CHECK(size == 2);
    CHECK(DCP_IndexedArrayGet(decoded, 5, &value, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(value == 12);
    CHECK(DCP_IndexedArrayGet(decoded, 2, &value, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(value == 34);
    CHECK(DCP_IndexedArrayEntryAt(decoded, 0, &entryIndex, &value, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(entryIndex == 2);
    CHECK(DCP_IndexedArrayRemove(decoded, 5, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(DCP_IndexedArraySize(decoded, &size) == DCP_OK);
    CHECK(size == 1);
    CHECK(DCP_IndexedArrayRemove(decoded, 5, &found) == DCP_OK);
    CHECK(found == DCP_FALSE);
    DCP_IndexedArrayDestroy(decoded);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_IndexedArrayDestroy(array);

    CHECK(DCP_CreateByteArrayBitInput(&input, badIndex, sizeof(badIndex)) == DCP_OK);
    decoded = (DCP_IndexedArray *)(size_t)1;
    CHECK(DCP_IndexedArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_ERROR_MALFORMED_INPUT);
    CHECK(decoded == DCP_NULL);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, badCount, sizeof(badCount)) == DCP_OK);
    CHECK(DCP_IndexedArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, truncated, sizeof(truncated)) == DCP_OK);
    CHECK(DCP_IndexedArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testSparseArray(void)
{
    DCP_ValueOps ops;
    DCP_SparseArray *array;
    DCP_SparseArray *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize size;
    dcpU32 length;
    dcpU32 value;
    dcpU32 entryIndex;
    dcpBool found;
    static const dcpU8 badLength[] = {0x80, 0x00, 0x00, 0x00};
    static const dcpU8 badIndex[] = {0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
                                     0x00, 0x01, 0x00, 0x00, 0x00, 0x05, 0x07};
    static const dcpU8 truncated[] = {0x00, 0x00, 0x00, 0x01};

    testMakeValueOps(&ops);
    value = 0;
    CHECK(DCP_SparseArrayCreate(DCP_NULL, &ops, DCP_NULL, 10, &value) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SparseArrayCreate(&array, DCP_NULL, DCP_NULL, 10, &value) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SparseArrayCreate(&array, &ops, DCP_NULL, 10, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SparseArrayCreate(&array, &ops, DCP_NULL, (dcpU32)0x80000000U, &value) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SparseArrayCreate(&array, &ops, DCP_NULL, 10, &value) == DCP_OK);
    value = 7;
    CHECK(DCP_SparseArraySet(array, 3, &value) == DCP_OK);
    value = 0;
    CHECK(DCP_SparseArraySet(array, 5, &value) == DCP_OK);
    value = 255;
    CHECK(DCP_SparseArraySet(array, 9, &value) == DCP_OK);
    CHECK(DCP_SparseArraySet(array, 10, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SparseArrayLength(array, &length) == DCP_OK);
    CHECK(length == 10);
    CHECK(DCP_SparseArraySparseSize(array, &size) == DCP_OK);
    CHECK(size == 2);
    value = 99;
    CHECK(DCP_SparseArrayGet(array, 0, &value) == DCP_OK);
    CHECK(value == 0);
    CHECK(DCP_SparseArrayGet(array, 3, &value) == DCP_OK);
    CHECK(value == 7);
    CHECK(DCP_SparseArrayGet(array, 9, &value) == DCP_OK);
    CHECK(value == 255);
    CHECK(DCP_SparseArrayGet(array, 10, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SparseArrayEntryAt(array, 0, &entryIndex, &value, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(entryIndex == 3);
    CHECK(value == 7);
    CHECK(DCP_SparseArrayEntryAt(array, 1, &entryIndex, &value, &found) == DCP_OK);
    CHECK(found == DCP_TRUE);
    CHECK(entryIndex == 9);
    CHECK(value == 255);
    CHECK(DCP_SparseArrayEntryAt(array, 2, &entryIndex, &value, &found) == DCP_OK);
    CHECK(found == DCP_FALSE);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SparseArrayWrite(array, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 19);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SparseArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_OK);
    CHECK(DCP_SparseArrayLength(decoded, &length) == DCP_OK);
    CHECK(length == 10);
    CHECK(DCP_SparseArraySparseSize(decoded, &size) == DCP_OK);
    CHECK(size == 2);
    CHECK(DCP_SparseArrayGet(decoded, 0, &value) == DCP_OK);
    CHECK(value == 0);
    CHECK(DCP_SparseArrayGet(decoded, 3, &value) == DCP_OK);
    CHECK(value == 7);
    CHECK(DCP_SparseArrayGet(decoded, 9, &value) == DCP_OK);
    CHECK(value == 255);
    value = 0;
    CHECK(DCP_SparseArraySet(decoded, 3, &value) == DCP_OK);
    CHECK(DCP_SparseArraySparseSize(decoded, &size) == DCP_OK);
    CHECK(size == 1);
    DCP_SparseArrayDestroy(decoded);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_SparseArrayDestroy(array);

    CHECK(DCP_CreateByteArrayBitInput(&input, badLength, sizeof(badLength)) == DCP_OK);
    decoded = (DCP_SparseArray *)(size_t)1;
    CHECK(DCP_SparseArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_ERROR_MALFORMED_INPUT);
    CHECK(decoded == DCP_NULL);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, badIndex, sizeof(badIndex)) == DCP_OK);
    CHECK(DCP_SparseArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);

    CHECK(DCP_CreateByteArrayBitInput(&input, truncated, sizeof(truncated)) == DCP_OK);
    CHECK(DCP_SparseArrayRead(&decoded, &ops, DCP_NULL, input) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
}

static void testChainRoundTrip(DCP_ChainedCodec *chain, const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitOutput *decoded;
    DCP_BitInput *encodedInput;
    dcpU64 hint;

    hint = (dcpU64)length;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_ChainedCodecEncode(chain, encoded, DCP_NULL, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitInput(&encodedInput, input, length) == DCP_OK);
    CHECK(DCP_ChainedCodecEncode(chain, encoded, encodedInput, &hint) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(encodedInput);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&encodedInput, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_ChainedCodecDecode(chain, encodedInput, decoded, &hint) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, length) == 0);
    }
    DCP_DestroyBitInput(encodedInput);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void testChain(void)
{
    DCP_Codec terminal;
    DCP_Codec badTerminal;
    DCP_Transform transforms[2];
    DCP_Transform badTransform;
    DCP_ChainedCodec *chain;
    TestKey xorKey;
    TestKey addKey;
    dcpSize stageCount;
    dcpU8 skewed[257];
    dcpU8 uniform[256];
    dcpSize index;
    dcpU64 hint;
    dcpU8 empty[1];
    dcpU8 single[1];
    dcpU8 zeros[4];
    dcpU8 orderInput[4];
    static const dcpU8 orderExpected[4] = {0x5D, 0x5E, 0x5B, 0x5C};
    DCP_BitOutput *encoded;
    DCP_BitInput *input;
    DCP_BitOutput *decoded;

    empty[0] = 0;
    single[0] = 42;
    zeros[0] = 0;
    zeros[1] = 0;
    zeros[2] = 0;
    zeros[3] = 0;
    orderInput[0] = 0;
    orderInput[1] = 1;
    orderInput[2] = 2;
    orderInput[3] = 3;
    for (index = 0; index < 257; index++)
    {
        skewed[index] = (dcpU8)(index % 9 == 0 ? 1 : 0);
    }
    for (index = 0; index < 256; index++)
    {
        uniform[index] = (dcpU8)index;
    }
    CHECK(DCP_CodecInit(DCP_NULL, testTerminalEncode, testTerminalDecode, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CodecInit(&terminal, DCP_NULL, testTerminalDecode, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CodecInit(&terminal, testTerminalEncode, testTerminalDecode, DCP_NULL) == DCP_OK);
    CHECK(DCP_CodecValidate(&terminal) == DCP_OK);
    badTerminal.userData = DCP_NULL;
    badTerminal.encode = DCP_NULL;
    badTerminal.decode = DCP_NULL;
    CHECK(DCP_CodecValidate(&badTerminal) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TransformInit(DCP_NULL, testXorForward, testXorInverse, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TransformInit(&badTransform, DCP_NULL, testXorInverse, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    badTransform.userData = DCP_NULL;
    badTransform.forward = DCP_NULL;
    badTransform.inverse = DCP_NULL;
    CHECK(DCP_TransformValidate(&badTransform) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_ChainedCodecCreate(DCP_NULL, &terminal, DCP_NULL, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ChainedCodecCreate(&chain, DCP_NULL, DCP_NULL, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ChainedCodecCreate(&chain, &terminal, DCP_NULL, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ChainedCodecCreate(&chain, &terminal, &badTransform, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ChainedCodecCreate(&chain, &badTerminal, DCP_NULL, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ChainedCodecCreate(&chain, &terminal, DCP_NULL, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_ChainedCodecStageCount(chain, &stageCount) == DCP_OK);
    CHECK(stageCount == 0);
    testChainRoundTrip(chain, empty, 0);
    testChainRoundTrip(chain, single, 1);
    testChainRoundTrip(chain, zeros, 4);
    testChainRoundTrip(chain, skewed, 257);
    testChainRoundTrip(chain, uniform, 256);
    DCP_ChainedCodecDestroy(chain);

    xorKey.key = 0x5A;
    addKey.key = 3;
    CHECK(DCP_TransformInit(&transforms[0], testXorForward, testXorInverse, &xorKey) == DCP_OK);
    CHECK(DCP_TransformInit(&transforms[1], testAddForward, testAddInverse, &addKey) == DCP_OK);
    CHECK(DCP_ChainedCodecCreate(&chain, &terminal, transforms, 2, DCP_NULL) == DCP_OK);
    CHECK(DCP_ChainedCodecStageCount(chain, &stageCount) == DCP_OK);
    CHECK(stageCount == 2);
    testChainRoundTrip(chain, empty, 0);
    testChainRoundTrip(chain, single, 1);
    testChainRoundTrip(chain, zeros, 4);
    testChainRoundTrip(chain, skewed, 257);
    testChainRoundTrip(chain, uniform, 256);

    hint = 4;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, orderInput, 4) == DCP_OK);
    CHECK(DCP_ChainedCodecEncode(chain, encoded, input, &hint) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == 4);
    CHECK(memcmp(DCP_BitOutputData(encoded), orderExpected, 4) == 0);
    DCP_DestroyBitInput(input);
    CHECK(DCP_CreateByteArrayBitInput(&input, orderInput, 4) == DCP_OK);
    CHECK(DCP_ChainedCodecEncode(chain, encoded, input, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(input);
    CHECK(DCP_ChainedCodecEncode(chain, DCP_NULL, DCP_NULL, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ChainedCodecDecode(chain, DCP_NULL, DCP_NULL, &hint) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(encoded);
    decoded = DCP_NULL;
    (void)decoded;
    DCP_ChainedCodecDestroy(chain);
}

static void testGraphRoundTrip(DCP_TransformGraphCodec *encoder, DCP_TransformGraphCodec *decoder,
                               const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *encodedInput;
    DCP_BitOutput *decoded;
    dcpU64 hint;

    hint = (dcpU64)length;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&encodedInput, input, length) == DCP_OK);
    CHECK(DCP_TransformGraphCodecEncode(encoder, encoded, encodedInput, &hint) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(encodedInput);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&encodedInput, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_TransformGraphCodecDecode(decoder, encodedInput, decoded, &hint) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (length != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, length) == 0);
    }
    DCP_DestroyBitInput(encodedInput);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void testGraph(void)
{
    DCP_Codec terminal;
    DCP_GraphNode encoderNodes[2];
    DCP_GraphNode decoderNodes[2];
    DCP_GraphNode singleNode[1];
    DCP_GraphNode duplicateNodes[2];
    DCP_GraphNode emptyIdNode[1];
    DCP_Transform transform1;
    DCP_Transform transform2;
    DCP_Transform badTransform;
    TestKey key1;
    TestKey key2;
    DCP_TransformGraphCodec *encoder;
    DCP_TransformGraphCodec *decoder;
    DCP_TransformGraphCodec *unknownDecoder;
    DCP_TransformGraphCodec *zeroGraph;
    dcpSize nodeCount;
    dcpU64 hint;
    dcpU8 empty[1];
    dcpU8 single[1];
    dcpU8 zeros[5];
    dcpU8 repeated[10];
    dcpU8 sample[4];
    dcpU8 headerInput[1];
    static const dcpU8 zeroHeader[9] = {0x44, 0x47, 0x50, 0x48, 0x01, 0x00, 0x00, 0x00, 0x00};
    static const dcpU8 twoNodeHeader[19] = {0x44, 0x47, 0x50, 0x48, 0x01, 0x00, 0x02,
                                            0x00, 0x01, 0x00, 0x01, 0x61, 0x00, 0x01,
                                            0x62, 0x00, 0x00, 0x00, 0x01};
    DCP_BitOutput *encoded;
    DCP_BitInput *input;
    DCP_BitOutput *output;
    dcpU8 bad[64];
    dcpSize badLength;

    empty[0] = 0;
    single[0] = 9;
    zeros[0] = 0;
    zeros[1] = 0;
    zeros[2] = 0;
    zeros[3] = 0;
    zeros[4] = 0;
    repeated[0] = 1;
    repeated[1] = 2;
    repeated[2] = 3;
    repeated[3] = 4;
    repeated[4] = 5;
    repeated[5] = 1;
    repeated[6] = 2;
    repeated[7] = 3;
    repeated[8] = 4;
    repeated[9] = 5;
    sample[0] = 4;
    sample[1] = 4;
    sample[2] = 4;
    sample[3] = 4;
    headerInput[0] = 0x10;

    CHECK(DCP_CodecInit(&terminal, testTerminalEncode, testTerminalDecode, DCP_NULL) == DCP_OK);
    key1.key = 0x5A;
    key2.key = 0x11;
    CHECK(DCP_TransformInit(&transform1, testXorForward, testXorInverse, &key1) == DCP_OK);
    CHECK(DCP_TransformInit(&transform2, testXorForward, testXorInverse, &key2) == DCP_OK);
    encoderNodes[0].id = "xor-5a";
    encoderNodes[0].transform = transform1;
    encoderNodes[1].id = "xor-11";
    encoderNodes[1].transform = transform2;
    decoderNodes[0].id = "xor-11";
    decoderNodes[0].transform = transform2;
    decoderNodes[1].id = "xor-5a";
    decoderNodes[1].transform = transform1;

    CHECK(DCP_TransformGraphCodecCreate(DCP_NULL, &terminal, encoderNodes, 2, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TransformGraphCodecCreate(&encoder, DCP_NULL, encoderNodes, 2, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TransformGraphCodecCreate(&encoder, &terminal, DCP_NULL, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    badTransform.userData = DCP_NULL;
    badTransform.forward = DCP_NULL;
    badTransform.inverse = DCP_NULL;
    singleNode[0].id = "a";
    singleNode[0].transform = badTransform;
    CHECK(DCP_TransformGraphCodecCreate(&encoder, &terminal, singleNode, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    duplicateNodes[0].id = "same";
    duplicateNodes[0].transform = transform1;
    duplicateNodes[1].id = "same";
    duplicateNodes[1].transform = transform2;
    CHECK(DCP_TransformGraphCodecCreate(&encoder, &terminal, duplicateNodes, 2, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    emptyIdNode[0].id = "";
    emptyIdNode[0].transform = transform1;
    CHECK(DCP_TransformGraphCodecCreate(&encoder, &terminal, emptyIdNode, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    emptyIdNode[0].id = DCP_NULL;
    CHECK(DCP_TransformGraphCodecCreate(&encoder, &terminal, emptyIdNode, 1, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    singleNode[0].transform = transform1;
    CHECK(DCP_TransformGraphCodecCreate(&encoder, &terminal, singleNode, 1025, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_TransformGraphCodecCreate(&encoder, &terminal, encoderNodes, 2, DCP_NULL) == DCP_OK);
    CHECK(DCP_TransformGraphCodecCreate(&decoder, &terminal, decoderNodes, 2, DCP_NULL) == DCP_OK);
    CHECK(DCP_TransformGraphCodecNodeCount(encoder, &nodeCount) == DCP_OK);
    CHECK(nodeCount == 2);
    testGraphRoundTrip(encoder, decoder, empty, 0);
    testGraphRoundTrip(encoder, decoder, single, 1);
    testGraphRoundTrip(encoder, decoder, zeros, 5);
    testGraphRoundTrip(encoder, decoder, repeated, 10);
    CHECK(DCP_TransformGraphCodecNodeCount(DCP_NULL, &nodeCount) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_TransformGraphCodecDestroy(encoder);
    DCP_TransformGraphCodecDestroy(decoder);

    CHECK(DCP_TransformGraphCodecCreate(&zeroGraph, &terminal, DCP_NULL, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_TransformGraphCodecNodeCount(zeroGraph, &nodeCount) == DCP_OK);
    CHECK(nodeCount == 0);
    testGraphRoundTrip(zeroGraph, zeroGraph, repeated, 10);
    hint = 5;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, zeros, 5) == DCP_OK);
    CHECK(DCP_TransformGraphCodecEncode(zeroGraph, encoded, input, &hint) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == 14);
    CHECK(memcmp(DCP_BitOutputData(encoded), zeroHeader, sizeof(zeroHeader)) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(encoded);
    DCP_TransformGraphCodecDestroy(zeroGraph);

    CHECK(DCP_TransformGraphCodecCreate(&encoder, &terminal, encoderNodes, 2, DCP_NULL) == DCP_OK);
    singleNode[0].id = "xor-5a";
    singleNode[0].transform = transform1;
    CHECK(DCP_TransformGraphCodecCreate(&unknownDecoder, &terminal, singleNode, 1, DCP_NULL) ==
          DCP_OK);
    hint = 4;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, sample, 4) == DCP_OK);
    CHECK(DCP_TransformGraphCodecEncode(encoder, encoded, input, &hint) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(input);
    badLength = DCP_BitOutputSize(encoded);
    CHECK(badLength <= sizeof(bad));
    memcpy(bad, DCP_BitOutputData(encoded), badLength);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, bad, badLength) == DCP_OK);
    CHECK(DCP_TransformGraphCodecDecode(unknownDecoder, input, output, &hint) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    bad[0] = (dcpU8)(bad[0] ^ 1);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, bad, badLength) == DCP_OK);
    CHECK(DCP_TransformGraphCodecDecode(encoder, input, output, &hint) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    memcpy(bad, DCP_BitOutputData(encoded), badLength);

    bad[4] = 2;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, bad, badLength) == DCP_OK);
    CHECK(DCP_TransformGraphCodecDecode(encoder, input, output, &hint) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    memcpy(bad, DCP_BitOutputData(encoded), badLength);

    bad[8] = 0;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, bad, badLength) == DCP_OK);
    CHECK(DCP_TransformGraphCodecDecode(encoder, input, output, &hint) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, bad, 3) == DCP_OK);
    CHECK(DCP_TransformGraphCodecDecode(encoder, input, output, &hint) ==
          DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitOutput(encoded);
    DCP_TransformGraphCodecDestroy(unknownDecoder);
    DCP_TransformGraphCodecDestroy(encoder);

    {
        DCP_GraphNode headerNodes[2];
        DCP_TransformGraphCodec *headerGraph;
        TestKey headerKey1;
        TestKey headerKey2;
        DCP_Transform headerTransform1;
        DCP_Transform headerTransform2;

        headerKey1.key = 1;
        headerKey2.key = 2;
        CHECK(DCP_TransformInit(&headerTransform1, testXorForward, testXorInverse, &headerKey1) ==
              DCP_OK);
        CHECK(DCP_TransformInit(&headerTransform2, testXorForward, testXorInverse, &headerKey2) ==
              DCP_OK);
        headerNodes[0].id = "a";
        headerNodes[0].transform = headerTransform1;
        headerNodes[1].id = "b";
        headerNodes[1].transform = headerTransform2;
        CHECK(DCP_TransformGraphCodecCreate(&headerGraph, &terminal, headerNodes, 2, DCP_NULL) ==
              DCP_OK);
        hint = 1;
        CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, headerInput, 1) == DCP_OK);
        CHECK(DCP_TransformGraphCodecEncode(headerGraph, encoded, input, &hint) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(encoded) == 20);
        CHECK(memcmp(DCP_BitOutputData(encoded), twoNodeHeader, sizeof(twoNodeHeader)) == 0);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(encoded);
        CHECK(DCP_TransformGraphCodecEncode(headerGraph, DCP_NULL, DCP_NULL, &hint) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_TransformGraphCodecDecode(headerGraph, DCP_NULL, DCP_NULL, &hint) ==
              DCP_ERROR_INVALID_ARGUMENT);
        DCP_TransformGraphCodecDestroy(headerGraph);
    }
}

int main(void)
{
    testArray();
    testIndexedArray();
    testSparseArray();
    testChain();
    testGraph();

    if (gFailures != 0)
    {
        printf("%d container/transform test(s) failed\n", gFailures);
        return 1;
    }
    printf("all container/transform tests passed\n");
    return 0;
}
