#include "dcp/codes/roaring.h"

#define DCP_ROARING_ARRAY_THRESHOLD 4096
#define DCP_ROARING_MAX_CONTAINERS 65536
#define DCP_ROARING_BITMAP_WORDS 1024

typedef struct DCP_RoaringContainer
{
    dcpU16 key;
    dcpBool isBitmap;
    dcpU16 *values;
    dcpSize count;
    dcpSize capacity;
    dcpU64 *words;
    dcpU32 cardinality;
} DCP_RoaringContainer;

struct DCP_RoaringBitmap
{
    const DCP_Allocator *allocator;
    DCP_RoaringContainer *containers;
    dcpSize count;
    dcpSize capacity;
};

static dcpBool dcpRoaringArrayFind(const DCP_RoaringContainer *container, dcpU16 low,
                                   dcpSize *position)
{
    dcpSize lowIndex;
    dcpSize highIndex;
    dcpSize middle;

    lowIndex = 0;
    highIndex = container->count;
    while (lowIndex < highIndex)
    {
        middle = lowIndex + (highIndex - lowIndex) / 2;
        if (container->values[middle] < low)
        {
            lowIndex = middle + 1;
        }
        else
        {
            highIndex = middle;
        }
    }
    *position = lowIndex;
    if (lowIndex < container->count && container->values[lowIndex] == low)
    {
        return DCP_TRUE;
    }
    return DCP_FALSE;
}

static dcpBool dcpRoaringContainerContains(const DCP_RoaringContainer *container, dcpU16 low)
{
    dcpSize position;
    dcpU32 wordIndex;
    dcpU64 mask;

    if (container->isBitmap == 0)
    {
        return dcpRoaringArrayFind(container, low, &position);
    }
    wordIndex = (dcpU32)low >> 6;
    mask = ((dcpU64)1) << (low & 63);
    return (container->words[wordIndex] & mask) != 0 ? DCP_TRUE : DCP_FALSE;
}

static DCP_Status dcpRoaringEnsureCapacity(DCP_RoaringBitmap *bitmap, dcpSize needed)
{
    DCP_RoaringContainer *next;
    dcpSize newCapacity;
    dcpSize index;

    if (needed <= bitmap->capacity)
    {
        return DCP_OK;
    }
    newCapacity = bitmap->capacity == 0 ? (dcpSize)8 : bitmap->capacity;
    while (newCapacity < needed)
    {
        if (newCapacity > ((dcpSize)-1) / 2)
        {
            newCapacity = needed;
            break;
        }
        newCapacity *= 2;
    }
    if (newCapacity > ((dcpSize)-1) / sizeof(DCP_RoaringContainer))
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    next = (DCP_RoaringContainer *)DCP_AllocatorAllocate(
        bitmap->allocator, newCapacity * sizeof(DCP_RoaringContainer));
    if (next == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < bitmap->count; index++)
    {
        next[index] = bitmap->containers[index];
    }
    if (bitmap->containers != DCP_NULL)
    {
        DCP_AllocatorDeallocate(bitmap->allocator, bitmap->containers);
    }
    bitmap->containers = next;
    bitmap->capacity = newCapacity;
    return DCP_OK;
}

static dcpSize dcpRoaringFindContainer(const DCP_RoaringBitmap *bitmap, dcpU16 key, dcpBool *found)
{
    dcpSize lowIndex;
    dcpSize highIndex;
    dcpSize middle;

    lowIndex = 0;
    highIndex = bitmap->count;
    while (lowIndex < highIndex)
    {
        middle = lowIndex + (highIndex - lowIndex) / 2;
        if (bitmap->containers[middle].key < key)
        {
            lowIndex = middle + 1;
        }
        else
        {
            highIndex = middle;
        }
    }
    if (lowIndex < bitmap->count && bitmap->containers[lowIndex].key == key)
    {
        *found = DCP_TRUE;
    }
    else
    {
        *found = DCP_FALSE;
    }
    return lowIndex;
}

static void dcpRoaringReleaseContainer(const DCP_Allocator *allocator,
                                       DCP_RoaringContainer *container)
{
    if (container->values != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, container->values);
    }
    if (container->words != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, container->words);
    }
    container->values = DCP_NULL;
    container->words = DCP_NULL;
    container->count = 0;
    container->capacity = 0;
    container->cardinality = 0;
}

