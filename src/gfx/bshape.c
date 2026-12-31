#include "dcp/gfx/bshape.h"

#define DCP_BSHAPE_MASK_BITS 32
#define DCP_BSHAPE_MAXIMUM_COUNT 31

static DCP_Status dcpBshapeValidate(dcpI32 mask, const dcpI32 *const *exclusiveGroups,
                                    const dcpSize *groupLengths, dcpSize groupCount)
{
    dcpU8 seen[DCP_BSHAPE_MASK_BITS];
    dcpSize group;
    dcpSize item;
    dcpSize length;
    const dcpI32 *entries;
    dcpI32 index;
    dcpSize bit;

    if (mask < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (exclusiveGroups == DCP_NULL || groupLengths == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (group = 0; group < groupCount; group++)
    {
        length = groupLengths[group];
        entries = exclusiveGroups[group];
        if (length == 0 || entries == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        for (bit = 0; bit < DCP_BSHAPE_MASK_BITS; bit++)
        {
            seen[bit] = 0;
        }
        for (item = 0; item < length; item++)
        {
            index = entries[item];
            if (index < 0 || index >= DCP_BSHAPE_MAXIMUM_COUNT)
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
            if (seen[(dcpSize)index] != 0)
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
            seen[(dcpSize)index] = 1;
        }
    }
    return DCP_OK;
}

static dcpBool dcpBshapeIsSet(dcpI32 mask, dcpI32 index)
{
    return (((dcpU32)mask & ((dcpU32)1 << (dcpU32)index)) != 0) ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_BlendshapeMaskIsValid(dcpI32 mask, const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpBool *valid)
{
    dcpSize group;
    dcpSize item;
    dcpSize length;
    const dcpI32 *entries;
    dcpU32 active;
    DCP_Status status;

    if (valid == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBshapeValidate(mask, exclusiveGroups, groupLengths, groupCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (group = 0; group < groupCount; group++)
    {
        length = groupLengths[group];
        entries = exclusiveGroups[group];
        active = 0;
        for (item = 0; item < length; item++)
        {
            if (dcpBshapeIsSet(mask, entries[item]))
            {
                active++;
            }
        }
        if (active > 1)
        {
            *valid = DCP_FALSE;
            return DCP_OK;
        }
    }
    *valid = DCP_TRUE;
    return DCP_OK;
}

DCP_Status DCP_BlendshapeMaskEnforce(dcpI32 mask, const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpI32 *enforced)
{
    dcpSize group;
    dcpSize item;
    dcpSize length;
    const dcpI32 *entries;
    dcpI32 result;
    dcpI32 selected;
    dcpI32 index;
    DCP_Status status;

    if (enforced == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBshapeValidate(mask, exclusiveGroups, groupLengths, groupCount);
    if (status != DCP_OK)
    {
        return status;
    }
    result = mask;
    for (group = 0; group < groupCount; group++)
    {
        length = groupLengths[group];
        entries = exclusiveGroups[group];
        selected = -1;
        for (item = 0; item < length; item++)
        {
            index = entries[item];
            if (dcpBshapeIsSet(result, index))
            {
                if (selected == -1)
                {
                    selected = index;
                }
                else
                {
                    result = (dcpI32)((dcpU32)result & ~((dcpU32)1 << (dcpU32)index));
                }
            }
        }
    }
    *enforced = result;
    return DCP_OK;
}

DCP_Status DCP_BlendshapeMaskCombine(dcpI32 firstMask, dcpI32 secondMask,
                                     const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpI32 *combined)
{
    dcpI32 merged;

    if (combined == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (firstMask < 0 || secondMask < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    merged = (dcpI32)((dcpU32)firstMask | (dcpU32)secondMask);
    return DCP_BlendshapeMaskEnforce(merged, exclusiveGroups, groupLengths, groupCount, combined);
}
