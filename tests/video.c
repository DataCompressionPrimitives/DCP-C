#include "dcp/dcp.h"
#include "dcp/spec/quad.h"
#include "dcp/spec/intra.h"
#include "dcp/spec/motion.h"
#include "dcp/spec/loopfil.h"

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

static dcpBool splitTopLeft(void *userData, const DCP_QuadBlock *block)
{
    dcpI32 maxSize;
    maxSize = *(const dcpI32 *)userData;
    return block->size == maxSize && block->x == 0 && block->y == 0;
}

static void testQuadtree(void)
{
    DCP_QuadBlock *blocks;
    dcpSize count;
    dcpI32 maxSize = 4;

    CHECK(DCP_QuadtreePartition(8, 8, 2, 4, splitTopLeft, &maxSize, DCP_NULL, &blocks, &count) ==
          DCP_OK);
    CHECK(count == 7);
    CHECK(blocks[0].size == 2 && blocks[0].x == 0 && blocks[0].y == 0);
    CHECK(blocks[6].size == 4 && blocks[6].x == 4 && blocks[6].y == 4);
    DCP_QuadtreeBlocksDestroy(blocks, count, DCP_NULL);
    CHECK(DCP_QuadtreePartition(7, 8, 2, 4, splitTopLeft, &maxSize, DCP_NULL, &blocks, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testIntra(void)
{
    dcpI32 frame[16];
    dcpI32 prediction[4];
    dcpI32 i;
    for (i = 0; i < 16; i++)
        frame[i] = i;
    CHECK(DCP_IntraPredict(frame, 4, 4, 1, 1, 2, DCP_INTRA_MODE_DC, 0, prediction) == DCP_OK);
    for (i = 0; i < 4; i++)
        CHECK(prediction[i] == 4);
    CHECK(DCP_IntraPredict(frame, 4, 4, 0, 0, 2, DCP_INTRA_MODE_PLANAR, 7, prediction) == DCP_OK);
    for (i = 0; i < 4; i++)
        CHECK(prediction[i] == 7);
    CHECK(DCP_IntraPredict(frame, 4, 4, 0, 0, 2, 9, 0, prediction) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testMotion(void)
{
    dcpU8 prev[16];
    dcpU8 cur[16];
    dcpU8 pred[16];
    dcpU8 residual[16];
    dcpU8 rec[16];
    dcpI32 dx;
    dcpI32 dy;
    dcpI64 sad;
    dcpI32 i;
    for (i = 0; i < 16; i++)
        prev[i] = (dcpU8)i;
    for (i = 0; i < 16; i++)
        cur[i] = ((i % 4) == 0) ? 0 : prev[i - 1];
    CHECK(DCP_MotionFindBest(prev, cur, 4, 4, 1, &dx, &dy, &sad) == DCP_OK);
    CHECK(dx == 1 && dy == 0);
    CHECK(DCP_MotionPredict(prev, 4, 4, 1, 0, pred) == DCP_OK);
    CHECK(pred[0] == 0 && pred[1] == 0 && pred[2] == 1 && pred[3] == 2);
    CHECK(DCP_MotionResidual(prev, cur, 4, 4, 1, 0, residual) == DCP_OK);
    CHECK(DCP_MotionReconstruct(prev, residual, 4, 4, 1, 0, rec) == DCP_OK);
    CHECK(memcmp(rec, cur, 16) == 0);
}

static void testLoopFilter(void)
{
    dcpI32 frame[32];
    dcpI32 expected[32];
    dcpI32 i;
    for (i = 0; i < 32; i++)
    {
        frame[i] = 100;
        expected[i] = 100;
    }
    frame[3] = 0;
    frame[4] = 200;
    expected[3] = (3 * 0 + 200 + 2) / 4;
    expected[4] = (3 * 200 + 0 + 2) / 4;
    CHECK(DCP_LoopFilterDeblock(frame, 8, 4, 4, 255) == DCP_OK);
    CHECK(memcmp(frame, expected, sizeof(frame)) == 0);
    CHECK(DCP_LoopFilterDeblock(DCP_NULL, 4, 4, 4, 10) == DCP_ERROR_INVALID_ARGUMENT);
}

int main(void)
{
    testQuadtree();
    testIntra();
    testMotion();
    testLoopFilter();
    if (gFailures != 0)
    {
        printf("%d video test(s) failed\n", gFailures);
        return 1;
    }
    printf("all video tests passed\n");
    return 0;
}