static DCP_Status dcpRoaringInsertContainer(DCP_RoaringBitmap *bitmap, dcpSize index,
                                            const DCP_RoaringContainer *container)
{
    dcpSize position;
    DCP_Status status;

    status = dcpRoaringEnsureCapacity(bitmap, bitmap->count + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    position = bitmap->count;
    while (position > index)
    {
        bitmap->containers[position] = bitmap->containers[position - 1];
        position--;
    }
    bitmap->containers[index] = *container;
    bitmap->count++;
    return DCP_OK;
}

static DCP_Status dcpRoaringPutContainer(DCP_RoaringBitmap *bitmap, dcpSize index, dcpBool found,
                                         const DCP_RoaringContainer *container)
{
    if (found != 0)
    {
        dcpRoaringReleaseContainer(bitmap->allocator, &bitmap->containers[index]);
        bitmap->containers[index] = *container;
        return DCP_OK;
    }
    return dcpRoaringInsertContainer(bitmap, index, container);
}

static void dcpRoaringRemoveContainerAt(DCP_RoaringBitmap *bitmap, dcpSize index)
{
    dcpSize position;

    dcpRoaringReleaseContainer(bitmap->allocator, &bitmap->containers[index]);
    position = index;
    while (position + 1 < bitmap->count)
    {
        bitmap->containers[position] = bitmap->containers[position + 1];
        position++;
    }
    bitmap->count--;
}

static DCP_Status dcpRoaringArrayReserve(DCP_RoaringContainer *container,
                                         const DCP_Allocator *allocator, dcpSize needed)
{
    dcpU16 *next;
    dcpSize newCapacity;
    dcpSize index;

    if (needed <= container->capacity)
    {
        return DCP_OK;
    }
    newCapacity = container->capacity == 0 ? (dcpSize)4 : container->capacity;
    while (newCapacity < needed)
    {
        if (newCapacity > ((dcpSize)-1) / 2)
        {
            newCapacity = needed;
            break;
        }
        newCapacity *= 2;
    }
    if (newCapacity > ((dcpSize)-1) / sizeof(dcpU16))
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    next = (dcpU16 *)DCP_AllocatorAllocate(allocator, newCapacity * sizeof(dcpU16));
    if (next == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < container->count; index++)
    {
        next[index] = container->values[index];
    }
    if (container->values != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, container->values);
    }
    container->values = next;
    container->capacity = newCapacity;
    return DCP_OK;
}

static DCP_Status dcpRoaringArrayAdd(DCP_RoaringContainer *container,
                                     const DCP_Allocator *allocator, dcpU16 low)
{
    dcpSize position;
    dcpSize index;
    DCP_Status status;

    if (dcpRoaringArrayFind(container, low, &position) != 0)
    {
        return DCP_OK;
    }
    status = dcpRoaringArrayReserve(container, allocator, container->count + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    index = container->count;
    while (index > position)
    {
        container->values[index] = container->values[index - 1];
        index--;
    }
    container->values[position] = low;
    container->count++;
    return DCP_OK;
}

static DCP_Status dcpRoaringPromoteToBitmap(DCP_RoaringContainer *container,
                                            const DCP_Allocator *allocator)
{
    dcpU64 *words;
    dcpU32 index;
    dcpU32 low;
    dcpSize count;

    words = (dcpU64 *)DCP_AllocatorAllocate(allocator, DCP_ROARING_BITMAP_WORDS * sizeof(dcpU64));
    if (words == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < DCP_ROARING_BITMAP_WORDS; index++)
    {
        words[index] = 0;
    }
    count = container->count;
    for (index = 0; index < (dcpU32)count; index++)
    {
        low = (dcpU32)container->values[index];
        words[low >> 6] |= ((dcpU64)1) << (low & 63);
    }
    if (container->values != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, container->values);
    }
    container->values = DCP_NULL;
    container->count = 0;
    container->capacity = 0;
    container->words = words;
    container->cardinality = (dcpU32)count;
    container->isBitmap = DCP_TRUE;
    return DCP_OK;
}

