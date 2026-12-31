#include "dcp/dcp.h"
#include "dcp/gfx/morton3d.h"
#include "dcp/gfx/octnorm.h"
#include "dcp/gfx/octxform.h"
#include "dcp/gfx/stquat.h"
#include "dcp/gfx/stqxform.h"
#include "dcp/gfx/gslod.h"
#include "dcp/gfx/splatt.h"
#include "dcp/gfx/meshpage.h"
#include "dcp/gfx/texblk.h"
#include "dcp/gfx/vtexmip.h"
#include "dcp/gfx/psd.h"
#include "dcp/gfx/qspline.h"
#include "dcp/gfx/bshape.h"
#include "dcp/gfx/mmindex.h"
#include "dcp/gfx/shprobe.h"
#include "dcp/gfx/xordelta.h"

#include <stdio.h>
#include <string.h>

static int gFailures = 0;

#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                            \
            gFailures++;                                                                           \
        }                                                                                          \
    } while (0)

static double gfxSqrt(double x)
{
    double y;
    dcpU32 iteration;

    if (x <= 0.0)
    {
        return 0.0;
    }
    y = x > 1.0 ? x : 1.0;
    for (iteration = 0; iteration < 80; iteration++)
    {
        y = 0.5 * (y + x / y);
    }
    return y;
}

static int gfxClose(double expected, double actual, double tolerance)
{
    double difference;

    difference = expected - actual;
    if (difference < 0.0)
    {
        difference = -difference;
    }
    return difference <= tolerance ? 1 : 0;
}

static int gfxCloseF(float expected, float actual, double tolerance)
{
    return gfxClose((double)expected, (double)actual, tolerance);
}

static float gfxFloatFromBits(dcpU32 bits)
{
    float value;

    memcpy(&value, &bits, sizeof(float));
    return value;
}

static double gfxDoubleFromBits(dcpU64 bits)
{
    double value;

    memcpy(&value, &bits, sizeof(double));
    return value;
}

static dcpU32 gfxFloatBits(float value)
{
    dcpU32 bits;

    memcpy(&bits, &value, sizeof(float));
    return bits;
}

static void gfxPutU32BE(dcpU8 *bytes, dcpU32 value)
{
    bytes[0] = (dcpU8)((value >> 24) & 0xFFU);
    bytes[1] = (dcpU8)((value >> 16) & 0xFFU);
    bytes[2] = (dcpU8)((value >> 8) & 0xFFU);
    bytes[3] = (dcpU8)(value & 0xFFU);
}

static dcpU32 gfxGetU32BE(const dcpU8 *bytes)
{
    return ((dcpU32)bytes[0] << 24) | ((dcpU32)bytes[1] << 16) | ((dcpU32)bytes[2] << 8) |
           (dcpU32)bytes[3];
}

static void gfxPutFloatBE(dcpU8 *bytes, float value)
{
    gfxPutU32BE(bytes, gfxFloatBits(value));
}

static float gfxGetFloatBE(const dcpU8 *bytes)
{
    return gfxFloatFromBits(gfxGetU32BE(bytes));
}

