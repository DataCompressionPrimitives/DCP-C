#include "dcp/codes/bwt.h"

#include "dcp/alloc.h"

#define DCP_BWT_MAX_LENGTH ((dcpU64)2147483647)

static DCP_Status dcpBwtAlloc(const DCP_Allocator *allocator, dcpSize count, dcpSize size,
                              void **result)
{
    if (count != 0 && size > ((dcpSize)-1) / count)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *result = DCP_AllocatorAllocate(allocator, count * size);
    if (*result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    return DCP_OK;
}

static DCP_Status dcpBwtForward(const dcpU8 *input, dcpSize length, dcpU8 *lastColumn,
                                dcpU64 *primaryIndex)
{
    const DCP_Allocator *allocator;
    dcpU32 *order;
    dcpU32 *classes;
    dcpU32 *newOrder;
    dcpU32 *newClasses;
    dcpU32 *classCounts;
    dcpU32 counts[256];
    dcpU32 classCount;
    dcpU32 newClassCount;
    dcpU32 index;
    dcpU32 symbol;
    dcpU32 start;
    dcpU32 shifted;
    dcpU32 current;
    dcpU32 previous;
    dcpU32 currentPair1;
    dcpU32 currentPair2;
    dcpU32 previousPair1;
    dcpU32 previousPair2;
    dcpU32 sum;
    dcpSize row;
    dcpSize shift;
    DCP_Status status;

    allocator = DCP_DefaultAllocator();
    order = DCP_NULL;
    classes = DCP_NULL;
    newOrder = DCP_NULL;
    newClasses = DCP_NULL;
    classCounts = DCP_NULL;
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU32), (void **)&order);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU32), (void **)&classes);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, order);
        return status;
    }
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU32), (void **)&newOrder);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, classes);
        DCP_AllocatorDeallocate(allocator, order);
        return status;
    }
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU32), (void **)&newClasses);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, newOrder);
        DCP_AllocatorDeallocate(allocator, classes);
        DCP_AllocatorDeallocate(allocator, order);
        return status;
    }
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU32), (void **)&classCounts);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, newClasses);
        DCP_AllocatorDeallocate(allocator, newOrder);
        DCP_AllocatorDeallocate(allocator, classes);
        DCP_AllocatorDeallocate(allocator, order);
        return status;
    }

    for (index = 0; index < 256; index++)
    {
        counts[index] = 0;
    }
    for (row = 0; row < length; row++)
    {
        counts[input[row]]++;
    }
    for (index = 1; index < 256; index++)
    {
        counts[index] += counts[index - 1];
    }
    for (row = length; row > 0; row--)
    {
        index = (dcpU32)(row - 1);
        symbol = input[index];
        counts[symbol]--;
        order[counts[symbol]] = index;
    }

    classCount = 1;
    classes[order[0]] = 0;
    for (row = 1; row < length; row++)
    {
        if (input[order[row]] != input[order[row - 1]])
        {
            classCount++;
        }
        classes[order[row]] = classCount - 1;
    }

    shift = 1;
    while (shift < length && classCount < (dcpU32)length)
    {
        for (row = 0; row < length; row++)
        {
            start = order[row];
            if ((dcpSize)start >= shift)
            {
                shifted = (dcpU32)((dcpSize)start - shift);
            }
            else
            {
                shifted = (dcpU32)((dcpSize)start + length - shift);
            }
            newOrder[row] = shifted;
        }
        for (index = 0; index < classCount; index++)
        {
            classCounts[index] = 0;
        }
        for (row = 0; row < length; row++)
        {
            classCounts[classes[newOrder[row]]]++;
        }
        for (index = 1; index < classCount; index++)
        {
            classCounts[index] += classCounts[index - 1];
        }
        for (row = length; row > 0; row--)
        {
            start = newOrder[row - 1];
            symbol = classes[start];
            classCounts[symbol]--;
            order[classCounts[symbol]] = start;
        }
        newClassCount = 1;
        newClasses[order[0]] = 0;
        for (row = 1; row < length; row++)
        {
            current = order[row];
            previous = order[row - 1];
            currentPair1 = classes[current];
            sum = current + (dcpU32)shift;
            if ((dcpSize)sum >= length)
            {
                sum = (dcpU32)((dcpSize)sum - length);
            }
            currentPair2 = classes[sum];
            previousPair1 = classes[previous];
            sum = previous + (dcpU32)shift;
            if ((dcpSize)sum >= length)
            {
                sum = (dcpU32)((dcpSize)sum - length);
            }
            previousPair2 = classes[sum];
            if (currentPair1 != previousPair1 || currentPair2 != previousPair2)
            {
                newClassCount++;
            }
            newClasses[current] = newClassCount - 1;
        }
        {
            dcpU32 *swap;
            swap = classes;
            classes = newClasses;
            newClasses = swap;
        }
        classCount = newClassCount;
        shift <<= 1;
    }

    *primaryIndex = 0;
    for (row = 0; row < length; row++)
    {
        start = order[row];
        if (start == 0)
        {
            *primaryIndex = (dcpU64)row;
            lastColumn[row] = input[length - 1];
        }
        else
        {
            lastColumn[row] = input[start - 1];
        }
    }

    DCP_AllocatorDeallocate(allocator, classCounts);
    DCP_AllocatorDeallocate(allocator, newClasses);
    DCP_AllocatorDeallocate(allocator, newOrder);
    DCP_AllocatorDeallocate(allocator, classes);
    DCP_AllocatorDeallocate(allocator, order);
    return DCP_OK;
}