static DCP_Status dcpRoaringContainerAddLow(DCP_RoaringContainer *container,
                                            const DCP_Allocator *allocator, dcpU16 low)
{
    dcpU32 wordIndex;
    dcpU64 mask;
    DCP_Status status;

    if (container->isBitmap == 0)
    {
        dcpSize position;

        if (dcpRoaringArrayFind(container, low, &position) != 0)
        {
            return DCP_OK;
        }
        if (container->count >= DCP_ROARING_ARRAY_THRESHOLD)
        {
            status = dcpRoaringPromoteToBitmap(container, allocator);
            if (status != DCP_OK)
            {
                return status;
            }
            wordIndex = (dcpU32)low >> 6;
            mask = ((dcpU64)1) << (low & 63);
            container->words[wordIndex] |= mask;
            container->cardinality++;
            return DCP_OK;
        }
        return dcpRoaringArrayAdd(container, allocator, low);
    }
    wordIndex = (dcpU32)low >> 6;
    mask = ((dcpU64)1) << (low & 63);
    if ((container->words[wordIndex] & mask) == 0)
    {
        container->words[wordIndex] |= mask;
        container->cardinality++;
    }
    return DCP_OK;
}

static DCP_Status dcpRoaringAddLow(DCP_RoaringBitmap *bitmap, dcpU16 key, dcpU16 low)
{
    dcpBool found;
    dcpSize index;
    DCP_RoaringContainer container;
    DCP_Status status;

    index = dcpRoaringFindContainer(bitmap, key, &found);
    if (found != 0)
    {
        return dcpRoaringContainerAddLow(&bitmap->containers[index], bitmap->allocator, low);
    }
    container.key = key;
    container.isBitmap = DCP_FALSE;
    container.count = 1;
    container.capacity = 1;
    container.words = DCP_NULL;
    container.cardinality = 0;
    container.values = (dcpU16 *)DCP_AllocatorAllocate(bitmap->allocator, sizeof(dcpU16));
    if (container.values == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    container.values[0] = low;
    status = dcpRoaringInsertContainer(bitmap, index, &container);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(bitmap->allocator, container.values);
        return status;
    }
    return DCP_OK;
}

