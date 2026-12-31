#include "dcp/prim/fib.h"

#include "internal/intutil.h"

static dcpU32 dcpFibonacciBuild(dcpU64 *fibonacci)
{
    dcpU32 count;
    dcpU64 nextValue;

    fibonacci[0] = 1;
    fibonacci[1] = 2;
    count = 2;
    while (count < 93)
    {
        if (fibonacci[count - 1] > DCP_U64_MAX - fibonacci[count - 2])
        {
            break;
        }
        nextValue = fibonacci[count - 1] + fibonacci[count - 2];
        fibonacci[count] = nextValue;
        count++;
    }
    return count;
}

static dcpU32 dcpFibonacciHighestIndex(const dcpU64 *fibonacci, dcpU32 count, dcpU64 value)
{
    dcpU32 index;

    index = count;
    while (index > 0)
    {
        index--;
        if (value >= fibonacci[index])
        {
            return index;
        }
    }
    return 0;
}

DCP_Status DCP_FibonacciRead(DCP_BitInput *input, dcpU64 *value)
{
    dcpU64 fibonacci[94];
    dcpU64 shiftedValue;
    dcpU32 count;
    dcpU32 fibonacciIndex;
    dcpU8 bit;
    dcpU8 previousBitSet;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    count = dcpFibonacciBuild(fibonacci);
    shiftedValue = 0;
    previousBitSet = 0;
    fibonacciIndex = 0;
    for (;;)
    {
        if (fibonacciIndex > count + 1)
        {
            return DCP_ERROR_OVERFLOW;
        }
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        if (bit != 0)
        {
            if (previousBitSet != 0)
            {
                break;
            }
            if (fibonacciIndex >= count)
            {
                return DCP_ERROR_OVERFLOW;
            }
            if (shiftedValue > DCP_U64_MAX - fibonacci[fibonacciIndex])
            {
                return DCP_ERROR_OVERFLOW;
            }
            shiftedValue += fibonacci[fibonacciIndex];
            previousBitSet = 1;
        }
        else
        {
            previousBitSet = 0;
        }
        fibonacciIndex++;
    }
    if (shiftedValue == 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    *value = shiftedValue - 1;
    return DCP_OK;
}

DCP_Status DCP_FibonacciWrite(DCP_BitOutput *output, dcpU64 value)
{
    dcpU64 fibonacci[94];
    dcpU64 shiftedValue;
    dcpU64 remaining;
    dcpU32 count;
    dcpU32 highestIndex;
    dcpU32 index;
    dcpU8 digits[94];
    DCP_Status status;

    if (value == DCP_U64_MAX)
    {
        return DCP_ERROR_OVERFLOW;
    }
    count = dcpFibonacciBuild(fibonacci);
    shiftedValue = value + 1;
    highestIndex = dcpFibonacciHighestIndex(fibonacci, count, shiftedValue);
    remaining = shiftedValue;
    for (index = highestIndex + 1; index > 0; index--)
    {
        digits[index - 1] = 0;
        if (remaining >= fibonacci[index - 1])
        {
            digits[index - 1] = 1;
            remaining -= fibonacci[index - 1];
        }
    }
    for (index = 0; index <= highestIndex; index++)
    {
        status = DCP_BitOutputWriteBit(output, digits[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBit(output, 1);
}

DCP_Status DCP_FibonacciSize(dcpU64 value, dcpU32 *sizeInBits)
{
    dcpU64 fibonacci[94];
    dcpU64 shiftedValue;
    dcpU32 count;
    dcpU32 highestIndex;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (value == DCP_U64_MAX)
    {
        return DCP_ERROR_OVERFLOW;
    }
    count = dcpFibonacciBuild(fibonacci);
    shiftedValue = value + 1;
    highestIndex = dcpFibonacciHighestIndex(fibonacci, count, shiftedValue);
    *sizeInBits = highestIndex + 2;
    return DCP_OK;
}