DCP_Status DCP_BurrowsWheelerEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    const DCP_Allocator *allocator;
    dcpU8 *source;
    dcpU8 *lastColumn;
    dcpU64 primaryIndex;
    dcpSize length;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_BWT_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    length = inputLength;
    if (length == 0)
    {
        return DCP_BitOutputWriteBits64(output, 32, 0);
    }
    allocator = DCP_DefaultAllocator();
    source = DCP_NULL;
    lastColumn = DCP_NULL;
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU8), (void **)&source);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU8), (void **)&lastColumn);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    status = DCP_BitInputReadBytes(input, source, length);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, lastColumn);
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    status = dcpBwtForward(source, length, lastColumn, &primaryIndex);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, lastColumn);
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 32, primaryIndex);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, lastColumn, length);
    }
    DCP_AllocatorDeallocate(allocator, lastColumn);
    DCP_AllocatorDeallocate(allocator, source);
    return status;
}

DCP_Status DCP_BurrowsWheelerDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                    dcpSize outputLength)
{
    const DCP_Allocator *allocator;
    dcpU8 *lastColumn;
    dcpU8 *result;
    dcpU32 *nextRow;
    dcpU32 counts[256];
    dcpU32 starts[256];
    dcpU32 occurrences[256];
    dcpU32 cumulative;
    dcpU32 symbol;
    dcpU32 row;
    dcpU64 primaryIndex;
    dcpSize length;
    dcpSize position;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)outputLength > DCP_BWT_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitInputReadBits64(input, 32, &primaryIndex);
    if (status != DCP_OK)
    {
        return status;
    }
    length = outputLength;
    if (length == 0)
    {
        return DCP_OK;
    }
    allocator = DCP_DefaultAllocator();
    lastColumn = DCP_NULL;
    result = DCP_NULL;
    nextRow = DCP_NULL;
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU8), (void **)&lastColumn);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBytes(input, lastColumn, length);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, lastColumn);
        return status;
    }
    if (primaryIndex >= (dcpU64)length)
    {
        DCP_AllocatorDeallocate(allocator, lastColumn);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU32), (void **)&nextRow);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, lastColumn);
        return status;
    }
    status = dcpBwtAlloc(allocator, length, sizeof(dcpU8), (void **)&result);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, nextRow);
        DCP_AllocatorDeallocate(allocator, lastColumn);
        return status;
    }

    for (index = 0; index < 256; index++)
    {
        counts[index] = 0;
        occurrences[index] = 0;
    }
    for (position = 0; position < length; position++)
    {
        counts[lastColumn[position]]++;
    }
    cumulative = 0;
    for (index = 0; index < 256; index++)
    {
        starts[index] = cumulative;
        cumulative += counts[index];
    }
    for (position = 0; position < length; position++)
    {
        symbol = lastColumn[position];
        nextRow[position] = starts[symbol] + occurrences[symbol];
        occurrences[symbol]++;
    }
    row = (dcpU32)primaryIndex;
    for (position = length; position > 0; position--)
    {
        result[position - 1] = lastColumn[row];
        row = nextRow[row];
    }
    status = DCP_BitOutputWriteBytes(output, result, length);
    DCP_AllocatorDeallocate(allocator, result);
    DCP_AllocatorDeallocate(allocator, nextRow);
    DCP_AllocatorDeallocate(allocator, lastColumn);
    return status;
}