DCP_Status DCP_RoaringBitmapCreate(DCP_RoaringBitmap **out, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_RoaringBitmap *bitmap;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    bitmap = (DCP_RoaringBitmap *)DCP_AllocatorAllocate(selected, sizeof(DCP_RoaringBitmap));
    if (bitmap == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    bitmap->allocator = selected;
    bitmap->containers = DCP_NULL;
    bitmap->count = 0;
    bitmap->capacity = 0;
    *out = bitmap;
    return DCP_OK;
}

void DCP_RoaringBitmapDestroy(DCP_RoaringBitmap *bitmap)
{
    dcpSize index;

    if (bitmap == DCP_NULL)
    {
        return;
    }
    for (index = 0; index < bitmap->count; index++)
    {
        dcpRoaringReleaseContainer(bitmap->allocator, &bitmap->containers[index]);
    }
    if (bitmap->containers != DCP_NULL)
    {
        DCP_AllocatorDeallocate(bitmap->allocator, bitmap->containers);
    }
    DCP_AllocatorDeallocate(bitmap->allocator, bitmap);
}

DCP_Status DCP_RoaringBitmapAdd(DCP_RoaringBitmap *bitmap, dcpU32 value)
{
    dcpU16 key;
    dcpU16 low;

    if (bitmap == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    key = (dcpU16)((value >> 16) & 0xFFFFU);
    low = (dcpU16)(value & 0xFFFFU);
    return dcpRoaringAddLow(bitmap, key, low);
}

DCP_Status DCP_RoaringBitmapRemove(DCP_RoaringBitmap *bitmap, dcpU32 value, dcpBool *removed)
{
    dcpU16 key;
    dcpU16 low;
    dcpBool found;
    dcpSize index;
    dcpSize position;
    dcpSize source;
    DCP_RoaringContainer *container;
    dcpU32 wordIndex;
    dcpU64 mask;
    dcpU32 newCardinality;
    dcpU32 oldCardinality;
    dcpU16 *arrayValues;
    dcpSize arrayCount;
    dcpU32 wordIter;
    dcpU64 word;
    dcpU32 bitIter;

    if (bitmap == DCP_NULL || removed == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *removed = DCP_FALSE;
    key = (dcpU16)((value >> 16) & 0xFFFFU);
    low = (dcpU16)(value & 0xFFFFU);
    index = dcpRoaringFindContainer(bitmap, key, &found);
    if (found == 0)
    {
        return DCP_OK;
    }
    container = &bitmap->containers[index];
    if (container->isBitmap == 0)
    {
        if (dcpRoaringArrayFind(container, low, &position) == 0)
        {
            return DCP_OK;
        }
        source = position;
        while (source + 1 < container->count)
        {
            container->values[source] = container->values[source + 1];
            source++;
        }
        container->count--;
        if (container->count == 0)
        {
            dcpRoaringRemoveContainerAt(bitmap, index);
        }
        *removed = DCP_TRUE;
        return DCP_OK;
    }
    wordIndex = (dcpU32)low >> 6;
    mask = ((dcpU64)1) << (low & 63);
    if ((container->words[wordIndex] & mask) == 0)
    {
        return DCP_OK;
    }
    oldCardinality = container->cardinality;
    newCardinality = oldCardinality - 1;
    if (newCardinality == 0)
    {
        dcpRoaringRemoveContainerAt(bitmap, index);
        *removed = DCP_TRUE;
        return DCP_OK;
    }
    if (newCardinality <= DCP_ROARING_ARRAY_THRESHOLD)
    {
        arrayValues = (dcpU16 *)DCP_AllocatorAllocate(bitmap->allocator,
                                                      (dcpSize)newCardinality * sizeof(dcpU16));
        if (arrayValues == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        container->words[wordIndex] &= ~mask;
        arrayCount = 0;
        for (wordIter = 0; wordIter < DCP_ROARING_BITMAP_WORDS; wordIter++)
        {
            word = container->words[wordIter];
            for (bitIter = 0; bitIter < 64; bitIter++)
            {
                if ((word & (((dcpU64)1) << bitIter)) != 0)
                {
                    arrayValues[arrayCount] = (dcpU16)((wordIter * 64) + bitIter);
                    arrayCount++;
                }
            }
        }
        DCP_AllocatorDeallocate(bitmap->allocator, container->words);
        container->words = DCP_NULL;
        container->values = arrayValues;
        container->count = (dcpSize)newCardinality;
        container->capacity = (dcpSize)newCardinality;
        container->cardinality = 0;
        container->isBitmap = DCP_FALSE;
        *removed = DCP_TRUE;
        return DCP_OK;
    }
    container->words[wordIndex] &= ~mask;
    container->cardinality = newCardinality;
    *removed = DCP_TRUE;
    return DCP_OK;
}

DCP_Status DCP_RoaringBitmapContains(const DCP_RoaringBitmap *bitmap, dcpU32 value,
                                     dcpBool *contains)
{
    dcpU16 key;
    dcpU16 low;
    dcpBool found;
    dcpSize index;

    if (bitmap == DCP_NULL || contains == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *contains = DCP_FALSE;
    key = (dcpU16)((value >> 16) & 0xFFFFU);
    low = (dcpU16)(value & 0xFFFFU);
    index = dcpRoaringFindContainer(bitmap, key, &found);
    if (found != 0)
    {
        *contains = dcpRoaringContainerContains(&bitmap->containers[index], low);
    }
    return DCP_OK;
}

DCP_Status DCP_RoaringBitmapCardinality(const DCP_RoaringBitmap *bitmap, dcpU64 *cardinality)
{
    dcpSize index;
    dcpU64 total;

    if (bitmap == DCP_NULL || cardinality == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    total = 0;
    for (index = 0; index < bitmap->count; index++)
    {
        if (bitmap->containers[index].isBitmap != 0)
        {
            total += (dcpU64)bitmap->containers[index].cardinality;
        }
        else
        {
            total += (dcpU64)bitmap->containers[index].count;
        }
    }
    *cardinality = total;
    return DCP_OK;
}

dcpBool DCP_RoaringBitmapIsEmpty(const DCP_RoaringBitmap *bitmap)
{
    if (bitmap == DCP_NULL || bitmap->count == 0)
    {
        return DCP_TRUE;
    }
    return DCP_FALSE;
}

DCP_Status DCP_RoaringBitmapClear(DCP_RoaringBitmap *bitmap)
{
    dcpSize index;

    if (bitmap == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < bitmap->count; index++)
    {
        dcpRoaringReleaseContainer(bitmap->allocator, &bitmap->containers[index]);
    }
    if (bitmap->containers != DCP_NULL)
    {
        DCP_AllocatorDeallocate(bitmap->allocator, bitmap->containers);
    }
    bitmap->containers = DCP_NULL;
    bitmap->count = 0;
    bitmap->capacity = 0;
    return DCP_OK;
}

DCP_Status DCP_RoaringBitmapToArray(const DCP_RoaringBitmap *bitmap, dcpU32 *values,
                                    dcpSize capacity, dcpSize *count)
{
    dcpU64 total;
    dcpSize index;
    dcpSize inside;
    dcpSize position;
    dcpU32 wordIter;
    dcpU32 bitIter;
    dcpU64 word;
    const DCP_RoaringContainer *container;

    if (bitmap == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    total = 0;
    for (index = 0; index < bitmap->count; index++)
    {
        container = &bitmap->containers[index];
        if (container->isBitmap != 0)
        {
            total += (dcpU64)container->cardinality;
        }
        else
        {
            total += (dcpU64)container->count;
        }
    }
    if (total > (dcpU64)capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (total != 0 && values == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    position = 0;
    for (index = 0; index < bitmap->count; index++)
    {
        container = &bitmap->containers[index];
        if (container->isBitmap == 0)
        {
            for (inside = 0; inside < container->count; inside++)
            {
                values[position] =
                    ((dcpU32)container->key << 16) | (dcpU32)container->values[inside];
                position++;
            }
        }
        else
        {
            for (wordIter = 0; wordIter < DCP_ROARING_BITMAP_WORDS; wordIter++)
            {
                word = container->words[wordIter];
                for (bitIter = 0; bitIter < 64; bitIter++)
                {
                    if ((word & (((dcpU64)1) << bitIter)) != 0)
                    {
                        values[position] =
                            ((dcpU32)container->key << 16) | (dcpU32)((wordIter * 64) + bitIter);
                        position++;
                    }
                }
            }
        }
    }
    *count = position;
    return DCP_OK;
}

DCP_Status DCP_RoaringBitmapOr(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other)
{
    dcpSize index;
    dcpSize inside;
    dcpU32 wordIter;
    dcpU32 bitIter;
    dcpU64 word;
    const DCP_RoaringContainer *container;
    DCP_Status status;

    if (bitmap == DCP_NULL || other == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bitmap == other)
    {
        return DCP_OK;
    }
    for (index = 0; index < other->count; index++)
    {
        container = &other->containers[index];
        if (container->isBitmap == 0)
        {
            for (inside = 0; inside < container->count; inside++)
            {
                status = dcpRoaringAddLow(bitmap, container->key, container->values[inside]);
                if (status != DCP_OK)
                {
                    return status;
                }
            }
        }
        else
        {
            for (wordIter = 0; wordIter < DCP_ROARING_BITMAP_WORDS; wordIter++)
            {
                word = container->words[wordIter];
                for (bitIter = 0; bitIter < 64; bitIter++)
                {
                    if ((word & (((dcpU64)1) << bitIter)) != 0)
                    {
                        status = dcpRoaringAddLow(bitmap, container->key,
                                                  (dcpU16)((wordIter * 64) + bitIter));
                        if (status != DCP_OK)
                        {
                            return status;
                        }
                    }
                }
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_RoaringBitmapAnd(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other)
{
    DCP_RoaringBitmap scratch;
    dcpSize index;
    dcpSize otherIndex;
    dcpSize inside;
    dcpBool found;
    dcpU32 wordIter;
    dcpU32 bitIter;
    dcpU64 word;
    const DCP_RoaringContainer *container;
    const DCP_RoaringContainer *otherContainer;
    DCP_Status status;

    if (bitmap == DCP_NULL || other == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    scratch.allocator = bitmap->allocator;
    scratch.containers = DCP_NULL;
    scratch.count = 0;
    scratch.capacity = 0;
    status = DCP_OK;
    for (index = 0; index < bitmap->count; index++)
    {
        container = &bitmap->containers[index];
        otherIndex = dcpRoaringFindContainer(other, container->key, &found);
        if (found == 0)
        {
            continue;
        }
        otherContainer = &other->containers[otherIndex];
        if (container->isBitmap == 0)
        {
            for (inside = 0; inside < container->count; inside++)
            {
                if (dcpRoaringContainerContains(otherContainer, container->values[inside]) != 0)
                {
                    status = dcpRoaringAddLow(&scratch, container->key, container->values[inside]);
                    if (status != DCP_OK)
                    {
                        goto failure;
                    }
                }
            }
        }
        else
        {
            for (wordIter = 0; wordIter < DCP_ROARING_BITMAP_WORDS; wordIter++)
            {
                word = container->words[wordIter];
                for (bitIter = 0; bitIter < 64; bitIter++)
                {
                    if ((word & (((dcpU64)1) << bitIter)) != 0)
                    {
                        if (dcpRoaringContainerContains(otherContainer,
                                                        (dcpU16)((wordIter * 64) + bitIter)) != 0)
                        {
                            status = dcpRoaringAddLow(&scratch, container->key,
                                                      (dcpU16)((wordIter * 64) + bitIter));
                            if (status != DCP_OK)
                            {
                                goto failure;
                            }
                        }
                    }
                }
            }
        }
    }
    for (index = 0; index < bitmap->count; index++)
    {
        dcpRoaringReleaseContainer(bitmap->allocator, &bitmap->containers[index]);
    }
    if (bitmap->containers != DCP_NULL)
    {
        DCP_AllocatorDeallocate(bitmap->allocator, bitmap->containers);
    }
    bitmap->containers = scratch.containers;
    bitmap->count = scratch.count;
    bitmap->capacity = scratch.capacity;
    return DCP_OK;
failure:
    for (index = 0; index < scratch.count; index++)
    {
        dcpRoaringReleaseContainer(scratch.allocator, &scratch.containers[index]);
    }
    if (scratch.containers != DCP_NULL)
    {
        DCP_AllocatorDeallocate(scratch.allocator, scratch.containers);
    }
    return status;
}

DCP_Status DCP_RoaringBitmapXor(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other)
{
    dcpSize index;
    dcpSize inside;
    dcpU32 wordIter;
    dcpU32 bitIter;
    dcpU64 word;
    dcpU32 value;
    dcpU16 low;
    const DCP_RoaringContainer *container;
    DCP_Status status;
    dcpBool present;
    dcpBool removed;

    if (bitmap == DCP_NULL || other == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bitmap == other)
    {
        return DCP_RoaringBitmapClear(bitmap);
    }
    for (index = 0; index < other->count; index++)
    {
        container = &other->containers[index];
        if (container->isBitmap == 0)
        {
            for (inside = 0; inside < container->count; inside++)
            {
                low = container->values[inside];
                value = ((dcpU32)container->key << 16) | (dcpU32)low;
                status = DCP_RoaringBitmapContains(bitmap, value, &present);
                if (status != DCP_OK)
                {
                    return status;
                }
                if (present != 0)
                {
                    status = DCP_RoaringBitmapRemove(bitmap, value, &removed);
                }
                else
                {
                    status = DCP_RoaringBitmapAdd(bitmap, value);
                }
                if (status != DCP_OK)
                {
                    return status;
                }
            }
        }
        else
        {
            for (wordIter = 0; wordIter < DCP_ROARING_BITMAP_WORDS; wordIter++)
            {
                word = container->words[wordIter];
                for (bitIter = 0; bitIter < 64; bitIter++)
                {
                    if ((word & (((dcpU64)1) << bitIter)) != 0)
                    {
                        low = (dcpU16)((wordIter * 64) + bitIter);
                        value = ((dcpU32)container->key << 16) | (dcpU32)low;
                        status = DCP_RoaringBitmapContains(bitmap, value, &present);
                        if (status != DCP_OK)
                        {
                            return status;
                        }
                        if (present != 0)
                        {
                            status = DCP_RoaringBitmapRemove(bitmap, value, &removed);
                        }
                        else
                        {
                            status = DCP_RoaringBitmapAdd(bitmap, value);
                        }
                        if (status != DCP_OK)
                        {
                            return status;
                        }
                    }
                }
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_RoaringBitmapWrite(DCP_BitOutput *output, const DCP_RoaringBitmap *bitmap)
{
    dcpSize index;
    dcpSize inside;
    dcpU32 wordIter;
    const DCP_RoaringContainer *container;
    DCP_Status status;

    if (output == DCP_NULL || bitmap == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)bitmap->count);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < bitmap->count; index++)
    {
        container = &bitmap->containers[index];
        status = DCP_BitOutputWriteBits64(output, 16, (dcpU64)container->key);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBit(output, container->isBitmap != 0 ? (dcpU8)1 : (dcpU8)0);
        if (status != DCP_OK)
        {
            return status;
        }
        if (container->isBitmap != 0)
        {
            status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)container->cardinality);
            if (status != DCP_OK)
            {
                return status;
            }
            for (wordIter = 0; wordIter < DCP_ROARING_BITMAP_WORDS; wordIter++)
            {
                status = DCP_BitOutputWriteBits64(output, 64, container->words[wordIter]);
                if (status != DCP_OK)
                {
                    return status;
                }
            }
        }
        else
        {
            status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)container->count);
            if (status != DCP_OK)
            {
                return status;
            }
            for (inside = 0; inside < container->count; inside++)
            {
                status = DCP_BitOutputWriteBits64(output, 16, (dcpU64)container->values[inside]);
                if (status != DCP_OK)
                {
                    return status;
                }
            }
        }
    }
    return DCP_OK;
}

static dcpU32 dcpRoaringPopcount64(dcpU64 value)
{
    dcpU32 count;

    count = 0;
    while (value != 0)
    {
        value &= value - 1;
        count++;
    }
    return count;
}

DCP_Status DCP_RoaringBitmapRead(DCP_RoaringBitmap **out, DCP_BitInput *input,
                                 const DCP_Allocator *allocator)
{
    DCP_RoaringBitmap *bitmap;
    dcpU64 rawValue;
    dcpU64 containerCount;
    dcpU64 rawCardinality;
    dcpSize cIndex;
    dcpSize jIndex;
    dcpSize rawSize;
    dcpU8 bit;
    dcpU16 key;
    dcpU16 low;
    DCP_RoaringContainer container;
    dcpBool found;
    dcpSize index;
    dcpU16 *pendingValues;
    dcpU64 *pendingWords;
    dcpU32 wordIter;
    dcpU32 popcount;
    dcpU64 rawWord;
    dcpSize lowIndex;
    dcpSize highIndex;
    dcpSize middle;
    dcpSize tempCount;
    DCP_Status status;

    if (out == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = DCP_RoaringBitmapCreate(&bitmap, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    pendingValues = DCP_NULL;
    pendingWords = DCP_NULL;
    status = DCP_BitInputReadBits64(input, 32, &containerCount);
    if (status != DCP_OK)
    {
        goto failure;
    }
    if (containerCount > (dcpU64)DCP_ROARING_MAX_CONTAINERS)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto failure;
    }
    for (cIndex = 0; cIndex < (dcpSize)containerCount; cIndex++)
    {
        status = DCP_BitInputReadBits64(input, 16, &rawValue);
        if (status != DCP_OK)
        {
            goto failure;
        }
        key = (dcpU16)rawValue;
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            goto failure;
        }
        status = DCP_BitInputReadBits64(input, 32, &rawCardinality);
        if (status != DCP_OK)
        {
            goto failure;
        }
        if (bit == 0)
        {
            if (rawCardinality > (dcpU64)DCP_ROARING_ARRAY_THRESHOLD)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                goto failure;
            }
            rawSize = (dcpSize)rawCardinality;
            pendingValues = DCP_NULL;
            if (rawSize != 0)
            {
                pendingValues =
                    (dcpU16 *)DCP_AllocatorAllocate(bitmap->allocator, rawSize * sizeof(dcpU16));
                if (pendingValues == DCP_NULL)
                {
                    status = DCP_ERROR_OUT_OF_MEMORY;
                    goto failure;
                }
            }
            tempCount = 0;
            for (jIndex = 0; jIndex < rawSize; jIndex++)
            {
                status = DCP_BitInputReadBits64(input, 16, &rawValue);
                if (status != DCP_OK)
                {
                    goto failure;
                }
                low = (dcpU16)rawValue;
                lowIndex = 0;
                highIndex = tempCount;
                while (lowIndex < highIndex)
                {
                    middle = lowIndex + (highIndex - lowIndex) / 2;
                    if (pendingValues[middle] < low)
                    {
                        lowIndex = middle + 1;
                    }
                    else
                    {
                        highIndex = middle;
                    }
                }
                if (lowIndex >= tempCount || pendingValues[lowIndex] != low)
                {
                    middle = tempCount;
                    while (middle > lowIndex)
                    {
                        pendingValues[middle] = pendingValues[middle - 1];
                        middle--;
                    }
                    pendingValues[lowIndex] = low;
                    tempCount++;
                }
            }
            if (tempCount != 0)
            {
                container.key = key;
                container.isBitmap = DCP_FALSE;
                container.values = pendingValues;
                container.count = tempCount;
                container.capacity = rawSize;
                container.words = DCP_NULL;
                container.cardinality = 0;
                index = dcpRoaringFindContainer(bitmap, key, &found);
                status = dcpRoaringPutContainer(bitmap, index, found, &container);
                if (status != DCP_OK)
                {
                    goto failure;
                }
                pendingValues = DCP_NULL;
            }
            else if (pendingValues != DCP_NULL)
            {
                DCP_AllocatorDeallocate(bitmap->allocator, pendingValues);
                pendingValues = DCP_NULL;
            }
        }
        else
        {
            if (rawCardinality > (dcpU64)65536)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                goto failure;
            }
            if (rawCardinality == 0)
            {
                for (wordIter = 0; wordIter < DCP_ROARING_BITMAP_WORDS; wordIter++)
                {
                    status = DCP_BitInputReadBits64(input, 64, &rawWord);
                    if (status != DCP_OK)
                    {
                        goto failure;
                    }
                }
                continue;
            }
            pendingWords = (dcpU64 *)DCP_AllocatorAllocate(
                bitmap->allocator, DCP_ROARING_BITMAP_WORDS * sizeof(dcpU64));
            if (pendingWords == DCP_NULL)
            {
                status = DCP_ERROR_OUT_OF_MEMORY;
                goto failure;
            }
            popcount = 0;
            for (wordIter = 0; wordIter < DCP_ROARING_BITMAP_WORDS; wordIter++)
            {
                status = DCP_BitInputReadBits64(input, 64, &rawWord);
                if (status != DCP_OK)
                {
                    goto failure;
                }
                pendingWords[wordIter] = rawWord;
                popcount += dcpRoaringPopcount64(rawWord);
            }
            if ((dcpU64)popcount != rawCardinality)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                goto failure;
            }
            container.key = key;
            container.isBitmap = DCP_TRUE;
            container.values = DCP_NULL;
            container.count = 0;
            container.capacity = 0;
            container.words = pendingWords;
            container.cardinality = popcount;
            index = dcpRoaringFindContainer(bitmap, key, &found);
            status = dcpRoaringPutContainer(bitmap, index, found, &container);
            if (status != DCP_OK)
            {
                goto failure;
            }
            pendingWords = DCP_NULL;
        }
    }
    *out = bitmap;
    return DCP_OK;
failure:
    if (pendingValues != DCP_NULL)
    {
        DCP_AllocatorDeallocate(bitmap->allocator, pendingValues);
    }
    if (pendingWords != DCP_NULL)
    {
        DCP_AllocatorDeallocate(bitmap->allocator, pendingWords);
    }
    DCP_RoaringBitmapDestroy(bitmap);
    return status;
}
