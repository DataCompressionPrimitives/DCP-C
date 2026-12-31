#include "dcp/sym/symmult.h"

typedef struct dcpSymbolMultitonEntry
{
    dcpI32 key;
    DCP_Symbol *symbol;
} dcpSymbolMultitonEntry;

struct DCP_SymbolMultiton
{
    const DCP_Allocator *allocator;
    DCP_SymbolMultitonCreatorFn creator;
    DCP_SymbolMultitonReleaserFn releaser;
    void *creatorData;
    dcpSymbolMultitonEntry *entries;
    dcpSize count;
    dcpSize capacity;
};

static DCP_Status dcpSymbolMultitonSelectAllocator(const DCP_Allocator *requested,
                                                   const DCP_Allocator **selected)
{
    const DCP_Allocator *choice;

    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    choice = requested;
    if (choice == DCP_NULL)
    {
        choice = DCP_DefaultAllocator();
    }
    if (choice == DCP_NULL || choice->allocate == DCP_NULL || choice->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *selected = choice;
    return DCP_OK;
}

static DCP_Status dcpSymbolMultitonDefaultCreate(void *userData, dcpI32 key, DCP_Symbol **symbol)
{
    const DCP_Allocator *allocator;
    DCP_Symbol *created;

    allocator = (const DCP_Allocator *)userData;
    created = (DCP_Symbol *)DCP_AllocatorAllocate(allocator, sizeof(DCP_Symbol));
    if (created == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    DCP_SymbolInit(created, key);
    *symbol = created;
    return DCP_OK;
}

static void dcpSymbolMultitonDefaultRelease(void *userData, DCP_Symbol *symbol)
{
    const DCP_Allocator *allocator;

    allocator = (const DCP_Allocator *)userData;
    DCP_AllocatorDeallocate(allocator, symbol);
}

static DCP_Status dcpSymbolMultitonReserve(DCP_SymbolMultiton *multiton, dcpSize required)
{
    dcpSymbolMultitonEntry *entries;
    dcpSize newCapacity;
    dcpSize index;

    if (required <= multiton->capacity)
    {
        return DCP_OK;
    }
    if (required > ((dcpSize)-1) / sizeof(dcpSymbolMultitonEntry))
    {
        return DCP_ERROR_OVERFLOW;
    }
    newCapacity = multiton->capacity == 0 ? (dcpSize)8 : multiton->capacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2)
        {
            newCapacity = required;
            break;
        }
        newCapacity *= 2;
    }
    entries = (dcpSymbolMultitonEntry *)DCP_AllocatorAllocate(
        multiton->allocator, newCapacity * sizeof(dcpSymbolMultitonEntry));
    if (entries == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < multiton->count; index++)
    {
        entries[index] = multiton->entries[index];
    }
    if (multiton->entries != DCP_NULL)
    {
        DCP_AllocatorDeallocate(multiton->allocator, multiton->entries);
    }
    multiton->entries = entries;
    multiton->capacity = newCapacity;
    return DCP_OK;
}

static dcpSize dcpSymbolMultitonFindKey(const DCP_SymbolMultiton *multiton, dcpI32 key,
                                        dcpBool *found)
{
    dcpSize index;

    for (index = 0; index < multiton->count; index++)
    {
        if (multiton->entries[index].key == key)
        {
            *found = DCP_TRUE;
            return index;
        }
    }
    *found = DCP_FALSE;
    return 0;
}

static dcpSize dcpSymbolMultitonFindSymbol(const DCP_SymbolMultiton *multiton,
                                           const DCP_Symbol *symbol, dcpBool *found)
{
    dcpSize index;

    for (index = 0; index < multiton->count; index++)
    {
        if (multiton->entries[index].symbol == symbol)
        {
            *found = DCP_TRUE;
            return index;
        }
    }
    *found = DCP_FALSE;
    return 0;
}

DCP_Status DCP_SymbolMultitonCreate(DCP_SymbolMultiton **out, const DCP_Allocator *allocator)
{
    return DCP_SymbolMultitonCreateWithCreator(out, allocator, DCP_NULL, DCP_NULL, DCP_NULL);
}