static void testMorton(void)
{
    dcpU64 code;
    dcpI32 coordinates[3];
    const dcpI32 x[4] = {2, 1, 2, 0};
    const dcpI32 y[4] = {1, 0, 1, 0};
    const dcpI32 z[4] = {0, 0, 0, 0};
    dcpSize order[4];
    const dcpI32 sampleX[5] = {0, 1, 123456, 2097151, 777};
    const dcpI32 sampleY[5] = {0, 2, 654321, 2097151, 1};
    const dcpI32 sampleZ[5] = {0, 4, 99999, 2097151, 2097150};
    dcpSize index;

    CHECK(DCP_Morton3DEncode(0, 0, 0, &code) == DCP_OK && code == 0);
    CHECK(DCP_Morton3DEncode(1, 0, 0, &code) == DCP_OK && code == 1);
    CHECK(DCP_Morton3DEncode(0, 1, 0, &code) == DCP_OK && code == 2);
    CHECK(DCP_Morton3DEncode(0, 0, 1, &code) == DCP_OK && code == 4);
    CHECK(DCP_Morton3DEncode(1, 1, 1, &code) == DCP_OK && code == 7);
    CHECK(DCP_Morton3DEncode(2, 2, 2, &code) == DCP_OK && code == 56);
    CHECK(DCP_Morton3DEncode(2097151, 2097151, 2097151, &code) == DCP_OK);
    CHECK(code == (((dcpU64)1 << 63) - 1));
    CHECK(DCP_Morton3DDecode(code, coordinates) == DCP_OK);
    CHECK(coordinates[0] == 2097151 && coordinates[1] == 2097151 && coordinates[2] == 2097151);
    for (index = 0; index < 4; index++)
    {
        CHECK(DCP_Morton3DEncode(x[index], y[index], z[index], &code) == DCP_OK);
        CHECK(DCP_Morton3DDecode(code, coordinates) == DCP_OK);
        CHECK(coordinates[0] == x[index]);
        CHECK(coordinates[1] == y[index]);
        CHECK(coordinates[2] == z[index]);
    }
    for (index = 0; index < 5; index++)
    {
        CHECK(DCP_Morton3DEncode(sampleX[index], sampleY[index], sampleZ[index], &code) == DCP_OK);
        CHECK(DCP_Morton3DDecode(code, coordinates) == DCP_OK);
        CHECK(coordinates[0] == sampleX[index]);
        CHECK(coordinates[1] == sampleY[index]);
        CHECK(coordinates[2] == sampleZ[index]);
    }

    CHECK(DCP_Morton3DEncode(-1, 0, 0, &code) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Morton3DEncode(0, 2097152, 0, &code) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Morton3DEncode(0, 0, 2097152, &code) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Morton3DEncode(0, 0, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Morton3DDecode(((dcpU64)1 << 63), coordinates) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Morton3DDecode(0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_Morton3DSortOrder(x, y, z, 4, order, DCP_NULL) == DCP_OK);
    CHECK(order[0] == 3);
    CHECK(order[1] == 1);
    CHECK(order[2] == 0);
    CHECK(order[3] == 2);
    CHECK(DCP_Morton3DSortOrder(x, y, z, 0, DCP_NULL, DCP_NULL) == DCP_OK);
    CHECK(DCP_Morton3DSortOrder(DCP_NULL, y, z, 4, order, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Morton3DSortOrder(x, y, z, 4, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    {
        const dcpI32 badX[1] = {-2};
        const dcpI32 goodY[1] = {0};
        const dcpI32 goodZ[1] = {0};
        dcpSize oneOrder[1];

        CHECK(DCP_Morton3DSortOrder(badX, goodY, goodZ, 1, oneOrder, DCP_NULL) ==
              DCP_ERROR_INVALID_ARGUMENT);
    }
}

static void testOctahedral(void)
{
    static const float directions[8][3] = {
        {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f},    {0.0f, 0.0f, 1.0f},  {0.0f, 0.0f, -1.0f},
        {1.0f, 2.0f, 3.0f}, {-1.0f, -2.0f, -3.0f}, {0.3f, -0.5f, 0.8f}, {-0.7f, 0.1f, -0.66f}};
    dcpU32 packed;
    float normal[3];
    double length;
    double dot;
    dcpSize index;
    dcpU32 bits;

    CHECK(DCP_OctahedralNormalPack(0.0f, 0.0f, 0.0f, 10, &packed) == DCP_OK);
    CHECK(packed == (512U | (512U << 10)));
    CHECK(DCP_OctahedralNormalUnpack(packed, 10, normal) == DCP_OK);
    length = gfxSqrt((double)normal[0] * normal[0] + (double)normal[1] * normal[1] +
                     (double)normal[2] * normal[2]);
    CHECK(gfxClose(1.0, length, 1e-5));

    for (index = 0; index < 8; index++)
    {
        CHECK(DCP_OctahedralNormalPack(directions[index][0], directions[index][1],
                                       directions[index][2], 10, &packed) == DCP_OK);
        CHECK(DCP_OctahedralNormalUnpack(packed, 10, normal) == DCP_OK);
        length = gfxSqrt((double)normal[0] * normal[0] + (double)normal[1] * normal[1] +
                         (double)normal[2] * normal[2]);
        CHECK(gfxClose(1.0, length, 1e-5));
        dot = ((double)directions[index][0] * normal[0] + (double)directions[index][1] * normal[1] +
               (double)directions[index][2] * normal[2]);
        dot /= gfxSqrt((double)directions[index][0] * directions[index][0] +
                       (double)directions[index][1] * directions[index][1] +
                       (double)directions[index][2] * directions[index][2]);
        CHECK(dot > 0.995);

        CHECK(DCP_OctahedralNormalPack(directions[index][0], directions[index][1],
                                       directions[index][2], 15, &packed) == DCP_OK);
        CHECK(DCP_OctahedralNormalUnpack(packed, 15, normal) == DCP_OK);
        dot = ((double)directions[index][0] * normal[0] + (double)directions[index][1] * normal[1] +
               (double)directions[index][2] * normal[2]);
        dot /= gfxSqrt((double)directions[index][0] * directions[index][0] +
                       (double)directions[index][1] * directions[index][1] +
                       (double)directions[index][2] * directions[index][2]);
        CHECK(dot > 0.99998);
    }
    for (bits = 2; bits <= 15; bits++)
    {
        CHECK(DCP_OctahedralNormalPack(0.0f, 0.0f, 0.0f, bits, &packed) == DCP_OK);
        CHECK(DCP_OctahedralNormalUnpack(packed, bits, normal) == DCP_OK);
        length = gfxSqrt((double)normal[0] * normal[0] + (double)normal[1] * normal[1] +
                         (double)normal[2] * normal[2]);
        CHECK(gfxClose(1.0, length, 1e-5));
    }
    CHECK(DCP_OctahedralNormalPack(1.0f, 0.0f, 0.0f, 1, &packed) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalPack(1.0f, 0.0f, 0.0f, 16, &packed) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalPack(1.0f, 0.0f, 0.0f, 10, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalUnpack(0, 1, normal) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalUnpack(0, 16, normal) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalUnpack(0, 10, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalPack(gfxFloatFromBits(0x7FC00000U), 0.0f, 0.0f, 10, &packed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalPack(0.0f, gfxFloatFromBits(0x7F800000U), 0.0f, 10, &packed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalPack(0.0f, 0.0f, gfxFloatFromBits(0xFF800000U), 10, &packed) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testTransforms(void)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    dcpU8 bytes[16];
    dcpU8 copied[16];
    dcpU32 packed;
    float normal[3];
    float quaternion[4];
    float unpacked[3];
    float expectedQuaternion[4];
    const dcpU8 *data;
    dcpSize size;
    dcpU32 index;

    gfxPutFloatBE(bytes, 1.0f);
    gfxPutFloatBE(bytes + 4, 0.0f);
    gfxPutFloatBE(bytes + 8, 0.0f);
    CHECK(DCP_CreateByteArrayBitInput(&input, bytes, 12) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator()) == DCP_OK);
    CHECK(DCP_OctahedralNormalTransformForward(output, input, 1, 10) == DCP_OK);
    CHECK(DCP_BitOutputFlush(output) == DCP_OK);
    size = DCP_BitOutputSize(output);
    data = DCP_BitOutputData(output);
    CHECK(size == 4);
    CHECK(DCP_OctahedralNormalPack(1.0f, 0.0f, 0.0f, 10, &packed) == DCP_OK);
    CHECK(data != DCP_NULL && gfxGetU32BE(data) == packed);
    copied[0] = data[0];
    copied[1] = data[1];
    copied[2] = data[2];
    copied[3] = data[3];
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_OctahedralNormalUnpack(packed, 10, unpacked) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, copied, 4) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator()) == DCP_OK);
    CHECK(DCP_OctahedralNormalTransformInverse(output, input, 1, 10) == DCP_OK);
    CHECK(DCP_BitOutputFlush(output) == DCP_OK);
    size = DCP_BitOutputSize(output);
    data = DCP_BitOutputData(output);
    CHECK(size == 12);
    for (index = 0; index < 3; index++)
    {
        normal[index] = gfxGetFloatBE(data + index * 4);
        CHECK(gfxCloseF(unpacked[index], normal[index], 1e-6));
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, bytes, 5) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator()) == DCP_OK);
    CHECK(DCP_OctahedralNormalTransformForward(output, input, 1, 10) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_OctahedralNormalTransformForward(DCP_NULL, DCP_NULL, 0, 10) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitInput(&input, bytes, 12) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator()) == DCP_OK);
    CHECK(DCP_OctahedralNormalTransformForward(output, input, 1, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_OctahedralNormalTransformInverse(output, input, 1, 16) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, bytes, 12) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator()) == DCP_OK);
    CHECK(DCP_OctahedralNormalTransformForward(output, input, 0, 10) == DCP_OK);
    CHECK(DCP_BitOutputFlush(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    gfxPutFloatBE(bytes, 0.0f);
    gfxPutFloatBE(bytes + 4, 0.0f);
    gfxPutFloatBE(bytes + 8, 0.0f);
    gfxPutFloatBE(bytes + 12, 1.0f);
    CHECK(DCP_CreateByteArrayBitInput(&input, bytes, 16) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator()) == DCP_OK);
    CHECK(DCP_SmallestThreeQuaternionTransformForward(output, input, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlush(output) == DCP_OK);
    size = DCP_BitOutputSize(output);
    data = DCP_BitOutputData(output);
    CHECK(size == 4);
    CHECK(DCP_SmallestThreeQuaternionPack(0.0f, 0.0f, 0.0f, 1.0f, &packed) == DCP_OK);
    CHECK(data != DCP_NULL && gfxGetU32BE(data) == packed);
    copied[0] = data[0];
    copied[1] = data[1];
    copied[2] = data[2];
    copied[3] = data[3];
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_SmallestThreeQuaternionUnpack(packed, expectedQuaternion) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, copied, 4) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator()) == DCP_OK);
    CHECK(DCP_SmallestThreeQuaternionTransformInverse(output, input, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlush(output) == DCP_OK);
    size = DCP_BitOutputSize(output);
    data = DCP_BitOutputData(output);
    CHECK(size == 16);
    for (index = 0; index < 4; index++)
    {
        quaternion[index] = gfxGetFloatBE(data + index * 4);
        CHECK(gfxCloseF(expectedQuaternion[index], quaternion[index], 1e-6));
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitInput(&input, bytes, 15) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator()) == DCP_OK);
    CHECK(DCP_SmallestThreeQuaternionTransformForward(output, input, 1) ==
          DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_SmallestThreeQuaternionTransformForward(DCP_NULL, DCP_NULL, 0) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testSmallestThree(void)
{
    static const float quaternions[5][4] = {
        {0.0f, 0.0f, 0.0f, 1.0f},
        {0.0f, 0.70710678118654752440f, 0.0f, 0.70710678118654752440f},
        {0.5f, 0.5f, 0.5f, 0.5f},
        {-0.2f, 0.4f, -0.6f, 0.66f},
        {0.0f, 0.0f, 0.0f, -1.0f}};
    dcpU32 packed;
    dcpU32 negatedPacked;
    dcpU32 identityPacked;
    float unpacked[4];
    double length;
    double dot;
    double candidate;
    dcpSize index;
    dcpU32 largest;

    CHECK(DCP_SmallestThreeQuaternionPack(0.0f, 0.0f, 0.0f, 1.0f, &identityPacked) == DCP_OK);
    CHECK(identityPacked ==
          (3U | ((dcpU32)512U << 2) | ((dcpU32)512U << 12) | ((dcpU32)512U << 22)));
    CHECK(DCP_SmallestThreeQuaternionPack(0.0f, 0.0f, 0.0f, -1.0f, &negatedPacked) == DCP_OK);
    CHECK(negatedPacked == identityPacked);
    CHECK(DCP_SmallestThreeQuaternionUnpack(identityPacked, unpacked) == DCP_OK);
    CHECK(gfxCloseF(0.0f, unpacked[0], 2e-3));
    CHECK(gfxCloseF(0.0f, unpacked[1], 2e-3));
    CHECK(gfxCloseF(0.0f, unpacked[2], 2e-3));
    CHECK(gfxCloseF(1.0f, unpacked[3], 2e-3));

    for (index = 0; index < 5; index++)
    {
        length = gfxSqrt((double)quaternions[index][0] * quaternions[index][0] +
                         (double)quaternions[index][1] * quaternions[index][1] +
                         (double)quaternions[index][2] * quaternions[index][2] +
                         (double)quaternions[index][3] * quaternions[index][3]);
        CHECK(DCP_SmallestThreeQuaternionPack(quaternions[index][0], quaternions[index][1],
                                              quaternions[index][2], quaternions[index][3],
                                              &packed) == DCP_OK);
        CHECK(DCP_SmallestThreeQuaternionUnpack(packed, unpacked) == DCP_OK);
        largest = packed & 3U;
        CHECK(unpacked[largest] >= 0.0f);
        dot = ((double)quaternions[index][0] / length) * unpacked[0] +
              ((double)quaternions[index][1] / length) * unpacked[1] +
              ((double)quaternions[index][2] / length) * unpacked[2] +
              ((double)quaternions[index][3] / length) * unpacked[3];
        if (dot < 0.0)
        {
            dot = -dot;
        }
        CHECK(dot > 0.999);
        candidate = gfxSqrt((double)unpacked[0] * unpacked[0] + (double)unpacked[1] * unpacked[1] +
                            (double)unpacked[2] * unpacked[2] + (double)unpacked[3] * unpacked[3]);
        CHECK(gfxClose(1.0, candidate, 1e-3));
    }
    CHECK(DCP_SmallestThreeQuaternionPack(quaternions[1][0], quaternions[1][1], quaternions[1][2],
                                          quaternions[1][3], &packed) == DCP_OK);
    CHECK(DCP_SmallestThreeQuaternionPack(-quaternions[1][0], -quaternions[1][1],
                                          -quaternions[1][2], -quaternions[1][3],
                                          &negatedPacked) == DCP_OK);
    CHECK(packed == negatedPacked);
    CHECK(DCP_SmallestThreeQuaternionPack(0.0f, 0.0f, 0.0f, 0.0f, &packed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SmallestThreeQuaternionPack(0.0f, 0.0f, 0.0f, 1.0f, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SmallestThreeQuaternionUnpack(0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SmallestThreeQuaternionPack(gfxFloatFromBits(0x7FC00000U), 0.0f, 0.0f, 1.0f,
                                          &packed) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SmallestThreeQuaternionPack(0.0f, 0.0f, 0.0f, gfxFloatFromBits(0x7F800000U),
                                          &packed) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testGaussianSplat(void)
{
    static const float positions[4][3] = {
        {3.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {1.0f, 2.0f, 3.0f}, {2.0f, 1.0f, 2.0f}};
    static const float scales[4][3] = {
        {1.0f, 1.0f, 1.0f}, {2.0f, 2.0f, 2.0f}, {3.0f, 3.0f, 3.0f}, {4.0f, 4.0f, 4.0f}};
    static const float harmonicsData[4][3] = {
        {1.0f, 2.0f, 3.0f}, {2.0f, 4.0f, 6.0f}, {3.0f, 6.0f, 9.0f}, {4.0f, 8.0f, 12.0f}};
    static const float opacities[4] = {0.5f, 0.8f, 0.3f, 0.9f};
    DCP_GaussianSplat *splats[4];
    const DCP_GaussianSplat *sortedInput[4];
    const DCP_GaussianSplat *sorted[4];
    DCP_SplatCluster **clusters;
    dcpSize clusterCount;
    dcpSize clusterIndex;
    const DCP_GaussianSplat *parent;
    const DCP_GaussianSplat *child;
    float position[3];
    float scale[3];
    float opacity;
    float harmonics[3];
    float residual[3];
    float reconstructed[6];
    float original[3];
    dcpU32 rotation;
    dcpU32 index;
    dcpU32 axis;
    float dummyHarmonic;
    DCP_GaussianSplat *mismatch[2];
    float mismatchHarmonics0[2];
    float mismatchHarmonics1[3];
    const float dummyPosition[3] = {0.0f, 0.0f, 0.0f};
    const float dummyScale[3] = {1.0f, 1.0f, 1.0f};

    dummyHarmonic = 0.0f;
    for (index = 0; index < 4; index++)
    {
        CHECK(DCP_GaussianSplatCreate(positions[index], scales[index], index + 1, opacities[index],
                                      harmonicsData[index], 3, DCP_NULL, &splats[index]) == DCP_OK);
        sortedInput[index] = splats[index];
    }
    CHECK(DCP_GaussianSplatCreate(positions[0], scales[0], 1, 0.5f, &dummyHarmonic, 0, DCP_NULL,
                                  &mismatch[0]) == DCP_OK);
    CHECK(DCP_GaussianSplatHarmonicCount(mismatch[0]) == 0);
    CHECK(DCP_GaussianSplatGetSphericalHarmonics(mismatch[0], DCP_NULL, 0) == DCP_OK);

    CHECK(DCP_GaussianSplatSortByMorton(sortedInput, 4, sorted, DCP_NULL) == DCP_OK);
    CHECK(sorted[0] == splats[1]);
    CHECK(sorted[1] == splats[0]);
    CHECK(sorted[2] == splats[2]);
    CHECK(sorted[3] == splats[3]);

    CHECK(DCP_GaussianSplatBuildClusters(sortedInput, 4, 2, DCP_NULL, &clusters, &clusterCount) ==
          DCP_OK);
    CHECK(clusterCount == 2);
    CHECK(clusters != DCP_NULL);
    CHECK(DCP_SplatClusterChildCount(clusters[0]) == 2);
    CHECK(DCP_SplatClusterChildCount(clusters[1]) == 2);
    for (clusterIndex = 0; clusterIndex < clusterCount; clusterIndex++)
    {
        CHECK(DCP_SplatClusterGetParent(clusters[clusterIndex], &parent) == DCP_OK);
        CHECK(DCP_SplatClusterReconstructChildPositions(clusters[clusterIndex], reconstructed, 6) ==
              DCP_OK);
        for (index = 0; index < 2; index++)
        {
            CHECK(DCP_SplatClusterGetChild(clusters[clusterIndex], index, &child) == DCP_OK);
            CHECK(DCP_GaussianSplatGetPosition(child, original) == DCP_OK);
            for (axis = 0; axis < 3; axis++)
            {
                CHECK(reconstructed[index * 3 + axis] == original[axis]);
            }
        }
    }
    CHECK(DCP_SplatClusterGetParent(clusters[0], &parent) == DCP_OK);
    CHECK(DCP_GaussianSplatGetPosition(parent, position) == DCP_OK);
    CHECK(gfxCloseF(1.5f, position[0], 1e-6));
    CHECK(gfxCloseF(0.0f, position[1], 1e-6));
    CHECK(gfxCloseF(0.5f, position[2], 1e-6));
    CHECK(DCP_GaussianSplatGetScale(parent, scale) == DCP_OK);
    CHECK(gfxCloseF(1.5f, scale[0], 1e-6));
    CHECK(gfxCloseF(1.5f, scale[1], 1e-6));
    CHECK(gfxCloseF(1.5f, scale[2], 1e-6));
    CHECK(DCP_GaussianSplatGetOpacity(parent, &opacity) == DCP_OK);
    CHECK(gfxCloseF(0.65f, opacity, 1e-6));
    CHECK(DCP_GaussianSplatGetRotation(parent, &rotation) == DCP_OK);
    CHECK(rotation == 2);
    CHECK(DCP_GaussianSplatGetSphericalHarmonics(parent, harmonics, 3) == DCP_OK);
    CHECK(gfxCloseF(1.5f, harmonics[0], 1e-6));
    CHECK(gfxCloseF(3.0f, harmonics[1], 1e-6));
    CHECK(gfxCloseF(4.5f, harmonics[2], 1e-6));
    CHECK(DCP_SplatClusterGetResidual(clusters[0], 0, residual) == DCP_OK);
    CHECK(gfxCloseF(-1.5f, residual[0], 1e-6));
    CHECK(gfxCloseF(0.0f, residual[1], 1e-6));
    CHECK(gfxCloseF(-0.5f, residual[2], 1e-6));

    CHECK(DCP_SplatClusterGetParent(clusters[1], &parent) == DCP_OK);
    CHECK(DCP_GaussianSplatGetPosition(parent, position) == DCP_OK);
    CHECK(gfxCloseF(1.5f, position[0], 1e-6));
    CHECK(gfxCloseF(1.5f, position[1], 1e-6));
    CHECK(gfxCloseF(2.5f, position[2], 1e-6));
    CHECK(DCP_GaussianSplatGetOpacity(parent, &opacity) == DCP_OK);
    CHECK(gfxCloseF(0.6f, opacity, 1e-6));
    CHECK(DCP_GaussianSplatGetRotation(parent, &rotation) == DCP_OK);
    CHECK(rotation == 3);
    CHECK(DCP_GaussianSplatGetSphericalHarmonics(parent, harmonics, 3) == DCP_OK);
    CHECK(gfxCloseF(3.5f, harmonics[0], 1e-6));
    CHECK(gfxCloseF(7.0f, harmonics[1], 1e-6));
    CHECK(gfxCloseF(10.5f, harmonics[2], 1e-6));

    CHECK(DCP_GaussianSplatGetPosition(splats[0], position) == DCP_OK);
    position[0] = 99.0f;
    CHECK(DCP_GaussianSplatGetPosition(splats[0], position) == DCP_OK);
    CHECK(position[0] == 3.0f);
    CHECK(DCP_GaussianSplatGetSphericalHarmonics(splats[0], harmonics, 2) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_GaussianSplatGetSphericalHarmonics(splats[0], harmonics, 3) == DCP_OK);
    CHECK(DCP_SplatClusterGetChild(clusters[0], 2, &child) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SplatClusterGetResidual(clusters[0], 2, residual) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SplatClusterReconstructChildPositions(clusters[0], reconstructed, 5) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_SplatClusterListDestroy(clusters, clusterCount) == DCP_OK);

    CHECK(DCP_GaussianSplatBuildClusters(sortedInput, 4, 3, DCP_NULL, &clusters, &clusterCount) ==
          DCP_OK);
    CHECK(clusterCount == 2);
    CHECK(DCP_SplatClusterChildCount(clusters[0]) == 3);
    CHECK(DCP_SplatClusterChildCount(clusters[1]) == 1);
    CHECK(DCP_SplatClusterListDestroy(clusters, clusterCount) == DCP_OK);

    {
        const DCP_GaussianSplat *empty[1];

        empty[0] = DCP_NULL;
        clusters = (DCP_SplatCluster **)&empty[0];
        clusterCount = 99;
        CHECK(DCP_GaussianSplatBuildClusters(empty, 0, 2, DCP_NULL, &clusters, &clusterCount) ==
              DCP_OK);
        CHECK(clusters == DCP_NULL && clusterCount == 0);
        CHECK(DCP_SplatClusterListDestroy(DCP_NULL, 0) == DCP_OK);
        CHECK(DCP_SplatClusterListDestroy(DCP_NULL, 1) == DCP_ERROR_INVALID_ARGUMENT);
    }

    for (index = 0; index < 2; index++)
    {
        mismatchHarmonics0[index] = 1.0f;
    }
    for (index = 0; index < 3; index++)
    {
        mismatchHarmonics1[index] = 2.0f;
    }
    CHECK(DCP_GaussianSplatCreate(dummyPosition, dummyScale, 0, 0.5f, mismatchHarmonics0, 2,
                                  DCP_NULL, &mismatch[0]) == DCP_OK);
    CHECK(DCP_GaussianSplatCreate(dummyPosition, dummyScale, 0, 0.5f, mismatchHarmonics1, 3,
                                  DCP_NULL, &mismatch[1]) == DCP_OK);
    sortedInput[0] = mismatch[0];
    sortedInput[1] = mismatch[1];
    clusters = (DCP_SplatCluster **)1;
    clusterCount = 7;
    CHECK(DCP_GaussianSplatBuildClusters(sortedInput, 2, 2, DCP_NULL, &clusters, &clusterCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(clusters == DCP_NULL && clusterCount == 0);
    CHECK(DCP_GaussianSplatDestroy(mismatch[0]) == DCP_OK);
    CHECK(DCP_GaussianSplatDestroy(mismatch[1]) == DCP_OK);

    sortedInput[0] = DCP_NULL;
    CHECK(DCP_GaussianSplatSortByMorton(sortedInput, 1, sorted, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GaussianSplatSortByMorton(DCP_NULL, 4, sorted, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GaussianSplatBuildClusters(DCP_NULL, 4, 2, DCP_NULL, &clusters, &clusterCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GaussianSplatBuildClusters(sortedInput, 4, 0, DCP_NULL, &clusters, &clusterCount) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GaussianSplatCreate(DCP_NULL, dummyScale, 0, 0.5f, &dummyHarmonic, 0, DCP_NULL,
                                  &mismatch[0]) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GaussianSplatCreate(dummyPosition, DCP_NULL, 0, 0.5f, &dummyHarmonic, 0, DCP_NULL,
                                  &mismatch[0]) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GaussianSplatCreate(dummyPosition, dummyScale, 0, 0.5f, DCP_NULL, 0, DCP_NULL,
                                  &mismatch[0]) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GaussianSplatDestroy(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    for (index = 0; index < 4; index++)
    {
        CHECK(DCP_GaussianSplatDestroy(splats[index]) == DCP_OK);
    }
}

static void testAtlas(void)
{
    static const float positions[4][3] = {
        {3.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {1.0f, 2.0f, 3.0f}, {2.0f, 1.0f, 2.0f}};
    static const float scales[4][3] = {
        {1.0f, 1.0f, 1.0f}, {2.0f, 2.0f, 2.0f}, {3.0f, 3.0f, 3.0f}, {4.0f, 4.0f, 4.0f}};
    static const float harmonicsData[4][3] = {
        {1.0f, 2.0f, 3.0f}, {2.0f, 4.0f, 6.0f}, {3.0f, 6.0f, 9.0f}, {4.0f, 8.0f, 12.0f}};
    static const float opacities[4] = {0.5f, 0.8f, 0.3f, 0.9f};
    static const float expected[10][4] = {{3.0f, 0.0f, 1.0f, 2.0f}, {0.0f, 0.0f, 2.0f, 1.0f},
                                          {1.0f, 0.0f, 3.0f, 2.0f}, {1.0f, 2.0f, 3.0f, 4.0f},
                                          {1.0f, 2.0f, 3.0f, 4.0f}, {1.0f, 2.0f, 3.0f, 4.0f},
                                          {0.5f, 0.8f, 0.3f, 0.9f}, {1.0f, 2.0f, 3.0f, 4.0f},
                                          {2.0f, 4.0f, 6.0f, 8.0f}, {3.0f, 6.0f, 9.0f, 12.0f}};
    DCP_GaussianSplat *splats[4];
    const DCP_GaussianSplat *splatInput[4];
    DCP_SplatAttributeAtlas *atlas;
    DCP_SplatAttributeAtlas *forward;
    DCP_SplatAttributeAtlas *inverse;
    float plane[4];
    float oddInput[3] = {1.0f, 2.0f, 3.0f};
    float oddPlane[3];
    const float *oddPlanes[1];
    DCP_SplatAttributeAtlas *oddAtlas;
    DCP_SplatAttributeAtlas *oddForward;
    const float *createPlanes[1];
    float createInput[3] = {4.5f, 5.5f, 6.5f};
    DCP_SplatAttributeAtlas *created;
    DCP_SplatAttributeAtlas *emptyAtlas;
    const DCP_GaussianSplat *emptySplats[1];
    dcpSize channel;
    dcpSize index;

    for (index = 0; index < 4; index++)
    {
        CHECK(DCP_GaussianSplatCreate(positions[index], scales[index], index + 1, opacities[index],
                                      harmonicsData[index], 3, DCP_NULL, &splats[index]) == DCP_OK);
        splatInput[index] = splats[index];
    }
    CHECK(DCP_SplatAttributeAtlasFromSplats(splatInput, 4, DCP_NULL, &atlas) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasWidth(atlas) == 2);
    CHECK(DCP_SplatAttributeAtlasHeight(atlas) == 2);
    CHECK(DCP_SplatAttributeAtlasChannels(atlas) == 10);
    for (channel = 0; channel < 10; channel++)
    {
        CHECK(DCP_SplatAttributeAtlasGetPlane(atlas, channel, plane, 4) == DCP_OK);
        for (index = 0; index < 4; index++)
        {
            CHECK(gfxCloseF(expected[channel][index], plane[index], 1e-6));
        }
    }
    CHECK(DCP_SplatAttributeAtlasGetPlane(atlas, 0, plane, 3) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_SplatAttributeAtlasGetPlane(atlas, 10, plane, 4) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SplatAttributeAtlasGetPlane(atlas, 0, DCP_NULL, 4) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SplatAttributeAtlasGetPlane(DCP_NULL, 0, plane, 4) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_SplatAttributeAtlasWaveletForward(atlas, DCP_NULL, &forward) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasGetPlane(forward, 0, plane, 4) == DCP_OK);
    CHECK(gfxCloseF(2.5f, plane[0], 1e-5));
    CHECK(gfxCloseF(0.5f, plane[1], 1e-5));
    CHECK(gfxCloseF(-2.0f, plane[2], 1e-5));
    CHECK(gfxCloseF(0.0f, plane[3], 1e-5));
    CHECK(DCP_SplatAttributeAtlasWaveletInverse(forward, DCP_NULL, &inverse) == DCP_OK);
    for (channel = 0; channel < 10; channel++)
    {
        CHECK(DCP_SplatAttributeAtlasGetPlane(inverse, channel, plane, 4) == DCP_OK);
        for (index = 0; index < 4; index++)
        {
            CHECK(gfxCloseF(expected[channel][index], plane[index], 1e-4));
        }
    }
    CHECK(DCP_SplatAttributeAtlasDestroy(forward) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasDestroy(inverse) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasDestroy(atlas) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasDestroy(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    oddPlanes[0] = oddInput;
    CHECK(DCP_SplatAttributeAtlasCreate(3, 1, 1, oddPlanes, DCP_NULL, &oddAtlas) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasWaveletForward(oddAtlas, DCP_NULL, &oddForward) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasGetPlane(oddForward, 0, oddPlane, 3) == DCP_OK);
    CHECK(oddPlane[0] == 1.0f && oddPlane[1] == 2.0f && oddPlane[2] == 3.0f);
    CHECK(DCP_SplatAttributeAtlasDestroy(oddAtlas) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasDestroy(oddForward) == DCP_OK);

    createInput[0] = 4.5f;
    createInput[1] = 5.5f;
    createInput[2] = 6.5f;
    createPlanes[0] = createInput;
    CHECK(DCP_SplatAttributeAtlasCreate(3, 1, 1, createPlanes, DCP_NULL, &created) == DCP_OK);
    createInput[0] = 99.0f;
    CHECK(DCP_SplatAttributeAtlasGetPlane(created, 0, oddPlane, 3) == DCP_OK);
    CHECK(oddPlane[0] == 4.5f && oddPlane[1] == 5.5f && oddPlane[2] == 6.5f);
    oddPlane[0] = 77.0f;
    CHECK(DCP_SplatAttributeAtlasGetPlane(created, 0, oddPlane, 3) == DCP_OK);
    CHECK(oddPlane[0] == 4.5f);
    CHECK(DCP_SplatAttributeAtlasDestroy(created) == DCP_OK);

    emptySplats[0] = DCP_NULL;
    CHECK(DCP_SplatAttributeAtlasFromSplats(emptySplats, 0, DCP_NULL, &emptyAtlas) == DCP_OK);
    CHECK(DCP_SplatAttributeAtlasWidth(emptyAtlas) == 1);
    CHECK(DCP_SplatAttributeAtlasHeight(emptyAtlas) == 1);
    CHECK(DCP_SplatAttributeAtlasChannels(emptyAtlas) == 10);
    CHECK(DCP_SplatAttributeAtlasGetPlane(emptyAtlas, 9, oddPlane, 1) == DCP_OK);
    CHECK(oddPlane[0] == 0.0f);
    CHECK(DCP_SplatAttributeAtlasDestroy(emptyAtlas) == DCP_OK);

    CHECK(DCP_SplatAttributeAtlasCreate(0, 1, 1, createPlanes, DCP_NULL, &created) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SplatAttributeAtlasCreate(1, 0, 1, createPlanes, DCP_NULL, &created) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SplatAttributeAtlasCreate(1, 1, 0, createPlanes, DCP_NULL, &created) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SplatAttributeAtlasCreate(1, 1, 1, DCP_NULL, DCP_NULL, &created) ==
          DCP_ERROR_INVALID_ARGUMENT);
    createPlanes[0] = DCP_NULL;
    CHECK(DCP_SplatAttributeAtlasCreate(1, 1, 1, createPlanes, DCP_NULL, &created) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SplatAttributeAtlasFromSplats(DCP_NULL, 4, DCP_NULL, &atlas) ==
          DCP_ERROR_INVALID_ARGUMENT);
    splatInput[0] = DCP_NULL;
    CHECK(DCP_SplatAttributeAtlasFromSplats(splatInput, 4, DCP_NULL, &atlas) ==
          DCP_ERROR_INVALID_ARGUMENT);
    splatInput[0] = splats[0];
    for (index = 0; index < 4; index++)
    {
        CHECK(DCP_GaussianSplatDestroy(splats[index]) == DCP_OK);
    }
}

static void testMeshPage(void)
{
    const float globalPositions[12] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                       1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    const dcpI32 globalIndices[6] = {0, 1, 2, 3, 1, 0};
    const dcpI32 duplicateIndices[4] = {2, 0, 2, 1};
    const dcpI32 overflowIndices[3] = {0, 1, 2};
    const dcpI32 negativeIndex[1] = {-1};
    const dcpI32 outOfRangeIndex[1] = {4};
    DCP_MeshletClusterPage *page;
    dcpI32 pageId;
    dcpI32 maxVertices;
    dcpI32 localIndices[6];
    dcpI32 predictors[6];
    float positions[12];
    float position[3];
    dcpI32 dummyIndex;
    float dummyPosition;
    dcpSize index;
    dcpU32 axis;

    CHECK(DCP_MeshletClusterPageBuild(7, 4, globalIndices, 6, globalPositions, 12, DCP_NULL,
                                      &page) == DCP_OK);
    CHECK(DCP_MeshletClusterPageGetPageId(page, &pageId) == DCP_OK && pageId == 7);
    CHECK(DCP_MeshletClusterPageGetMaxVertices(page, &maxVertices) == DCP_OK && maxVertices == 4);
    CHECK(DCP_MeshletClusterPageVertexCount(page) == 4);
    CHECK(DCP_MeshletClusterPageIndexCount(page) == 6);
    CHECK(DCP_MeshletClusterPageGetLocalIndices(page, localIndices, 5) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_MeshletClusterPageGetLocalIndices(page, localIndices, 6) == DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(localIndices[index] == globalIndices[index]);
    }
    CHECK(DCP_MeshletClusterPageGetPredictors(page, predictors, 6) == DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(predictors[index] == localIndices[index]);
    }
    CHECK(DCP_MeshletClusterPageGetLocalPositions(page, positions, 11) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_MeshletClusterPageGetLocalPositions(page, positions, 12) == DCP_OK);
    for (index = 0; index < 12; index++)
    {
        CHECK(gfxCloseF(globalPositions[index], positions[index], 1e-6));
    }
    CHECK(DCP_MeshletClusterPageGetPosition(page, 2, position) == DCP_OK);
    CHECK(gfxCloseF(1.0f, position[0], 1e-6));
    CHECK(gfxCloseF(1.0f, position[1], 1e-6));
    CHECK(gfxCloseF(0.0f, position[2], 1e-6));
    CHECK(DCP_MeshletClusterPageGetPosition(page, 4, position) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageGetLocalIndices(page, DCP_NULL, 6) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageGetLocalPositions(page, DCP_NULL, 12) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageGetPredictors(page, DCP_NULL, 6) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageGetPageId(DCP_NULL, &pageId) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageDestroy(page) == DCP_OK);
    CHECK(DCP_MeshletClusterPageDestroy(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_MeshletClusterPageBuild(0, 3, duplicateIndices, 4, globalPositions, 12, DCP_NULL,
                                      &page) == DCP_OK);
    CHECK(DCP_MeshletClusterPageVertexCount(page) == 3);
    CHECK(DCP_MeshletClusterPageGetLocalIndices(page, localIndices, 4) == DCP_OK);
    CHECK(localIndices[0] == 0 && localIndices[1] == 1 && localIndices[2] == 0 &&
          localIndices[3] == 2);
    CHECK(DCP_MeshletClusterPageGetPredictors(page, predictors, 4) == DCP_OK);
    CHECK(predictors[0] == 0 && predictors[1] == 1 && predictors[2] == 0 && predictors[3] == 2);
    CHECK(DCP_MeshletClusterPageGetLocalPositions(page, positions, 9) == DCP_OK);
    for (axis = 0; axis < 3; axis++)
    {
        CHECK(gfxCloseF(globalPositions[(2 * 3) + (dcpSize)axis], positions[axis], 1e-6));
        CHECK(gfxCloseF(globalPositions[(0 * 3) + (dcpSize)axis], positions[3 + axis], 1e-6));
        CHECK(gfxCloseF(globalPositions[(1 * 3) + (dcpSize)axis], positions[6 + axis], 1e-6));
    }
    CHECK(DCP_MeshletClusterPageDestroy(page) == DCP_OK);

    CHECK(DCP_MeshletClusterPageBuild(0, 2, overflowIndices, 3, globalPositions, 12, DCP_NULL,
                                      &page) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(page == DCP_NULL);
    CHECK(DCP_MeshletClusterPageBuild(0, 4, negativeIndex, 1, globalPositions, 12, DCP_NULL,
                                      &page) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageBuild(0, 4, outOfRangeIndex, 1, globalPositions, 12, DCP_NULL,
                                      &page) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageBuild(0, 4, globalIndices, 6, globalPositions, 11, DCP_NULL,
                                      &page) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageBuild(-1, 4, globalIndices, 6, globalPositions, 12, DCP_NULL,
                                      &page) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageBuild(0, 0, globalIndices, 6, globalPositions, 12, DCP_NULL,
                                      &page) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageBuild(0, 4, DCP_NULL, 6, globalPositions, 12, DCP_NULL, &page) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageBuild(0, 4, globalIndices, 6, DCP_NULL, 12, DCP_NULL, &page) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageBuild(0, 4, globalIndices, 6, globalPositions, 12, DCP_NULL,
                                      DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    dummyIndex = 0;
    dummyPosition = 0.0f;
    CHECK(DCP_MeshletClusterPageBuild(5, 2, &dummyIndex, 0, &dummyPosition, 0, DCP_NULL, &page) ==
          DCP_OK);
    CHECK(DCP_MeshletClusterPageVertexCount(page) == 0);
    CHECK(DCP_MeshletClusterPageIndexCount(page) == 0);
    CHECK(DCP_MeshletClusterPageGetLocalIndices(page, &dummyIndex, 0) == DCP_OK);
    CHECK(DCP_MeshletClusterPageGetLocalPositions(page, &dummyPosition, 0) == DCP_OK);
    CHECK(DCP_MeshletClusterPageGetPredictors(page, &dummyIndex, 0) == DCP_OK);
    CHECK(DCP_MeshletClusterPageGetPosition(page, 0, position) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MeshletClusterPageDestroy(page) == DCP_OK);

    {
        float mutablePositions[12];
        dcpI32 oneIndex[1];

        oneIndex[0] = 0;
        for (index = 0; index < 12; index++)
        {
            mutablePositions[index] = globalPositions[index];
        }
        CHECK(DCP_MeshletClusterPageBuild(0, 1, oneIndex, 1, mutablePositions, 12, DCP_NULL,
                                          &page) == DCP_OK);
        mutablePositions[0] = 99.0f;
        CHECK(DCP_MeshletClusterPageGetPosition(page, 0, position) == DCP_OK);
        CHECK(position[0] == 0.0f);
        CHECK(DCP_MeshletClusterPageDestroy(page) == DCP_OK);
    }
}

static void testTextureBlock(void)
{
    dcpU8 selectors[16];
    dcpU8 retrieved[16];
    dcpU8 payload[9];
    dcpU8 payload2[9];
    DCP_TextureBlock *block;
    DCP_TextureBlock *restored;
    dcpU32 endpoint0;
    dcpU32 endpoint1;
    dcpU8 index;

    for (index = 0; index < 16; index++)
    {
        selectors[index] = (dcpU8)(index % 4);
    }
    CHECK(DCP_TextureBlockCreate(0x1234U, 0xABCDU, selectors, 16, DCP_NULL, &block) == DCP_OK);
    CHECK(DCP_TextureBlockEndpoint0(block, &endpoint0) == DCP_OK && endpoint0 == 0x1234U);
    CHECK(DCP_TextureBlockEndpoint1(block, &endpoint1) == DCP_OK && endpoint1 == 0xABCDU);
    CHECK(DCP_TextureBlockGetSelectors(block, retrieved, 15) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_TextureBlockGetSelectors(block, retrieved, 16) == DCP_OK);
    for (index = 0; index < 16; index++)
    {
        CHECK(retrieved[index] == selectors[index]);
    }
    selectors[0] = 3;
    CHECK(DCP_TextureBlockGetSelectors(block, retrieved, 16) == DCP_OK);
    CHECK(retrieved[0] == 0);
    CHECK(DCP_TextureBlockTranscode(block, DCP_TEXTURE_BLOCK_BC7, payload) == DCP_OK);
    CHECK(payload[0] == 1);
    CHECK(payload[1] == 0x12 && payload[2] == 0x34);
    CHECK(payload[3] == 0xAB && payload[4] == 0xCD);
    CHECK(DCP_TextureBlockFromTranscoded(payload, 9, DCP_NULL, &restored) == DCP_OK);
    CHECK(DCP_TextureBlockEndpoint0(restored, &endpoint0) == DCP_OK && endpoint0 == 0x1234U);
    CHECK(DCP_TextureBlockEndpoint1(restored, &endpoint1) == DCP_OK && endpoint1 == 0xABCDU);
    CHECK(DCP_TextureBlockGetSelectors(restored, retrieved, 16) == DCP_OK);
    for (index = 0; index < 16; index++)
    {
        CHECK(retrieved[index] == (dcpU8)(index % 4));
    }
    CHECK(DCP_TextureBlockTranscode(restored, DCP_TEXTURE_BLOCK_BC7, payload2) == DCP_OK);
    CHECK(memcmp(payload, payload2, 9) == 0);
    CHECK(DCP_TextureBlockDestroy(restored) == DCP_OK);
    CHECK(DCP_TextureBlockTranscode(block, DCP_TEXTURE_BLOCK_ASTC, payload) == DCP_OK);
    CHECK(payload[0] == 2);
    CHECK(DCP_TextureBlockTranscode(block, DCP_TEXTURE_BLOCK_ETC2, payload) == DCP_OK);
    CHECK(payload[0] == 3);
    CHECK(DCP_TextureBlockDestroy(block) == DCP_OK);
    CHECK(DCP_TextureBlockDestroy(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    for (index = 0; index < 16; index++)
    {
        selectors[index] = 3;
    }
    CHECK(DCP_TextureBlockCreate(0x0000U, 0xFFFFU, selectors, 16, DCP_NULL, &block) == DCP_OK);
    CHECK(DCP_TextureBlockTranscode(block, DCP_TEXTURE_BLOCK_BC7, payload) == DCP_OK);
    CHECK(payload[5] == 0xFF && payload[6] == 0xFF && payload[7] == 0xFF && payload[8] == 0xFF);
    CHECK(DCP_TextureBlockDestroy(block) == DCP_OK);

    selectors[0] = 0;
    CHECK(DCP_TextureBlockCreate(0x10000U, 0, selectors, 16, DCP_NULL, &block) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockCreate(0, 0x10000U, selectors, 16, DCP_NULL, &block) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockCreate(0, 0, selectors, 15, DCP_NULL, &block) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockCreate(0, 0, DCP_NULL, 16, DCP_NULL, &block) ==
          DCP_ERROR_INVALID_ARGUMENT);
    selectors[3] = 4;
    CHECK(DCP_TextureBlockCreate(0, 0, selectors, 16, DCP_NULL, &block) ==
          DCP_ERROR_INVALID_ARGUMENT);
    selectors[3] = 3;
    CHECK(DCP_TextureBlockFromTranscoded(DCP_NULL, 9, DCP_NULL, &restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockFromTranscoded(payload, 8, DCP_NULL, &restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockFromTranscoded(payload, 10, DCP_NULL, &restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    payload[0] = 0;
    CHECK(DCP_TextureBlockFromTranscoded(payload, 9, DCP_NULL, &restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    payload[0] = 4;
    CHECK(DCP_TextureBlockFromTranscoded(payload, 9, DCP_NULL, &restored) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockTranscode(DCP_NULL, DCP_TEXTURE_BLOCK_BC7, payload) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockTranscode(block, (DCP_TextureBlockFormat)0, payload) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockGetSelectors(DCP_NULL, retrieved, 16) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_TextureBlockEndpoint0(DCP_NULL, &endpoint0) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testMipAndXor(void)
{
    const dcpU8 parentMip[5] = {0, 1, 2, 3, 255};
    const dcpU8 childMip[5] = {255, 1, 2, 0, 85};
    const dcpU8 expectedMipDelta[5] = {255, 0, 0, 3, 170};
    dcpU8 delta[5];
    dcpU8 output[5];
    const dcpU8 base[4] = {0x10, 0x20, 0x00, 0xFF};
    const dcpU8 current[4] = {0x10, 0x30, 0x01, 0x0F};
    const dcpU8 expectedXorDelta[4] = {0x00, 0x10, 0x01, 0xF0};
    dcpU8 xorDelta[4];
    dcpU8 xorOutput[4];
    dcpU8 parentAlias[5];
    dcpU8 baseAlias[4];
    dcpU8 dummy;
    dcpU32 value;
    dcpSize index;

    CHECK(DCP_VirtualTextureMipDeltaCompute(parentMip, childMip, 5, delta) == DCP_OK);
    for (index = 0; index < 5; index++)
    {
        CHECK(delta[index] == expectedMipDelta[index]);
    }
    CHECK(DCP_VirtualTextureMipDeltaApply(parentMip, delta, 5, output) == DCP_OK);
    CHECK(memcmp(output, childMip, 5) == 0);
    CHECK(DCP_VirtualTextureMipDeltaApply(childMip, delta, 5, output) == DCP_OK);
    CHECK(memcmp(output, parentMip, 5) == 0);
    for (index = 0; index < 5; index++)
    {
        parentAlias[index] = parentMip[index];
    }
    CHECK(DCP_VirtualTextureMipDeltaApply(parentAlias, delta, 5, parentAlias) == DCP_OK);
    CHECK(memcmp(parentAlias, childMip, 5) == 0);
    CHECK(DCP_VirtualTextureMipDeltaCompute(&dummy, &dummy, 0, &dummy) == DCP_OK);
    CHECK(DCP_VirtualTextureMipDeltaCompute(DCP_NULL, childMip, 5, delta) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_VirtualTextureMipDeltaCompute(parentMip, DCP_NULL, 5, delta) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_VirtualTextureMipDeltaCompute(parentMip, childMip, 5, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_VirtualTextureMipDeltaApply(DCP_NULL, delta, 5, output) ==
          DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_XorRollbackDeltaCompute(base, current, 4, xorDelta) == DCP_OK);
    for (index = 0; index < 4; index++)
    {
        CHECK(xorDelta[index] == expectedXorDelta[index]);
    }
    CHECK(DCP_XorRollbackDeltaApply(base, xorDelta, 4, xorOutput) == DCP_OK);
    CHECK(memcmp(xorOutput, current, 4) == 0);
    CHECK(DCP_XorRollbackDeltaApply(current, xorDelta, 4, xorOutput) == DCP_OK);
    CHECK(memcmp(xorOutput, base, 4) == 0);
    for (index = 0; index < 4; index++)
    {
        baseAlias[index] = base[index];
        xorOutput[index] = base[index];
    }
    CHECK(DCP_XorRollbackDeltaApply(base, xorDelta, 4, xorOutput) == DCP_OK);
    CHECK(memcmp(xorOutput, current, 4) == 0);
    CHECK(DCP_XorRollbackDeltaCompute(base, current, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorRollbackDeltaCompute(base, current, 0, xorDelta) == DCP_OK);
    CHECK(DCP_XorRollbackDeltaCompute(DCP_NULL, current, 4, xorDelta) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorRollbackDeltaCompute(base, DCP_NULL, 4, xorDelta) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorRollbackDeltaCompute(base, current, 4, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorRollbackDeltaApply(base, DCP_NULL, 4, xorOutput) == DCP_ERROR_INVALID_ARGUMENT);
    for (value = 0; value < 256; value++)
    {
        dcpU8 aByte;
        dcpU8 bByte;
        dcpU8 dByte;
        dcpU8 rByte;

        aByte = (dcpU8)value;
        bByte = (dcpU8)((value * 37U + 11U) & 0xFFU);
        CHECK(DCP_XorRollbackDeltaCompute(&aByte, &bByte, 1, &dByte) == DCP_OK);
        CHECK(DCP_XorRollbackDeltaApply(&aByte, &dByte, 1, &rByte) == DCP_OK);
        CHECK(rByte == bByte);
    }
    (void)baseAlias;
}

static void testPsd(void)
{
    float identity[16];
    float matrixA[16];
    float badMatrix[16];
    const float *matrices[2];
    float weights[2];
    float blended[16];
    float result[16];
    float transformed[3];
    float translation[16];
    float perspective[16];
    float zero[16];
    dcpU32 row;
    dcpU32 column;
    dcpU32 index;

    CHECK(DCP_PoseSpaceDeformationIdentity(identity) == DCP_OK);
    index = 0;
    for (row = 0; row < 4; row++)
    {
        for (column = 0; column < 4; column++)
        {
            CHECK(identity[index] == (row == column ? 1.0f : 0.0f));
            index++;
        }
    }
    CHECK(DCP_PoseSpaceDeformationIdentity(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    for (index = 0; index < 16; index++)
    {
        matrixA[index] = identity[index];
    }
    matrixA[0] = 3.0f;
    matrixA[5] = 5.0f;
    matrixA[10] = 7.0f;
    matrixA[15] = 9.0f;
    matrices[0] = identity;
    matrices[1] = matrixA;
    weights[0] = 1.0f;
    weights[1] = 3.0f;
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 2, blended) == DCP_OK);
    for (index = 0; index < 16; index++)
    {
        CHECK(gfxCloseF(identity[index] * 0.25f + matrixA[index] * 0.75f, blended[index], 1e-6));
    }
    weights[0] = 0.0f;
    weights[1] = 2.0f;
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 2, blended) == DCP_OK);
    for (index = 0; index < 16; index++)
    {
        CHECK(gfxCloseF(matrixA[index], blended[index], 1e-6));
    }
    badMatrix[0] = matrixA[0];
    for (index = 1; index < 16; index++)
    {
        badMatrix[index] = matrixA[index];
    }
    badMatrix[5] = gfxFloatFromBits(0x7FC00000U);
    matrices[1] = badMatrix;
    weights[0] = 1.0f;
    weights[1] = 1.0f;
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 2, blended) ==
          DCP_ERROR_INVALID_ARGUMENT);
    matrices[1] = matrixA;
    weights[0] = 0.0f;
    weights[1] = 0.0f;
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 2, blended) ==
          DCP_ERROR_INVALID_ARGUMENT);
    weights[0] = -1.0f;
    weights[1] = 2.0f;
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 2, blended) ==
          DCP_ERROR_INVALID_ARGUMENT);
    weights[0] = gfxFloatFromBits(0x7F800000U);
    weights[1] = 2.0f;
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 2, blended) ==
          DCP_ERROR_INVALID_ARGUMENT);
    weights[0] = 1.0f;
    weights[1] = 1.0f;
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(DCP_NULL, weights, 2, blended) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, DCP_NULL, 2, blended) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 0, blended) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 2, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    matrices[0] = DCP_NULL;
    CHECK(DCP_PoseSpaceDeformationBlendMatrices(matrices, weights, 2, blended) ==
          DCP_ERROR_INVALID_ARGUMENT);
    matrices[0] = identity;

    CHECK(DCP_PoseSpaceDeformationTransformPoint(identity, 1.0f, 2.0f, 3.0f, transformed) ==
          DCP_OK);
    CHECK(gfxCloseF(1.0f, transformed[0], 1e-6));
    CHECK(gfxCloseF(2.0f, transformed[1], 1e-6));
    CHECK(gfxCloseF(3.0f, transformed[2], 1e-6));
    for (index = 0; index < 16; index++)
    {
        translation[index] = identity[index];
        perspective[index] = identity[index];
        zero[index] = 0.0f;
    }
    translation[3] = 10.0f;
    translation[7] = 20.0f;
    translation[11] = 30.0f;
    CHECK(DCP_PoseSpaceDeformationTransformPoint(translation, 1.0f, 2.0f, 3.0f, transformed) ==
          DCP_OK);
    CHECK(gfxCloseF(11.0f, transformed[0], 1e-6));
    CHECK(gfxCloseF(22.0f, transformed[1], 1e-6));
    CHECK(gfxCloseF(33.0f, transformed[2], 1e-6));
    perspective[15] = 2.0f;
    CHECK(DCP_PoseSpaceDeformationTransformPoint(perspective, 2.0f, 4.0f, 6.0f, transformed) ==
          DCP_OK);
    CHECK(gfxCloseF(1.0f, transformed[0], 1e-6));
    CHECK(gfxCloseF(2.0f, transformed[1], 1e-6));
    CHECK(gfxCloseF(3.0f, transformed[2], 1e-6));
    CHECK(DCP_PoseSpaceDeformationTransformPoint(zero, 1.0f, 2.0f, 3.0f, transformed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PoseSpaceDeformationTransformPoint(DCP_NULL, 1.0f, 2.0f, 3.0f, transformed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_PoseSpaceDeformationTransformPoint(identity, 1.0f, 2.0f, 3.0f, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    (void)result;
}

static void testQuaternionSpline(void)
{
    const float identity[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    const float rotation[4] = {0.0f, 0.70710678118654752440f, 0.0f, 0.70710678118654752440f};
    const float negated[4] = {0.0f, -0.70710678118654752440f, 0.0f, -0.70710678118654752440f};
    const float smallRotation[4] = {0.0f, 0.001f, 0.0f, 1.0f};
    const float unnormalizedStart[4] = {0.0f, 0.0f, 0.0f, 2.0f};
    float result[4];
    float halfway[4];
    double norm;
    double dot;

    CHECK(DCP_QuaternionSplineSlerp(identity, rotation, 0.0, result) == DCP_OK);
    CHECK(gfxCloseF(0.0f, result[0], 1e-5));
    CHECK(gfxCloseF(0.0f, result[1], 1e-5));
    CHECK(gfxCloseF(0.0f, result[2], 1e-5));
    CHECK(gfxCloseF(1.0f, result[3], 1e-5));
    CHECK(DCP_QuaternionSplineSlerp(identity, rotation, 1.0, result) == DCP_OK);
    CHECK(gfxCloseF(0.0f, result[0], 1e-5));
    CHECK(gfxCloseF(rotation[1], result[1], 1e-5));
    CHECK(gfxCloseF(0.0f, result[2], 1e-5));
    CHECK(gfxCloseF(rotation[3], result[3], 1e-5));
    CHECK(DCP_QuaternionSplineSlerp(identity, rotation, 0.5, halfway) == DCP_OK);
    norm = gfxSqrt((double)halfway[0] * halfway[0] + (double)halfway[1] * halfway[1] +
                   (double)halfway[2] * halfway[2] + (double)halfway[3] * halfway[3]);
    CHECK(gfxClose(1.0, norm, 1e-5));
    CHECK(halfway[1] > 0.0f && halfway[3] > 0.0f);
    CHECK(gfxCloseF(0.38268343236508977173f, halfway[1], 1e-5));
    CHECK(gfxCloseF(0.92387953251128675613f, halfway[3], 1e-5));
    CHECK(DCP_QuaternionSplineSlerp(identity, negated, 0.5, result) == DCP_OK);
    CHECK(gfxCloseF(halfway[1], result[1], 1e-5));
    CHECK(gfxCloseF(halfway[3], result[3], 1e-5));
    CHECK(DCP_QuaternionSplineSlerp(unnormalizedStart, rotation, 0.0, result) == DCP_OK);
    CHECK(gfxCloseF(1.0f, result[3], 1e-6));
    CHECK(DCP_QuaternionSplineSlerp(identity, rotation, 0.25, result) == DCP_OK);
    norm = gfxSqrt((double)result[0] * result[0] + (double)result[1] * result[1] +
                   (double)result[2] * result[2] + (double)result[3] * result[3]);
    CHECK(gfxClose(1.0, norm, 1e-5));
    CHECK(DCP_QuaternionSplineSlerp(identity, smallRotation, 0.5, result) == DCP_OK);
    norm = gfxSqrt((double)result[0] * result[0] + (double)result[1] * result[1] +
                   (double)result[2] * result[2] + (double)result[3] * result[3]);
    CHECK(gfxClose(1.0, norm, 1e-6));
    CHECK(gfxCloseF(0.0005f, result[1], 1e-5));
    CHECK(gfxCloseF(0.999999875f, result[3], 1e-5));
    dot = result[3];
    CHECK(dot > 0.999);

    CHECK(DCP_QuaternionSplineSlerp(DCP_NULL, rotation, 0.5, result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_QuaternionSplineSlerp(identity, DCP_NULL, 0.5, result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_QuaternionSplineSlerp(identity, rotation, 0.5, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_QuaternionSplineSlerp(identity, rotation, -0.1, result) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_QuaternionSplineSlerp(identity, rotation, 1.1, result) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_QuaternionSplineSlerp(identity, rotation, gfxDoubleFromBits(((dcpU64)0x7FF8U) << 48),
                                    result) == DCP_ERROR_INVALID_ARGUMENT);
    {
        const float zeroQuaternion[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        float badQuaternion[4] = {0.0f, 0.0f, 0.0f, 1.0f};

        CHECK(DCP_QuaternionSplineSlerp(zeroQuaternion, rotation, 0.5, result) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_QuaternionSplineSlerp(identity, zeroQuaternion, 0.5, result) ==
              DCP_ERROR_INVALID_ARGUMENT);
        badQuaternion[2] = gfxFloatFromBits(0x7FC00000U);
        CHECK(DCP_QuaternionSplineSlerp(badQuaternion, badQuaternion, 0.5, result) ==
              DCP_ERROR_INVALID_ARGUMENT);
        badQuaternion[2] = 0.0f;
        CHECK(DCP_QuaternionSplineSlerp(badQuaternion, identity, 0.5, result) == DCP_OK);
    }
}

static void testBlendshape(void)
{
    const dcpI32 groupA[3] = {0, 1, 2};
    const dcpI32 groupB[2] = {3, 4};
    const dcpI32 groupC[2] = {30, 0};
    const dcpI32 groupOrder[3] = {2, 1, 0};
    const dcpI32 groupDuplicate[2] = {1, 1};
    const dcpI32 groupEmpty[1] = {0};
    const dcpI32 groupHigh[1] = {31};
    const dcpI32 groupNegative[1] = {-1};
    const dcpI32 *groups[3];
    const dcpI32 *orderGroups[1];
    const dcpI32 *duplicateGroups[1];
    const dcpI32 *emptyGroups[1];
    const dcpI32 *highGroups[1];
    const dcpI32 *negativeGroups[1];
    const dcpI32 *zeroGroups[1];
    dcpSize lengths[3];
    dcpSize oneLength[1];
    dcpSize zeroLength[1];
    dcpBool valid;
    dcpI32 enforced;
    dcpI32 combined;
    dcpI32 bit30;

    groups[0] = groupA;
    groups[1] = groupB;
    groups[2] = groupC;
    lengths[0] = 3;
    lengths[1] = 2;
    lengths[2] = 2;
    bit30 = (dcpI32)((dcpU32)1 << 30);

    CHECK(DCP_BlendshapeMaskIsValid(0, groups, lengths, 3, &valid) == DCP_OK && valid);
    CHECK(DCP_BlendshapeMaskIsValid(1 | 8, groups, lengths, 3, &valid) == DCP_OK && valid);
    CHECK(DCP_BlendshapeMaskIsValid(1 | 2, groups, lengths, 3, &valid) == DCP_OK && !valid);
    CHECK(DCP_BlendshapeMaskIsValid(8 | 16, groups, lengths, 3, &valid) == DCP_OK && !valid);
    CHECK(DCP_BlendshapeMaskIsValid(1 | 8 | 16, groups, lengths, 3, &valid) == DCP_OK && !valid);
    CHECK(DCP_BlendshapeMaskIsValid(bit30, groups, lengths, 3, &valid) == DCP_OK && valid);
    CHECK(DCP_BlendshapeMaskIsValid(bit30 | 1, groups, lengths, 3, &valid) == DCP_OK && !valid);
    CHECK(DCP_BlendshapeMaskEnforce(1 | 2 | 4, groups, lengths, 3, &enforced) == DCP_OK);
    CHECK(enforced == 1);
    CHECK(DCP_BlendshapeMaskEnforce(bit30 | 1 | 8, groups, lengths, 3, &enforced) == DCP_OK);
    CHECK(enforced == (bit30 | 8));
    CHECK(DCP_BlendshapeMaskEnforce(0, groups, lengths, 3, &enforced) == DCP_OK);
    CHECK(enforced == 0);
    CHECK(DCP_BlendshapeMaskCombine(1, bit30, groups, lengths, 3, &combined) == DCP_OK);
    CHECK(combined == bit30);

    orderGroups[0] = groupOrder;
    oneLength[0] = 3;
    CHECK(DCP_BlendshapeMaskEnforce(1 | 2 | 4, orderGroups, oneLength, 1, &enforced) == DCP_OK);
    CHECK(enforced == 4);
    CHECK(DCP_BlendshapeMaskIsValid(1 | 4, orderGroups, oneLength, 1, &valid) == DCP_OK && !valid);
    CHECK(DCP_BlendshapeMaskEnforce(1 | 2 | 4, orderGroups, oneLength, 1, &enforced) == DCP_OK);

    duplicateGroups[0] = groupDuplicate;
    oneLength[0] = 2;
    CHECK(DCP_BlendshapeMaskIsValid(0, duplicateGroups, oneLength, 1, &valid) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BlendshapeMaskEnforce(0, duplicateGroups, oneLength, 1, &enforced) ==
          DCP_ERROR_INVALID_ARGUMENT);
    emptyGroups[0] = groupEmpty;
    zeroLength[0] = 0;
    CHECK(DCP_BlendshapeMaskIsValid(0, emptyGroups, zeroLength, 1, &valid) ==
          DCP_ERROR_INVALID_ARGUMENT);
    zeroLength[0] = 1;
    CHECK(DCP_BlendshapeMaskIsValid(0, DCP_NULL, zeroLength, 1, &valid) ==
          DCP_ERROR_INVALID_ARGUMENT);
    oneLength[0] = 1;
    CHECK(DCP_BlendshapeMaskIsValid(0, emptyGroups, DCP_NULL, 1, &valid) ==
          DCP_ERROR_INVALID_ARGUMENT);
    highGroups[0] = groupHigh;
    CHECK(DCP_BlendshapeMaskIsValid(0, highGroups, oneLength, 1, &valid) ==
          DCP_ERROR_INVALID_ARGUMENT);
    negativeGroups[0] = groupNegative;
    CHECK(DCP_BlendshapeMaskIsValid(0, negativeGroups, oneLength, 1, &valid) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BlendshapeMaskIsValid(-1, groups, lengths, 3, &valid) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BlendshapeMaskIsValid(0, groups, lengths, 3, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BlendshapeMaskEnforce(0, groups, lengths, 3, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BlendshapeMaskCombine(-1, 0, groups, lengths, 3, &combined) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BlendshapeMaskCombine(0, -1, groups, lengths, 3, &combined) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BlendshapeMaskCombine(0, 0, groups, lengths, 3, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    zeroGroups[0] = DCP_NULL;
    CHECK(DCP_BlendshapeMaskIsValid(5, zeroGroups, &zeroLength[0], 0, &valid) == DCP_OK && valid);
    CHECK(DCP_BlendshapeMaskEnforce(5, zeroGroups, &zeroLength[0], 0, &enforced) == DCP_OK &&
          enforced == 5);
}

static void testMotionMatching(void)
{
    float row0[2] = {0.0f, 0.0f};
    float row1[2] = {1.0f, 0.0f};
    float row2[2] = {0.0f, 2.0f};
    const float *features[3];
    const float query[2] = {0.0f, 1.0f};
    const float query2[2] = {1.0f, -1.0f};
    const float queryExact[2] = {0.0f, 2.0f};
    const float queryBadLength[1] = {0.0f};
    const float queryNonFinite[2] = {0.0f, 0.0f};
    DCP_MotionMatchingIndex *index;
    dcpSize bestIndex;
    double bestDistance;

    features[0] = row0;
    features[1] = row1;
    features[2] = row2;
    CHECK(DCP_MotionMatchingIndexCreate(features, 3, 2, DCP_NULL, &index) == DCP_OK);
    CHECK(DCP_MotionMatchingIndexSize(index) == 3);
    CHECK(DCP_MotionMatchingIndexDimensions(index) == 2);
    CHECK(DCP_MotionMatchingIndexFindNearest(index, query, 2, &bestIndex, &bestDistance) == DCP_OK);
    CHECK(bestIndex == 0);
    CHECK(gfxClose(1.0, bestDistance, 1e-9));
    CHECK(DCP_MotionMatchingIndexFindNearest(index, query2, 2, &bestIndex, &bestDistance) ==
          DCP_OK);
    CHECK(bestIndex == 1);
    CHECK(gfxClose(1.0, bestDistance, 1e-9));
    CHECK(DCP_MotionMatchingIndexFindNearest(index, queryExact, 2, &bestIndex, &bestDistance) ==
          DCP_OK);
    CHECK(bestIndex == 2);
    CHECK(gfxClose(0.0, bestDistance, 1e-9));
    row1[0] = 100.0f;
    CHECK(DCP_MotionMatchingIndexFindNearest(index, query2, 2, &bestIndex, &bestDistance) ==
          DCP_OK);
    CHECK(bestIndex == 1);
    CHECK(gfxClose(1.0, bestDistance, 1e-9));

    CHECK(DCP_MotionMatchingIndexFindNearest(index, queryBadLength, 1, &bestIndex, &bestDistance) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MotionMatchingIndexFindNearest(index, query, 2, DCP_NULL, &bestDistance) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MotionMatchingIndexFindNearest(index, query, 2, &bestIndex, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MotionMatchingIndexFindNearest(DCP_NULL, query, 2, &bestIndex, &bestDistance) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MotionMatchingIndexFindNearest(index, DCP_NULL, 2, &bestIndex, &bestDistance) ==
          DCP_ERROR_INVALID_ARGUMENT);
    {
        float badQuery[2];
        badQuery[0] = 0.0f;
        badQuery[1] = gfxFloatFromBits(0x7FC00000U);
        CHECK(DCP_MotionMatchingIndexFindNearest(index, badQuery, 2, &bestIndex, &bestDistance) ==
              DCP_ERROR_INVALID_ARGUMENT);
    }
    CHECK(DCP_MotionMatchingIndexDestroy(index) == DCP_OK);
    CHECK(DCP_MotionMatchingIndexDestroy(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MotionMatchingIndexSize(DCP_NULL) == 0);
    CHECK(DCP_MotionMatchingIndexDimensions(DCP_NULL) == 0);

    {
        float badRow[2];
        const float *badFeatures[1];

        badRow[0] = 0.0f;
        badRow[1] = gfxFloatFromBits(0x7F800000U);
        badFeatures[0] = badRow;
        CHECK(DCP_MotionMatchingIndexCreate(badFeatures, 1, 2, DCP_NULL, &index) ==
              DCP_ERROR_INVALID_ARGUMENT);
        badFeatures[0] = DCP_NULL;
        CHECK(DCP_MotionMatchingIndexCreate(badFeatures, 1, 2, DCP_NULL, &index) ==
              DCP_ERROR_INVALID_ARGUMENT);
        badFeatures[0] = row0;
        CHECK(DCP_MotionMatchingIndexCreate(badFeatures, 0, 2, DCP_NULL, &index) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_MotionMatchingIndexCreate(badFeatures, 1, 0, DCP_NULL, &index) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_MotionMatchingIndexCreate(DCP_NULL, 1, 2, DCP_NULL, &index) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_MotionMatchingIndexCreate(badFeatures, 1, 2, DCP_NULL, DCP_NULL) ==
              DCP_ERROR_INVALID_ARGUMENT);
    }
    (void)queryNonFinite;
    (void)row2;
}

static DCP_Status gfxEvaluateCoefficient(dcpSize position, float x, float y, float z, double *value)
{
    float coefficients[9];
    DCP_SphericalHarmonicProbe *probe;
    DCP_Status status;
    dcpSize index;

    for (index = 0; index < 9; index++)
    {
        coefficients[index] = 0.0f;
    }
    if (position < 9)
    {
        coefficients[position] = 1.0f;
    }
    status = DCP_SphericalHarmonicProbeCreate(coefficients, 9, DCP_NULL, &probe);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_SphericalHarmonicProbeEvaluate(probe, x, y, z, value);
    DCP_SphericalHarmonicProbeDestroy(probe);
    return status;
}

static void testShProbe(void)
{
    const float coefficients[9] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f};
    const float zeroCoefficients[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    float badCoefficients[9] = {1.0f, 0, 0, 0, 0, 0, 0, 0, 0};
    float retrieved[9];
    float mutableCoefficients[9];
    DCP_SphericalHarmonicProbe *probe;
    double value;
    double expected;
    double other;
    double nx;
    double ny;
    double nz;
    double length;
    dcpU32 index;

    CHECK(DCP_SphericalHarmonicProbeCreate(coefficients, 9, DCP_NULL, &probe) == DCP_OK);
    CHECK(DCP_SphericalHarmonicProbeGetCoefficients(probe, retrieved) == DCP_OK);
    for (index = 0; index < 9; index++)
    {
        CHECK(retrieved[index] == coefficients[index]);
    }
    retrieved[0] = 99.0f;
    CHECK(DCP_SphericalHarmonicProbeGetCoefficients(probe, retrieved) == DCP_OK);
    CHECK(retrieved[0] == 1.0f);
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, 1.0f, 2.0f, 3.0f, &value) == DCP_OK);
    length = gfxSqrt(14.0);
    nx = 1.0 / length;
    ny = 2.0 / length;
    nz = 3.0 / length;
    expected = 1.0 * 0.28209479177387814;
    expected += 2.0 * 0.4886025119029199 * ny;
    expected += 3.0 * 0.4886025119029199 * nz;
    expected += 4.0 * 0.4886025119029199 * nx;
    expected += 5.0 * 1.0925484305920792 * nx * ny;
    expected += 6.0 * 1.0925484305920792 * ny * nz;
    expected += 7.0 * 0.31539156525252005 * (3.0 * nz * nz - 1.0);
    expected += 8.0 * 1.0925484305920792 * nx * nz;
    expected += 9.0 * 0.5462742152960396 * (nx * nx - ny * ny);
    CHECK(gfxClose(expected, value, 1e-12));
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, 0.0f, 0.0f, 1.0f, &other) == DCP_OK);
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, 0.0f, 0.0f, 2.0f, &value) == DCP_OK);
    CHECK(gfxClose(other, value, 1e-12));
    CHECK(DCP_SphericalHarmonicProbeDestroy(probe) == DCP_OK);

    CHECK(gfxEvaluateCoefficient(0, 0.0f, 5.0f, 0.0f, &value) == DCP_OK);
    CHECK(gfxClose(0.28209479177387814, value, 1e-12));
    CHECK(gfxEvaluateCoefficient(1, 0.0f, 1.0f, 0.0f, &value) == DCP_OK);
    CHECK(gfxClose(0.4886025119029199, value, 1e-12));
    CHECK(gfxEvaluateCoefficient(1, 0.0f, -1.0f, 0.0f, &value) == DCP_OK);
    CHECK(gfxClose(-0.4886025119029199, value, 1e-12));
    CHECK(gfxEvaluateCoefficient(6, 0.0f, 0.0f, 1.0f, &value) == DCP_OK);
    CHECK(gfxClose(0.6307831305050401, value, 1e-12));
    CHECK(gfxEvaluateCoefficient(6, 1.0f, 0.0f, 0.0f, &value) == DCP_OK);
    CHECK(gfxClose(-0.31539156525252005, value, 1e-12));
    CHECK(gfxEvaluateCoefficient(8, 1.0f, 0.0f, 0.0f, &value) == DCP_OK);
    CHECK(gfxClose(0.5462742152960396, value, 1e-12));
    CHECK(gfxEvaluateCoefficient(8, 0.0f, 1.0f, 0.0f, &value) == DCP_OK);
    CHECK(gfxClose(-0.5462742152960396, value, 1e-12));
    CHECK(gfxEvaluateCoefficient(4, 1.0f, 1.0f, 0.0f, &value) == DCP_OK);
    CHECK(gfxClose(0.5462742152960396, value, 1e-12));
    CHECK(gfxEvaluateCoefficient(0, 0.0f, 0.0f, 0.0f, &value) == DCP_ERROR_INVALID_ARGUMENT);

    for (index = 0; index < 9; index++)
    {
        mutableCoefficients[index] = coefficients[index];
    }
    CHECK(DCP_SphericalHarmonicProbeCreate(mutableCoefficients, 9, DCP_NULL, &probe) == DCP_OK);
    mutableCoefficients[0] = 123.0f;
    CHECK(DCP_SphericalHarmonicProbeGetCoefficients(probe, retrieved) == DCP_OK);
    CHECK(retrieved[0] == 1.0f);
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, 0.0f, 0.0f, 1.0f, &other) == DCP_OK);
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, 0.0f, 0.0f, 2.0f, &value) == DCP_OK);
    CHECK(gfxClose(other, value, 1e-12));
    CHECK(DCP_SphericalHarmonicProbeDestroy(probe) == DCP_OK);

    CHECK(DCP_SphericalHarmonicProbeCreate(DCP_NULL, 9, DCP_NULL, &probe) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeCreate(coefficients, 8, DCP_NULL, &probe) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeCreate(coefficients, 10, DCP_NULL, &probe) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeCreate(coefficients, 9, DCP_NULL, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeCreate(zeroCoefficients, 9, DCP_NULL, &probe) == DCP_OK);
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, 0.0f, 0.0f, 1.0f, &value) == DCP_OK);
    CHECK(gfxClose(0.0, value, 1e-12));
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, gfxFloatFromBits(0x7FC00000U), 0.0f, 1.0f,
                                             &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, 0.0f, gfxFloatFromBits(0x7F800000U), 1.0f,
                                             &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeEvaluate(probe, 0.0f, 0.0f, 1.0f, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeEvaluate(DCP_NULL, 0.0f, 0.0f, 1.0f, &value) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeDestroy(probe) == DCP_OK);

    badCoefficients[1] = gfxFloatFromBits(0x7FC00000U);
    CHECK(DCP_SphericalHarmonicProbeCreate(badCoefficients, 9, DCP_NULL, &probe) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeGetCoefficients(DCP_NULL, retrieved) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeGetCoefficients(probe, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SphericalHarmonicProbeDestroy(DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

int main(void)
{
    testMorton();
    testOctahedral();
    testTransforms();
    testSmallestThree();
    testGaussianSplat();
    testAtlas();
    testMeshPage();
    testTextureBlock();
    testMipAndXor();
    testPsd();
    testQuaternionSpline();
    testBlendshape();
    testMotionMatching();
    testShProbe();
    if (gFailures != 0)
    {
        printf("FAILURES: %d\n", gFailures);
        return 1;
    }
    printf("All gfx tests passed.\n");
    return 0;
}
