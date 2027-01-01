#include "dcp/entropy/ansfreq.h"

DCP_Status DCP_AnsFrequencyNormalize(const dcpU64 *counts, dcpU64 totalCount, dcpU32 *frequencies)
{
    dcpU32 present[256];
    dcpU32 presentCount;
    dcpU32 symbol;
    dcpU64 sum;
    dcpU32 best;
    dcpU32 index;
    if (counts == DCP_NULL || frequencies == DCP_NULL || totalCount == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    presentCount = 0;
    for (symbol = 0; symbol < 256U; symbol++)
    {
        frequencies[symbol] = 0;
        if (counts[symbol] > 0)
        {
            present[presentCount++] = symbol;
        }
    }
    if (presentCount == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (presentCount == 1)
    {
        frequencies[present[0]] = DCP_ANS_TOTAL_FREQUENCY;
        return DCP_OK;
    }
    sum = 0;
    for (index = 0; index < presentCount; index++)
    {
        dcpU64 quotient;
        symbol = present[index];
        quotient = (counts[symbol] * (dcpU64)DCP_ANS_TOTAL_FREQUENCY) / totalCount;
        if (quotient < 1)
        {
            quotient = 1;
        }
        frequencies[symbol] = (dcpU32)quotient;
        sum += quotient;
    }
    while (sum < DCP_ANS_TOTAL_FREQUENCY)
    {
        best = present[0];
        for (index = 1; index < presentCount; index++)
        {
            symbol = present[index];
            if (counts[symbol] > counts[best] || (counts[symbol] == counts[best] && symbol < best))
            {
                best = symbol;
            }
        }
        frequencies[best]++;
        sum++;
    }
    while (sum > DCP_ANS_TOTAL_FREQUENCY)
    {
        dcpBool found = DCP_FALSE;
        best = 0;
        for (index = 0; index < presentCount; index++)
        {
            symbol = present[index];
            if (frequencies[symbol] > 1)
            {
                if (!found || frequencies[symbol] > frequencies[best] ||
                    (frequencies[symbol] == frequencies[best] && symbol < best))
                {
                    best = symbol;
                    found = DCP_TRUE;
                }
            }
        }
        if (!found)
        {
            return DCP_ERROR_INTERNAL;
        }
        frequencies[best]--;
        sum--;
    }
    return DCP_OK;
}

DCP_Status DCP_AnsFrequencyCumulative(const dcpU32 *frequencies, dcpU32 *cumulative)
{
    dcpU32 sum;
    dcpU32 symbol;
    if (frequencies == DCP_NULL || cumulative == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    sum = 0;
    for (symbol = 0; symbol < 256U; symbol++)
    {
        cumulative[symbol] = sum;
        sum += frequencies[symbol];
    }
    return DCP_OK;
}