DCP_Status DCP_SymbolMultitonCreateWithCreator(DCP_SymbolMultiton **out,
                                               const DCP_Allocator *allocator,
                                               DCP_SymbolMultitonCreatorFn creator,
                                               DCP_SymbolMultitonReleaserFn releaser,
                                               void *userData)
{
    const DCP_Allocator *selected;
    DCP_SymbolMultiton *multiton;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpSymbolMultitonSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    multiton = (DCP_SymbolMultiton *)DCP_AllocatorAllocate(selected, sizeof(DCP_SymbolMultiton));
    if (multiton == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    multiton->allocator = selected;
    multiton->entries = DCP_NULL;
    multiton->count = 0;
    multiton->capacity = 0;
    if (creator == DCP_NULL)
    {
        multiton->creator = dcpSymbolMultitonDefaultCreate;
        multiton->releaser = dcpSymbolMultitonDefaultRelease;
        multiton->creatorData = (void *)selected;
    }
    else
    {
        multiton->creator = creator;
        multiton->releaser = releaser;
        multiton->creatorData = userData;
    }
    *out = multiton;
    return DCP_OK;
}

void DCP_SymbolMultitonDestroy(DCP_SymbolMultiton *multiton)
{
    dcpSize index;

    if (multiton == DCP_NULL)
    {
        return;
    }
    if (multiton->releaser != DCP_NULL)
    {
        for (index = 0; index < multiton->count; index++)
        {
            multiton->releaser(multiton->creatorData, multiton->entries[index].symbol);
        }
    }
    if (multiton->entries != DCP_NULL)
    {
        DCP_AllocatorDeallocate(multiton->allocator, multiton->entries);
    }
    DCP_AllocatorDeallocate(multiton->allocator, multiton);
}

DCP_Status DCP_SymbolMultitonIntern(DCP_SymbolMultiton *multiton, dcpI32 key, DCP_Symbol **symbol)
{
    dcpBool found;
    dcpSize index;
    dcpSize other;
    DCP_Symbol *created;
    DCP_Status status;

    if (multiton == DCP_NULL || symbol == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    index = dcpSymbolMultitonFindKey(multiton, key, &found);
    if (found != 0)
    {
        *symbol = multiton->entries[index].symbol;
        return DCP_OK;
    }
    created = DCP_NULL;
    status = multiton->creator(multiton->creatorData, key, &created);
    if (status != DCP_OK)
    {
        return status;
    }
    if (created == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (other = 0; other < multiton->count; other++)
    {
        if (multiton->entries[other].symbol == created)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    status = dcpSymbolMultitonReserve(multiton, multiton->count + 1);
    if (status != DCP_OK)
    {
        if (multiton->releaser != DCP_NULL)
        {
            multiton->releaser(multiton->creatorData, created);
        }
        return status;
    }
    multiton->entries[multiton->count].key = key;
    multiton->entries[multiton->count].symbol = created;
    multiton->count++;
    *symbol = created;
    return DCP_OK;
}

DCP_Status DCP_SymbolMultitonGet(const DCP_SymbolMultiton *multiton, dcpI32 key,
                                 DCP_Symbol **symbol, dcpBool *found)
{
    dcpSize index;
    dcpBool present;

    if (multiton == DCP_NULL || symbol == DCP_NULL || found == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    index = dcpSymbolMultitonFindKey(multiton, key, &present);
    if (present != 0)
    {
        *symbol = multiton->entries[index].symbol;
        *found = DCP_TRUE;
    }
    else
    {
        *symbol = DCP_NULL;
        *found = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_SymbolMultitonKeyOf(const DCP_SymbolMultiton *multiton, const DCP_Symbol *symbol,
                                   dcpI32 *key)
{
    dcpBool found;
    dcpSize index;

    if (multiton == DCP_NULL || symbol == DCP_NULL || key == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    index = dcpSymbolMultitonFindSymbol(multiton, symbol, &found);
    if (found == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *key = multiton->entries[index].key;
    return DCP_OK;
}

DCP_Status DCP_SymbolMultitonContains(const DCP_SymbolMultiton *multiton, const DCP_Symbol *symbol,
                                      dcpBool *contains)
{
    dcpBool found;

    if (multiton == DCP_NULL || contains == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (symbol == DCP_NULL)
    {
        *contains = DCP_FALSE;
        return DCP_OK;
    }
    dcpSymbolMultitonFindSymbol(multiton, symbol, &found);
    *contains = found;
    return DCP_OK;
}

DCP_Status DCP_SymbolMultitonContainsKey(const DCP_SymbolMultiton *multiton, dcpI32 key,
                                         dcpBool *contains)
{
    dcpBool found;

    if (multiton == DCP_NULL || contains == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpSymbolMultitonFindKey(multiton, key, &found);
    *contains = found;
    return DCP_OK;
}

DCP_Status DCP_SymbolMultitonSize(const DCP_SymbolMultiton *multiton, dcpSize *size)
{
    if (multiton == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *size = multiton->count;
    return DCP_OK;
}

DCP_Status DCP_SymbolMultitonSymbolAt(const DCP_SymbolMultiton *multiton, dcpSize ordinal,
                                      DCP_Symbol **symbol)
{
    if (multiton == DCP_NULL || symbol == DCP_NULL || ordinal >= multiton->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *symbol = multiton->entries[ordinal].symbol;
    return DCP_OK;
}
