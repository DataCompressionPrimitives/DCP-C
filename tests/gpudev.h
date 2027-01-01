#ifndef DCP_TESTS_GPU_DEV_H
#define DCP_TESTS_GPU_DEV_H

#include "dcp/util/bitutil.h"
#include "dcp/util/zigzag.h"

#include <stdio.h>

namespace dcp_gpu_dev
{

static const int kMaxReportedMismatches = 8;

static const dcpU32 kMaskInputs[] = {
    0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 15u, 16u, 31u, 32u, 64u, 0xFFFFFFFFu
};
static const dcpSize kMaskCount = sizeof(kMaskInputs) / sizeof(kMaskInputs[0]);

static const dcpSize kReverseCount = 256u;

static const dcpI32 kZigZag32SignedInputs[] = {
    (dcpI32)0, (dcpI32)1, (dcpI32)-1, (dcpI32)2, (dcpI32)-2, (dcpI32)3, (dcpI32)-3,
    (dcpI32)7, (dcpI32)-7, (dcpI32)127, (dcpI32)-128, (dcpI32)255, (dcpI32)-256,
    (dcpI32)32767, (dcpI32)-32768, (dcpI32)65535, (dcpI32)-65536,
    (dcpI32)0x7FFFFFFF, (dcpI32)(-2147483647 - 1),
    (dcpI32)0x12345678, (dcpI32)-0x12345678,
    (dcpI32)0x0F0F0F0F, (dcpI32)-0x0F0F0F0F
};
static const dcpSize kZigZag32SignedCount =
    sizeof(kZigZag32SignedInputs) / sizeof(kZigZag32SignedInputs[0]);

static const dcpU32 kZigZag32UnsignedInputs[] = {
    0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u,
    0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu,
    0xAAAAAAAAu, 0x55555555u, 0x12345678u, 0xF0F0F0F0u
};
static const dcpSize kZigZag32UnsignedCount =
    sizeof(kZigZag32UnsignedInputs) / sizeof(kZigZag32UnsignedInputs[0]);

static const dcpI64 kZigZag64SignedInputs[] = {
    (dcpI64)0, (dcpI64)1, (dcpI64)-1, (dcpI64)2, (dcpI64)-2, (dcpI64)3, (dcpI64)-3,
    (dcpI64)127, (dcpI64)-128, (dcpI64)32767, (dcpI64)-32768,
    (dcpI64)2147483647LL, (dcpI64)-2147483648LL,
    (dcpI64)4294967295LL, (dcpI64)-4294967296LL,
    (dcpI64)0x7FFFFFFFFFFFFFFFLL,
    (dcpI64)(-9223372036854775807LL - 1),
    (dcpI64)0x0123456789ABCDEFLL,
    (dcpI64)-0x0123456789ABCDEFLL,
    (dcpI64)0x7F7F7F7F7F7F7F7FLL,
    (dcpI64)-0x7F7F7F7F7F7F7F7FLL
};
static const dcpSize kZigZag64SignedCount =
    sizeof(kZigZag64SignedInputs) / sizeof(kZigZag64SignedInputs[0]);

static const dcpU64 kZigZag64UnsignedInputs[] = {
    (dcpU64)0, (dcpU64)1, (dcpU64)2, (dcpU64)3, (dcpU64)4, (dcpU64)5, (dcpU64)6,
    (dcpU64)7, (dcpU64)0x7FFFFFFFULL, (dcpU64)0x80000000ULL, (dcpU64)0xFFFFFFFFULL,
    (dcpU64)0x100000000ULL, (dcpU64)0x7FFFFFFFFFFFFFFFULL,
    (dcpU64)0x8000000000000000ULL, (dcpU64)0xFFFFFFFFFFFFFFFFULL,
    (dcpU64)0xAAAAAAAAAAAAAAAAULL, (dcpU64)0x5555555555555555ULL,
    (dcpU64)0x0123456789ABCDEFULL, (dcpU64)0xFEDCBA9876543210ULL
};
static const dcpSize kZigZag64UnsignedCount =
    sizeof(kZigZag64UnsignedInputs) / sizeof(kZigZag64UnsignedInputs[0]);

inline void FillReverseInput(dcpU8 *output, dcpSize count)
{
    dcpSize index;
    for (index = 0u; index < count; ++index)
    {
        output[index] = (dcpU8)index;
    }
}

inline dcpU8 ExpectedMask(dcpU32 bitCount)
{
    dcpU32 value = 0u;
    dcpU32 index;
    if (bitCount >= 8u)
    {
        return (dcpU8)0xFFu;
    }
    for (index = 0u; index < bitCount; ++index)
    {
        value = (value << 1) | 1u;
    }
    return (dcpU8)value;
}

inline dcpU32 ExpectedReverse8(dcpU8 value)
{
    dcpU32 result = 0u;
    dcpU32 index;
    for (index = 0u; index < 8u; ++index)
    {
        if ((((dcpU32)value) & (1u << index)) != 0u)
        {
            result |= (1u << (7u - index));
        }
    }
    return result;
}

inline dcpU32 ExpectedZigZagEncode32(dcpI32 value)
{
    long long wide = (long long)value;
    unsigned long long encoded;
    if (wide < 0)
    {
        encoded = (unsigned long long)(-(wide * 2) - 1);
    }
    else
    {
        encoded = (unsigned long long)(wide * 2);
    }
    return (dcpU32)(encoded & 0xFFFFFFFFULL);
}

inline dcpI32 ExpectedZigZagDecode32(dcpU32 value)
{
    dcpU64 wide = (dcpU64)value;
    long long decoded;
    if ((wide & 1u) != 0u)
    {
        decoded = -(long long)((wide >> 1) + 1u);
    }
    else
    {
        decoded = (long long)(wide >> 1);
    }
    return (dcpI32)decoded;
}

inline dcpU64 ExpectedZigZagEncode64(dcpI64 value)
{
    dcpU64 magnitude;
    if (value < 0)
    {
        magnitude = (dcpU64)(-(value + 1));
        magnitude += 1u;
        return (magnitude << 1) - 1u;
    }
    magnitude = (dcpU64)value;
    return magnitude << 1;
}

inline dcpI64 ExpectedZigZagDecode64(dcpU64 value)
{
    dcpU64 magnitude;
    if ((value & 1u) != 0u)
    {
        magnitude = (value >> 1) + 1u;
        return (dcpI64)((dcpU64)0u - magnitude);
    }
    return (dcpI64)(value >> 1);
}

inline void ReportResult(const char *name, int mismatches, int *failures)
{
    if (mismatches == 0)
    {
        printf("PASS: %s\n", name);
    }
    else
    {
        printf("FAIL: %s (%d mismatch(es))\n", name, mismatches);
        *failures += mismatches;
    }
}

inline int CheckMask(const dcpU8 *actual, dcpSize count)
{
    int mismatches = 0;
    int shown = 0;
    dcpSize index;
    if (count != kMaskCount)
    {
        printf("FAIL mask: expected %lu outputs, got %lu\n", (unsigned long)kMaskCount,
               (unsigned long)count);
        return 1;
    }
    for (index = 0u; index < count; ++index)
    {
        dcpU8 expected = ExpectedMask(kMaskInputs[index]);
        if (actual[index] != expected)
        {
            ++mismatches;
            if (shown < kMaxReportedMismatches)
            {
                printf("FAIL mask[%lu]: bitCount=%lu expected=0x%02X actual=0x%02X\n",
                       (unsigned long)index, (unsigned long)kMaskInputs[index],
                       (unsigned int)expected, (unsigned int)actual[index]);
                ++shown;
            }
        }
    }
    if (mismatches > shown)
    {
        printf("FAIL mask: %d mismatches total (%d not shown)\n", mismatches, mismatches - shown);
    }
    return mismatches;
}

inline int CheckReverse8(const dcpU32 *actual, dcpSize count)
{
    int mismatches = 0;
    int shown = 0;
    dcpSize index;
    if (count != kReverseCount)
    {
        printf("FAIL reverse8: expected %lu outputs, got %lu\n", (unsigned long)kReverseCount,
               (unsigned long)count);
        return 1;
    }
    for (index = 0u; index < count; ++index)
    {
        dcpU8 input = (dcpU8)index;
        dcpU32 expected = ExpectedReverse8(input);
        if (actual[index] != expected)
        {
            ++mismatches;
            if (shown < kMaxReportedMismatches)
            {
                printf("FAIL reverse8[%lu]: input=0x%02X expected=0x%08lX actual=0x%08lX\n",
                       (unsigned long)index, (unsigned int)input, (unsigned long)expected,
                       (unsigned long)actual[index]);
                ++shown;
            }
        }
    }
    if (mismatches > shown)
    {
        printf("FAIL reverse8: %d mismatches total (%d not shown)\n", mismatches,
               mismatches - shown);
    }
    return mismatches;
}

inline int CheckZigZag32Encode(const dcpU32 *encoded, const dcpI32 *roundtrip, dcpSize count)
{
    int mismatches = 0;
    int shown = 0;
    dcpSize index;
    if (count != kZigZag32SignedCount)
    {
        printf("FAIL zigzag32 encode: expected %lu outputs, got %lu\n",
               (unsigned long)kZigZag32SignedCount, (unsigned long)count);
        return 1;
    }
    for (index = 0u; index < count; ++index)
    {
        dcpI32 input = kZigZag32SignedInputs[index];
        dcpU32 expected = ExpectedZigZagEncode32(input);
        if (encoded[index] != expected || roundtrip[index] != input)
        {
            ++mismatches;
            if (shown < kMaxReportedMismatches)
            {
                printf("FAIL zigzag32encode[%lu]: input=%ld expectedEnc=0x%08lX actualEnc=0x%08lX "
                       "expectedRoundtrip=%ld actualRoundtrip=%ld\n",
                       (unsigned long)index, (long)input, (unsigned long)expected,
                       (unsigned long)encoded[index], (long)input, (long)roundtrip[index]);
                ++shown;
            }
        }
    }
    if (mismatches > shown)
    {
        printf("FAIL zigzag32 encode: %d mismatches total (%d not shown)\n", mismatches,
               mismatches - shown);
    }
    return mismatches;
}

inline int CheckZigZag32Decode(const dcpI32 *actual, dcpSize count)
{
    int mismatches = 0;
    int shown = 0;
    dcpSize index;
    if (count != kZigZag32UnsignedCount)
    {
        printf("FAIL zigzag32 decode: expected %lu outputs, got %lu\n",
               (unsigned long)kZigZag32UnsignedCount, (unsigned long)count);
        return 1;
    }
    for (index = 0u; index < count; ++index)
    {
        dcpU32 input = kZigZag32UnsignedInputs[index];
        dcpI32 expected = ExpectedZigZagDecode32(input);
        if (actual[index] != expected)
        {
            ++mismatches;
            if (shown < kMaxReportedMismatches)
            {
                printf("FAIL zigzag32decode[%lu]: input=0x%08lX expected=%ld actual=%ld\n",
                       (unsigned long)index, (unsigned long)input, (long)expected,
                       (long)actual[index]);
                ++shown;
            }
        }
    }
    if (mismatches > shown)
    {
        printf("FAIL zigzag32 decode: %d mismatches total (%d not shown)\n", mismatches,
               mismatches - shown);
    }
    return mismatches;
}

inline int CheckZigZag64Encode(const dcpU64 *encoded, const dcpI64 *roundtrip, dcpSize count)
{
    int mismatches = 0;
    int shown = 0;
    dcpSize index;
    if (count != kZigZag64SignedCount)
    {
        printf("FAIL zigzag64 encode: expected %lu outputs, got %lu\n",
               (unsigned long)kZigZag64SignedCount, (unsigned long)count);
        return 1;
    }
    for (index = 0u; index < count; ++index)
    {
        dcpI64 input = kZigZag64SignedInputs[index];
        dcpU64 expected = ExpectedZigZagEncode64(input);
        if (encoded[index] != expected || roundtrip[index] != input)
        {
            ++mismatches;
            if (shown < kMaxReportedMismatches)
            {
                printf("FAIL zigzag64encode[%lu]: input=%lld expectedEnc=0x%016llX "
                       "actualEnc=0x%016llX expectedRoundtrip=%lld actualRoundtrip=%lld\n",
                       (unsigned long)index, (long long)input, (unsigned long long)expected,
                       (unsigned long long)encoded[index], (long long)input,
                       (long long)roundtrip[index]);
                ++shown;
            }
        }
    }
    if (mismatches > shown)
    {
        printf("FAIL zigzag64 encode: %d mismatches total (%d not shown)\n", mismatches,
               mismatches - shown);
    }
    return mismatches;
}

inline int CheckZigZag64Decode(const dcpI64 *actual, dcpSize count)
{
    int mismatches = 0;
    int shown = 0;
    dcpSize index;
    if (count != kZigZag64UnsignedCount)
    {
        printf("FAIL zigzag64 decode: expected %lu outputs, got %lu\n",
               (unsigned long)kZigZag64UnsignedCount, (unsigned long)count);
        return 1;
    }
    for (index = 0u; index < count; ++index)
    {
        dcpU64 input = kZigZag64UnsignedInputs[index];
        dcpI64 expected = ExpectedZigZagDecode64(input);
        if (actual[index] != expected)
        {
            ++mismatches;
            if (shown < kMaxReportedMismatches)
            {
                printf("FAIL zigzag64decode[%lu]: input=0x%016llX expected=%lld actual=%lld\n",
                       (unsigned long)index, (unsigned long long)input, (long long)expected,
                       (long long)actual[index]);
                ++shown;
            }
        }
    }
    if (mismatches > shown)
    {
        printf("FAIL zigzag64 decode: %d mismatches total (%d not shown)\n", mismatches,
               mismatches - shown);
    }
    return mismatches;
}

} // namespace dcp_gpu_dev

#endif
