#include "dcp/prim/startstp.h"

#include "internal/intutil.h"

typedef struct DcpStartStopStages
{
    dcpU32 widths[DCP_STARTSTOP_MAXIMUM_STAGES];
    dcpU64 minimums[DCP_STARTSTOP_MAXIMUM_STAGES];
    dcpU64 maximums[DCP_STARTSTOP_MAXIMUM_STAGES];
} DcpStartStopStages;

static DCP_Status dcpStartStopBuild(const dcpU32 *stepBits, dcpU32 stageCount,
                                    DcpStartStopStages *stages)
{
    dcpU32 index;
    dcpU32 cumulativeWidth;
    dcpU32 step;
    dcpU64 cumulativeOffset;
    dcpU64 rangeSize;
    dcpU8 lastStage;

    if (stepBits == DCP_NULL || stageCount == 0 || stageCount > DCP_STARTSTOP_MAXIMUM_STAGES)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    cumulativeWidth = 0;
    cumulativeOffset = 0;
    for (index = 0; index < stageCount; index++)
    {
        step = stepBits[index];
        if (cumulativeWidth + step > 63)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        cumulativeWidth += step;
        stages->widths[index] = cumulativeWidth;
        stages->minimums[index] = cumulativeOffset;
        lastStage = index + 1 == stageCount ? 1 : 0;
        rangeSize = ((dcpU64)1) << cumulativeWidth;
        if (lastStage)
        {
            if (cumulativeOffset > DCP_U64_MAX - (rangeSize - 1))
            {
                return DCP_ERROR_OVERFLOW;
            }
            stages->maximums[index] = cumulativeOffset + rangeSize - 1;
        }
        else
        {
            stages->maximums[index] = cumulativeOffset + rangeSize - 1;
            if (cumulativeOffset > DCP_U64_MAX - rangeSize)
            {
                return DCP_ERROR_OVERFLOW;
            }
            cumulativeOffset += rangeSize;
        }
    }
    return DCP_OK;
}

static dcpU32 dcpStartStopFindStage(const DcpStartStopStages *stages, dcpU32 stageCount,
                                    dcpU64 value)
{
    dcpU32 index;

    for (index = 0; index < stageCount; index++)
    {
        if (value <= stages->maximums[index])
        {
            return index;
        }
    }
    return stageCount;
}

static dcpU32 dcpStartStopPrefixLength(dcpU32 stage, dcpU32 stageCount)
{
    if (stage + 1 == stageCount)
    {
        return stageCount - 1;
    }
    return stage + 1;
}

DCP_Status DCP_StartStopRead(DCP_BitInput *input, const dcpU32 *stepBits, dcpU32 stageCount,
                             dcpU64 *value)
{
    DcpStartStopStages stages;
    dcpU64 dataValue;
    dcpU64 decodedValue;
    dcpU8 bit;
    dcpU32 stage;
    dcpU32 zeroCount;
    dcpU8 foundOne;
    DCP_Status status;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpStartStopBuild(stepBits, stageCount, &stages);
    if (status != DCP_OK)
    {
        return status;
    }
    if (stageCount == 1)
    {
        stage = 0;
    }
    else
    {
        zeroCount = 0;
        foundOne = 0;
        while (zeroCount < stageCount - 1)
        {
            status = DCP_BitInputReadBit(input, &bit);
            if (status != DCP_OK)
            {
                return status;
            }
            if (bit != 0)
            {
                foundOne = 1;
                break;
            }
            zeroCount++;
        }
        if (foundOne != 0)
        {
            if (zeroCount >= stageCount - 1)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            stage = zeroCount;
        }
        else
        {
            stage = stageCount - 1;
        }
    }
    status = DCP_BitInputReadBits64(input, stages.widths[stage], &dataValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (stages.minimums[stage] > DCP_U64_MAX - dataValue)
    {
        return DCP_ERROR_OVERFLOW;
    }
    decodedValue = stages.minimums[stage] + dataValue;
    if (decodedValue > stages.maximums[stage])
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    *value = decodedValue;
    return DCP_OK;
}

DCP_Status DCP_StartStopWrite(DCP_BitOutput *output, const dcpU32 *stepBits, dcpU32 stageCount,
                              dcpU64 value)
{
    DcpStartStopStages stages;
    dcpU32 stage;
    dcpU32 prefixLength;
    dcpU32 index;
    dcpU64 dataValue;
    DCP_Status status;

    status = dcpStartStopBuild(stepBits, stageCount, &stages);
    if (status != DCP_OK)
    {
        return status;
    }
    stage = dcpStartStopFindStage(&stages, stageCount, value);
    if (stage >= stageCount)
    {
        return DCP_ERROR_OVERFLOW;
    }
    prefixLength = dcpStartStopPrefixLength(stage, stageCount);
    if (stage + 1 == stageCount)
    {
        for (index = 0; index < prefixLength; index++)
        {
            status = DCP_BitOutputWriteBit(output, 0);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    else
    {
        for (index = 0; index + 1 < prefixLength; index++)
        {
            status = DCP_BitOutputWriteBit(output, 0);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        status = DCP_BitOutputWriteBit(output, 1);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    dataValue = value - stages.minimums[stage];
    return DCP_BitOutputWriteBits64(output, stages.widths[stage], dataValue);
}

DCP_Status DCP_StartStopSize(dcpU64 value, const dcpU32 *stepBits, dcpU32 stageCount,
                             dcpU32 *sizeInBits)
{
    DcpStartStopStages stages;
    dcpU32 stage;
    DCP_Status status;

    if (sizeInBits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpStartStopBuild(stepBits, stageCount, &stages);
    if (status != DCP_OK)
    {
        return status;
    }
    stage = dcpStartStopFindStage(&stages, stageCount, value);
    if (stage >= stageCount)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *sizeInBits = dcpStartStopPrefixLength(stage, stageCount) + stages.widths[stage];
    return DCP_OK;
}
