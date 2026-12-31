#include "dcp/sym/symiter.h"

struct DCP_SymbolIterator
{
    const DCP_Allocator *allocator;
    DCP_SymbolMultiton *multiton;
    dcpI32 *keys;
    dcpSize keyCount;
    dcpSize position;
    DCP_SymbolKeySourceFn nextFn;
    void *userData;
    dcpBool hasBuffered;
    dcpI32 bufferedKey;
    dcpBool exhausted;
};

static DCP_Status dcpSymbolIteratorSelectAllocator(const DCP_Allocator *requested,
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

static DCP_Status dcpSymbolIteratorFetch(DCP_SymbolIterator *iterator, dcpBool *hasNext)
{
    DCP_Status status;

    if (iterator->hasBuffered != 0)
    {
        *hasNext = DCP_TRUE;
        return DCP_OK;
    }
    if (iterator->exhausted != 0)
    {
        *hasNext = DCP_FALSE;
        return DCP_OK;
    }
    if (iterator->nextFn == DCP_NULL)
    {
        if (iterator->position >= iterator->keyCount)
        {
            iterator->exhausted = DCP_TRUE;
            *hasNext = DCP_FALSE;
            return DCP_OK;
        }
        iterator->bufferedKey = iterator->keys[iterator->position];
        iterator->position++;
    }
    else
    {
        status = iterator->nextFn(iterator->userData, &iterator->bufferedKey, hasNext);
        if (status != DCP_OK)
        {
            return status;
        }
        if (*hasNext == 0)
        {
            iterator->exhausted = DCP_TRUE;
            return DCP_OK;
        }
    }
    iterator->hasBuffered = DCP_TRUE;
    *hasNext = DCP_TRUE;
    return DCP_OK;
}

DCP_Status DCP_SymbolIteratorCreate(DCP_SymbolIterator **out, DCP_SymbolMultiton *multiton,
                                    const dcpI32 *keys, dcpSize keyCount,
                                    const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_SymbolIterator *iterator;
    dcpSize index;
    DCP_Status status;

    if (out == DCP_NULL || multiton == DCP_NULL || (keys == DCP_NULL && keyCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (keyCount > ((dcpSize)-1) / sizeof(dcpI32))
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpSymbolIteratorSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    iterator = (DCP_SymbolIterator *)DCP_AllocatorAllocate(selected, sizeof(DCP_SymbolIterator));
    if (iterator == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    iterator->allocator = selected;
    iterator->multiton = multiton;
    iterator->keys = DCP_NULL;
    iterator->keyCount = keyCount;
    iterator->position = 0;
    iterator->nextFn = DCP_NULL;
    iterator->userData = DCP_NULL;
    iterator->hasBuffered = DCP_FALSE;
    iterator->bufferedKey = 0;
    iterator->exhausted = DCP_FALSE;
    if (keyCount != 0)
    {
        iterator->keys = (dcpI32 *)DCP_AllocatorAllocate(selected, keyCount * sizeof(dcpI32));
        if (iterator->keys == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, iterator);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < keyCount; index++)
        {
            iterator->keys[index] = keys[index];
        }
    }
    *out = iterator;
    return DCP_OK;
}

DCP_Status DCP_SymbolIteratorCreateCallback(DCP_SymbolIterator **out, DCP_SymbolMultiton *multiton,
                                            DCP_SymbolKeySourceFn nextFn, void *userData,
                                            const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_SymbolIterator *iterator;
    DCP_Status status;

    if (out == DCP_NULL || multiton == DCP_NULL || nextFn == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpSymbolIteratorSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    iterator = (DCP_SymbolIterator *)DCP_AllocatorAllocate(selected, sizeof(DCP_SymbolIterator));
    if (iterator == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    iterator->allocator = selected;
    iterator->multiton = multiton;
    iterator->keys = DCP_NULL;
    iterator->keyCount = 0;
    iterator->position = 0;
    iterator->nextFn = nextFn;
    iterator->userData = userData;
    iterator->hasBuffered = DCP_FALSE;
    iterator->bufferedKey = 0;
    iterator->exhausted = DCP_FALSE;
    *out = iterator;
    return DCP_OK;
}

void DCP_SymbolIteratorDestroy(DCP_SymbolIterator *iterator)
{
    if (iterator == DCP_NULL)
    {
        return;
    }
    if (iterator->keys != DCP_NULL)
    {
        DCP_AllocatorDeallocate(iterator->allocator, iterator->keys);
    }
    DCP_AllocatorDeallocate(iterator->allocator, iterator);
}

DCP_Status DCP_SymbolIteratorHasNext(const DCP_SymbolIterator *iterator, dcpBool *hasNext)
{
    DCP_SymbolIterator *mutableIterator;
    DCP_Status status;

    if (iterator == DCP_NULL || hasNext == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    mutableIterator = (DCP_SymbolIterator *)iterator;
    status = dcpSymbolIteratorFetch(mutableIterator, hasNext);
    return status;
}

DCP_Status DCP_SymbolIteratorNext(DCP_SymbolIterator *iterator, DCP_Symbol **symbol)
{
    dcpBool hasNext;
    DCP_Status status;

    if (iterator == DCP_NULL || symbol == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpSymbolIteratorFetch(iterator, &hasNext);
    if (status != DCP_OK)
    {
        return status;
    }
    if (hasNext == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    iterator->hasBuffered = DCP_FALSE;
    return DCP_SymbolMultitonIntern(iterator->multiton, iterator->bufferedKey, symbol);
}
