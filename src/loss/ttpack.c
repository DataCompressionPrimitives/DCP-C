#include "dcp/loss/ttpack.h"

#include "lossutil.h"

static void dcpTTCoreZero(DCP_TTCore *core)
{
    core->leftRank = 0;
    core->physicalSize = 0;
    core->rightRank = 0;
    core->values = DCP_NULL;
    core->allocator = DCP_NULL;
}

static double dcpTTRawValue(const DCP_TTCore *core, dcpSize left, dcpSize physical, dcpSize right)
{
    return core->values[(left * core->physicalSize + physical) * core->rightRank + right];
}

static DCP_Status dcpTTValidateCore(const DCP_TTCore *core)
{
    dcpSize total;
    dcpSize bytes;

    if (core == DCP_NULL || core->values == DCP_NULL || core->leftRank == 0 ||
        core->physicalSize == 0 || core->rightRank == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpLossSizeMul(core->leftRank, core->physicalSize, &total) ||
        !dcpLossSizeMul(total, core->rightRank, &total) ||
        !dcpLossSizeMul(total, sizeof(double), &bytes))
    {
        return DCP_ERROR_OVERFLOW;
    }
    return DCP_OK;
}

static DCP_Status dcpTTValidateCores(const DCP_TTCore *cores, dcpSize coreCount)
{
    dcpSize index;
    DCP_Status status;

    if (cores == DCP_NULL || coreCount == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < coreCount; index++)
    {
        status = dcpTTValidateCore(&cores[index]);
        if (status != DCP_OK)
        {
            return status;
        }
        if (index == 0 && cores[index].leftRank != 1)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (index > 0 && cores[index].leftRank != cores[index - 1].rightRank)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    if (cores[coreCount - 1].rightRank != 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_OK;
}

DCP_Status DCP_TensorTrainCoreInit(DCP_TTCore *core, dcpSize leftRank, dcpSize physicalSize,
                                   dcpSize rightRank, const double *values,
                                   const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize total;
    dcpSize bytes;
    dcpSize index;

    if (core == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpTTCoreZero(core);
    if (leftRank == 0 || physicalSize == 0 || rightRank == 0 || values == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpLossSizeMul(leftRank, physicalSize, &total) ||
        !dcpLossSizeMul(total, rightRank, &total))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (!dcpLossSizeMul(total, sizeof(double), &bytes))
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = dcpLossAllocator(allocator);
    core->values = (double *)DCP_AllocatorAllocate(selected, bytes);
    if (core->values == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < total; index++)
    {
        core->values[index] = values[index];
    }
    core->leftRank = leftRank;
    core->physicalSize = physicalSize;
    core->rightRank = rightRank;
    core->allocator = selected;
    return DCP_OK;
}

void DCP_TensorTrainCoreDestroy(DCP_TTCore *core)
{
    const DCP_Allocator *allocator;

    if (core == DCP_NULL)
    {
        return;
    }
    allocator = dcpLossAllocator(core->allocator);
    DCP_AllocatorDeallocate(allocator, core->values);
    dcpTTCoreZero(core);
}

DCP_Status DCP_TensorTrainCoreGet(const DCP_TTCore *core, dcpSize left, dcpSize physical,
                                  dcpSize right, double *value)
{
    if (core == DCP_NULL || value == DCP_NULL || core->values == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (left >= core->leftRank || physical >= core->physicalSize || right >= core->rightRank)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *value = dcpTTRawValue(core, left, physical, right);
    return DCP_OK;
}

DCP_Status DCP_TensorTrainPack(DCP_BitOutput *output, const DCP_TTCore *cores, dcpSize coreCount)
{
    dcpSize index;
    dcpSize valueIndex;
    dcpSize valueCount;
    dcpSize bytes;
    DCP_Status status;

    if (output == DCP_NULL || (cores == DCP_NULL && coreCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (coreCount > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpLossWriteInt32(output, (dcpI32)coreCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < coreCount; index++)
    {
        const DCP_TTCore *core;
        core = &cores[index];
        if (core->values == DCP_NULL || core->leftRank == 0 || core->physicalSize == 0 ||
            core->rightRank == 0 || core->leftRank > (dcpSize)0x7FFFFFFFU ||
            core->physicalSize > (dcpSize)0x7FFFFFFFU || core->rightRank > (dcpSize)0x7FFFFFFFU)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (!dcpLossSizeMul(core->leftRank, core->physicalSize, &valueCount) ||
            !dcpLossSizeMul(valueCount, core->rightRank, &valueCount) ||
            !dcpLossSizeMul(valueCount, sizeof(double), &bytes))
        {
            return DCP_ERROR_OVERFLOW;
        }
        status = dcpLossWriteInt32(output, (dcpI32)core->leftRank);
        if (status == DCP_OK)
        {
            status = dcpLossWriteInt32(output, (dcpI32)core->physicalSize);
        }
        if (status == DCP_OK)
        {
            status = dcpLossWriteInt32(output, (dcpI32)core->rightRank);
        }
        if (status != DCP_OK)
        {
            return status;
        }
        for (valueIndex = 0; valueIndex < valueCount; valueIndex++)
        {
            status = dcpLossWriteDouble(output, core->values[valueIndex]);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_TensorTrainUnpack(DCP_BitInput *input, DCP_TTCore **coresOut, dcpSize *coreCountOut,
                                 const DCP_Allocator *allocator)
{
    dcpI32 rawCoreCount;
    dcpSize coreCount;
    dcpSize index;
    dcpSize valueIndex;
    dcpSize valueCount;
    dcpSize bytes;
    const DCP_Allocator *selected;
    DCP_TTCore *cores;
    DCP_Status status;

    if (input == DCP_NULL || coresOut == DCP_NULL || coreCountOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *coresOut = DCP_NULL;
    *coreCountOut = 0;
    status = dcpLossReadInt32(input, &rawCoreCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCoreCount < 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    coreCount = (dcpSize)rawCoreCount;
    if (coreCount == 0)
    {
        return DCP_OK;
    }
    if (coreCount > ((dcpSize)-1) / sizeof(DCP_TTCore))
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = dcpLossAllocator(allocator);
    cores = (DCP_TTCore *)DCP_AllocatorAllocate(selected, coreCount * sizeof(DCP_TTCore));
    if (cores == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < coreCount; index++)
    {
        dcpTTCoreZero(&cores[index]);
        cores[index].allocator = selected;
    }
    for (index = 0; index < coreCount; index++)
    {
        dcpI32 rawLeft;
        dcpI32 rawPhysical;
        dcpI32 rawRight;
        status = dcpLossReadInt32(input, &rawLeft);
        if (status == DCP_OK)
        {
            status = dcpLossReadInt32(input, &rawPhysical);
        }
        if (status == DCP_OK)
        {
            status = dcpLossReadInt32(input, &rawRight);
        }
        if (status != DCP_OK)
        {
            DCP_TensorTrainCoresDestroy(cores, coreCount);
            return status;
        }
        if (rawLeft <= 0 || rawPhysical <= 0 || rawRight <= 0)
        {
            DCP_TensorTrainCoresDestroy(cores, coreCount);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        if (!dcpLossSizeMul((dcpSize)rawLeft, (dcpSize)rawPhysical, &valueCount) ||
            !dcpLossSizeMul(valueCount, (dcpSize)rawRight, &valueCount) ||
            !dcpLossSizeMul(valueCount, sizeof(double), &bytes))
        {
            DCP_TensorTrainCoresDestroy(cores, coreCount);
            return DCP_ERROR_OVERFLOW;
        }
        cores[index].values = (double *)DCP_AllocatorAllocate(selected, bytes);
        if (cores[index].values == DCP_NULL)
        {
            DCP_TensorTrainCoresDestroy(cores, coreCount);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        cores[index].leftRank = (dcpSize)rawLeft;
        cores[index].physicalSize = (dcpSize)rawPhysical;
        cores[index].rightRank = (dcpSize)rawRight;
        cores[index].allocator = selected;
        for (valueIndex = 0; valueIndex < valueCount; valueIndex++)
        {
            status = dcpLossReadDouble(input, &cores[index].values[valueIndex]);
            if (status != DCP_OK)
            {
                DCP_TensorTrainCoresDestroy(cores, coreCount);
                return status;
            }
        }
    }
    *coresOut = cores;
    *coreCountOut = coreCount;
    return DCP_OK;
}

void DCP_TensorTrainCoresDestroy(DCP_TTCore *cores, dcpSize coreCount)
{
    const DCP_Allocator *allocator;
    dcpSize index;

    if (cores == DCP_NULL)
    {
        return;
    }
    allocator = coreCount != 0 ? dcpLossAllocator(cores[0].allocator) : DCP_DefaultAllocator();
    for (index = 0; index < coreCount; index++)
    {
        DCP_TensorTrainCoreDestroy(&cores[index]);
    }
    DCP_AllocatorDeallocate(allocator, cores);
}

DCP_Status DCP_TensorTrainContract(const DCP_TTCore *cores, dcpSize coreCount, double *valuesOut,
                                   dcpSize capacity, dcpSize *countOut)
{
    const DCP_Allocator *allocator;
    dcpSize index;
    dcpSize accumulated;
    dcpSize nextDimensions;
    dcpSize nextStateSize;
    dcpSize maximumStateSize;
    dcpSize currentRank;
    dcpSize currentStateSize;
    dcpSize prefix;
    dcpSize physicalValue;
    dcpSize left;
    dcpSize right;
    dcpSize base;
    double *state;
    double *next;
    double stateValue;
    DCP_Status status;

    if (countOut == DCP_NULL || (cores == DCP_NULL && coreCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *countOut = 0;
    if (coreCount == 0)
    {
        return DCP_OK;
    }
    status = dcpTTValidateCores(cores, coreCount);
    if (status != DCP_OK)
    {
        return status;
    }
    accumulated = 1;
    maximumStateSize = 1;
    for (index = 0; index < coreCount; index++)
    {
        if (!dcpLossSizeMul(accumulated, cores[index].physicalSize, &nextDimensions) ||
            !dcpLossSizeMul(nextDimensions, cores[index].rightRank, &nextStateSize))
        {
            return DCP_ERROR_OVERFLOW;
        }
        accumulated = nextDimensions;
        if (nextStateSize > maximumStateSize)
        {
            maximumStateSize = nextStateSize;
        }
    }
    if (accumulated > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (accumulated != 0 && valuesOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (maximumStateSize > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    state = (double *)DCP_AllocatorAllocate(allocator, maximumStateSize * sizeof(double));
    next = (double *)DCP_AllocatorAllocate(allocator, maximumStateSize * sizeof(double));
    if (state == DCP_NULL || next == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, state);
        DCP_AllocatorDeallocate(allocator, next);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < maximumStateSize; index++)
    {
        state[index] = 0.0;
        next[index] = 0.0;
    }
    state[0] = 1.0;
    accumulated = 1;
    currentRank = 1;
    currentStateSize = 1;
    for (index = 0; index < coreCount; index++)
    {
        const DCP_TTCore *core;
        core = &cores[index];
        nextStateSize = accumulated * core->physicalSize * core->rightRank;
        for (prefix = 0; prefix < nextStateSize; prefix++)
        {
            next[prefix] = 0.0;
        }
        for (prefix = 0; prefix < accumulated; prefix++)
        {
            for (physicalValue = 0; physicalValue < core->physicalSize; physicalValue++)
            {
                for (left = 0; left < currentRank; left++)
                {
                    stateValue = state[prefix * currentRank + left];
                    if (stateValue == 0.0)
                    {
                        continue;
                    }
                    base = (prefix * core->physicalSize + physicalValue) * core->rightRank;
                    for (right = 0; right < core->rightRank; right++)
                    {
                        next[base + right] +=
                            stateValue * dcpTTRawValue(core, left, physicalValue, right);
                    }
                }
            }
        }
        accumulated *= core->physicalSize;
        currentRank = core->rightRank;
        currentStateSize = nextStateSize;
        {
            double *swap;
            swap = state;
            state = next;
            next = swap;
        }
    }
    for (index = 0; index < currentStateSize; index++)
    {
        valuesOut[index] = state[index];
    }
    *countOut = currentStateSize;
    DCP_AllocatorDeallocate(allocator, state);
    DCP_AllocatorDeallocate(allocator, next);
    return DCP_OK;
}

DCP_Status DCP_TensorTrainContractAt(const DCP_TTCore *cores, dcpSize coreCount,
                                     const dcpSize *coordinates, double *valueOut)
{
    const DCP_Allocator *allocator;
    dcpSize index;
    dcpSize maxRank;
    dcpSize currentRank;
    dcpSize left;
    dcpSize right;
    dcpSize physical;
    double *state;
    double *next;
    double stateValue;
    DCP_Status status;

    if (cores == DCP_NULL || coordinates == DCP_NULL || valueOut == DCP_NULL || coreCount == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpTTValidateCores(cores, coreCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < coreCount; index++)
    {
        if (coordinates[index] >= cores[index].physicalSize)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    maxRank = 1;
    for (index = 0; index < coreCount; index++)
    {
        if (cores[index].rightRank > maxRank)
        {
            maxRank = cores[index].rightRank;
        }
    }
    if (maxRank > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    state = (double *)DCP_AllocatorAllocate(allocator, maxRank * sizeof(double));
    next = (double *)DCP_AllocatorAllocate(allocator, maxRank * sizeof(double));
    if (state == DCP_NULL || next == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, state);
        DCP_AllocatorDeallocate(allocator, next);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < maxRank; index++)
    {
        state[index] = 0.0;
        next[index] = 0.0;
    }
    state[0] = 1.0;
    currentRank = 1;
    for (index = 0; index < coreCount; index++)
    {
        const DCP_TTCore *core;
        core = &cores[index];
        physical = coordinates[index];
        for (right = 0; right < core->rightRank; right++)
        {
            next[right] = 0.0;
        }
        for (left = 0; left < currentRank; left++)
        {
            stateValue = state[left];
            if (stateValue == 0.0)
            {
                continue;
            }
            for (right = 0; right < core->rightRank; right++)
            {
                next[right] += stateValue * dcpTTRawValue(core, left, physical, right);
            }
        }
        for (right = 0; right < core->rightRank; right++)
        {
            state[right] = next[right];
        }
        currentRank = core->rightRank;
    }
    *valueOut = state[0];
    DCP_AllocatorDeallocate(allocator, state);
    DCP_AllocatorDeallocate(allocator, next);
    return DCP_OK;
}
