#include "dcp/dcp.h"
#include "dcp/gfx/morton3d.h"
#include "dcp/prim/varint.h"
#include "dcp/spec/evquad.h"

#include <stdio.h>

#define EVENT_WIDTH 64
#define EVENT_HEIGHT 64
#define EVENT_COUNT 512
#define EVENT_PREFIX_EVENTS 64
#define EVENT_MINIMUM_BLOCK 4
#define EVENT_MAXIMUM_BLOCK 32
#define EVENT_TIME_RESOLUTION_BITS 10
#define EVENT_RAW_BYTES_PER_EVENT 17
#define EVENT_CLUSTERS 4
#define EVENT_CLUSTER_SPACING 12
#define EVENT_CLUSTER_JITTER 3
#define EVENT_TIME_STEP 4

static dcpI64 eventRoundI64(double value)
{
    double shifted;
    dcpI64 truncated;

    if (!(value == value))
    {
        return 0;
    }
    shifted = value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    truncated = (dcpI64)shifted;
    if (shifted >= 0.0)
    {
        return truncated;
    }
    if ((double)truncated == shifted)
    {
        return truncated;
    }
    return truncated - 1;
}

static dcpI32 eventClamp(dcpI32 value, dcpI32 minimum, dcpI32 maximum)
{
    if (value < minimum)
    {
        return minimum;
    }
    if (value > maximum)
    {
        return maximum;
    }
    return value;
}

static void eventSortByTimestamp(DCP_CameraEvent *events, dcpSize count)
{
    dcpSize index;
    dcpSize position;
    DCP_CameraEvent key;

    for (index = 1; index < count; index++)
    {
        key = events[index];
        position = index;
        while (position > 0 && key.timestamp < events[position - 1U].timestamp)
        {
            events[position] = events[position - 1U];
            position--;
        }
        events[position] = key;
    }
}

static int eventTupleLess(const DCP_CameraEvent *left, const DCP_CameraEvent *right)
{
    if (left->timestamp != right->timestamp)
    {
        return left->timestamp < right->timestamp ? 1 : 0;
    }
    if (left->x != right->x)
    {
        return left->x < right->x ? 1 : 0;
    }
    if (left->y != right->y)
    {
        return left->y < right->y ? 1 : 0;
    }
    return 0;
}

static void eventSortByTuple(DCP_CameraEvent *events, dcpSize count)
{
    dcpSize index;
    dcpSize position;
    DCP_CameraEvent key;

    for (index = 1; index < count; index++)
    {
        key = events[index];
        position = index;
        while (position > 0 && eventTupleLess(&key, &events[position - 1U]))
        {
            events[position] = events[position - 1U];
            position--;
        }
        events[position] = key;
    }
}

static double eventAveragePrefixDistance(const DCP_CameraEvent *events, dcpSize count)
{
    dcpSize limit;
    dcpSize index;
    double total;
    dcpI32 dx;
    dcpI32 dy;

    limit = count < (dcpSize)EVENT_PREFIX_EVENTS ? count : (dcpSize)EVENT_PREFIX_EVENTS;
    if (limit < 2U)
    {
        return 0.0;
    }
    total = 0.0;
    for (index = 1; index < limit; index++)
    {
        dx = events[index].x - events[index - 1U].x;
        dy = events[index].y - events[index - 1U].y;
        if (dx < 0)
        {
            dx = -dx;
        }
        if (dy < 0)
        {
            dy = -dy;
        }
        total += (double)dx + (double)dy;
    }
    return total / (double)(limit - 1U);
}

static int eventSameMultiset(const DCP_CameraEvent *expected, dcpSize expectedCount,
                             const DCP_CameraEvent *actual, dcpSize actualCount)
{
    const DCP_Allocator *allocator;
    DCP_CameraEvent *left;
    DCP_CameraEvent *right;
    dcpSize index;
    int same;

    if (expectedCount != actualCount)
    {
        return 0;
    }
    allocator = DCP_DefaultAllocator();
    left = (DCP_CameraEvent *)DCP_AllocatorAllocate(
        allocator, (expectedCount == 0 ? 1U : expectedCount) * sizeof(DCP_CameraEvent));
    right = (DCP_CameraEvent *)DCP_AllocatorAllocate(
        allocator, (actualCount == 0 ? 1U : actualCount) * sizeof(DCP_CameraEvent));
    if (left == DCP_NULL || right == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, left);
        DCP_AllocatorDeallocate(allocator, right);
        return 0;
    }
    for (index = 0; index < expectedCount; index++)
    {
        left[index] = expected[index];
    }
    for (index = 0; index < actualCount; index++)
    {
        right[index] = actual[index];
    }
    eventSortByTuple(left, expectedCount);
    eventSortByTuple(right, actualCount);
    same = 1;
    for (index = 0; index < expectedCount; index++)
    {
        if (left[index].x != right[index].x || left[index].y != right[index].y ||
            left[index].timestamp != right[index].timestamp ||
            left[index].polarity != right[index].polarity)
        {
            same = 0;
            break;
        }
    }
    DCP_AllocatorDeallocate(allocator, left);
    DCP_AllocatorDeallocate(allocator, right);
    return same;
}

static int eventEstimateSerializedBytes(const DCP_EventQuadtreeResult *result)
{
    const DCP_Allocator *allocator;
    dcpI32 width;
    dcpI32 height;
    dcpI32 minimumBlock;
    dcpI32 maximumBlock;
    dcpSize blockCount;
    dcpSize eventCount;
    dcpI32 *blockX;
    dcpI32 *blockY;
    dcpI32 *blockSize;
    dcpI32 *blockCounts;
    dcpI64 *firstTimestamps;
    dcpI32 *eventX;
    dcpI32 *eventY;
    dcpI64 *deltas;
    dcpU8 *polarity;
    DCP_BitOutput *output;
    dcpSize index;
    dcpSize size;
    DCP_Status status;

    status = DCP_EventCameraQuadtreeWidth(result, &width);
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeHeight(result, &height);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeMinimumBlockSize(result, &minimumBlock);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeMaximumBlockSize(result, &maximumBlock);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeBlockCount(result, &blockCount);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeEventCount(result, &eventCount);
    }
    if (status != DCP_OK)
    {
        return -1;
    }
    allocator = DCP_DefaultAllocator();
    blockX = (dcpI32 *)DCP_AllocatorAllocate(allocator, blockCount * sizeof(dcpI32));
    blockY = (dcpI32 *)DCP_AllocatorAllocate(allocator, blockCount * sizeof(dcpI32));
    blockSize = (dcpI32 *)DCP_AllocatorAllocate(allocator, blockCount * sizeof(dcpI32));
    blockCounts = (dcpI32 *)DCP_AllocatorAllocate(allocator, blockCount * sizeof(dcpI32));
    firstTimestamps = (dcpI64 *)DCP_AllocatorAllocate(allocator, blockCount * sizeof(dcpI64));
    eventX = (dcpI32 *)DCP_AllocatorAllocate(allocator, eventCount * sizeof(dcpI32));
    eventY = (dcpI32 *)DCP_AllocatorAllocate(allocator, eventCount * sizeof(dcpI32));
    deltas = (dcpI64 *)DCP_AllocatorAllocate(allocator, eventCount * sizeof(dcpI64));
    polarity = (dcpU8 *)DCP_AllocatorAllocate(allocator, eventCount);
    output = DCP_NULL;
    if (blockX == DCP_NULL || blockY == DCP_NULL || blockSize == DCP_NULL ||
        blockCounts == DCP_NULL || firstTimestamps == DCP_NULL || eventX == DCP_NULL ||
        eventY == DCP_NULL || deltas == DCP_NULL || polarity == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, blockX);
        DCP_AllocatorDeallocate(allocator, blockY);
        DCP_AllocatorDeallocate(allocator, blockSize);
        DCP_AllocatorDeallocate(allocator, blockCounts);
        DCP_AllocatorDeallocate(allocator, firstTimestamps);
        DCP_AllocatorDeallocate(allocator, eventX);
        DCP_AllocatorDeallocate(allocator, eventY);
        DCP_AllocatorDeallocate(allocator, deltas);
        DCP_AllocatorDeallocate(allocator, polarity);
        return -1;
    }
    status = DCP_EventCameraQuadtreeBlockX(result, blockX);
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeBlockY(result, blockY);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeBlockSize(result, blockSize);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeBlockEventCounts(result, blockCounts);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeBlockFirstTimestamp(result, firstTimestamps);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeEventX(result, eventX);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeEventY(result, eventY);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreeTimestampDeltas(result, deltas);
    }
    if (status == DCP_OK)
    {
        status = DCP_EventCameraQuadtreePolarity(result, polarity);
    }
    if (status == DCP_OK)
    {
        status = DCP_CreateByteArrayBitOutput(&output, allocator);
    }
    if (status == DCP_OK)
    {
        status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)width);
    }
    if (status == DCP_OK)
    {
        status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)height);
    }
    if (status == DCP_OK)
    {
        status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)minimumBlock);
    }
    if (status == DCP_OK)
    {
        status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)maximumBlock);
    }
    if (status == DCP_OK)
    {
        status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)blockCount);
    }
    if (status == DCP_OK)
    {
        status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)eventCount);
    }
    for (index = 0; status == DCP_OK && index < blockCount; index++)
    {
        status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)blockX[index]);
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)blockY[index]);
        }
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)blockSize[index]);
        }
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)blockCounts[index]);
        }
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)firstTimestamps[index]);
        }
    }
    for (index = 0; status == DCP_OK && index < eventCount; index++)
    {
        status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)eventX[index]);
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)(dcpU32)eventY[index]);
        }
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteUnsigned(output, (dcpU64)deltas[index]);
        }
        if (status == DCP_OK)
        {
            status = DCP_BitOutputWriteBit(output, polarity[index] != 0 ? (dcpU8)1 : (dcpU8)0);
        }
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    size = status == DCP_OK ? DCP_BitOutputSize(output) : 0;
    DCP_DestroyBitOutput(output);
    DCP_AllocatorDeallocate(allocator, blockX);
    DCP_AllocatorDeallocate(allocator, blockY);
    DCP_AllocatorDeallocate(allocator, blockSize);
    DCP_AllocatorDeallocate(allocator, blockCounts);
    DCP_AllocatorDeallocate(allocator, firstTimestamps);
    DCP_AllocatorDeallocate(allocator, eventX);
    DCP_AllocatorDeallocate(allocator, eventY);
    DCP_AllocatorDeallocate(allocator, deltas);
    DCP_AllocatorDeallocate(allocator, polarity);
    return status == DCP_OK ? (int)size : -1;
}

int main(void)
{
    DCP_CameraEvent events[EVENT_COUNT];
    DCP_CameraEvent temporal[EVENT_COUNT];
    DCP_CameraEvent morton[EVENT_COUNT];
    dcpI32 x[EVENT_COUNT];
    dcpI32 y[EVENT_COUNT];
    dcpI32 timeValues[EVENT_COUNT];
    dcpSize order[EVENT_COUNT];
    dcpSize index;
    dcpI32 cluster;
    dcpI32 drift;
    dcpI32 centerX;
    dcpI32 centerY;
    dcpI32 jitter;
    dcpI64 maximumTimestamp;
    dcpI64 ratioValue;
    double temporalDistance;
    double mortonDistance;
    DCP_EventQuadtreeResult *result;
    DCP_CameraEvent *decoded;
    dcpSize decodedCount;
    int roundTrip;
    int encodedBytes;
    dcpSize blockCount;
    DCP_Status status;

    for (index = 0; index < (dcpSize)EVENT_COUNT; index++)
    {
        cluster = (dcpI32)(index % (dcpSize)EVENT_CLUSTERS);
        drift = (dcpI32)(index / 32U);
        centerX = (EVENT_CLUSTER_SPACING + cluster * EVENT_CLUSTER_SPACING + drift) % EVENT_WIDTH;
        centerY = (18 + ((cluster * 11) % 24) + drift / 2) % EVENT_HEIGHT;
        jitter = EVENT_CLUSTER_JITTER * 2 + 1;
        events[index].x =
            eventClamp(centerX + (dcpI32)((index * 7U) % (dcpSize)jitter) - EVENT_CLUSTER_JITTER, 0,
                       EVENT_WIDTH - 1);
        events[index].y =
            eventClamp(centerY + (dcpI32)((index * 11U) % (dcpSize)jitter) - EVENT_CLUSTER_JITTER,
                       0, EVENT_HEIGHT - 1);
        events[index].timestamp =
            (dcpI64)(index * (dcpSize)EVENT_TIME_STEP) + (dcpI64)((index * 13U) % 5U);
        events[index].polarity = (index & 1U) == 0U ? (dcpU8)1 : (dcpU8)0;
    }
    for (index = 0; index < (dcpSize)EVENT_COUNT; index++)
    {
        temporal[index] = events[index];
    }
    eventSortByTimestamp(temporal, (dcpSize)EVENT_COUNT);
    temporalDistance = eventAveragePrefixDistance(temporal, (dcpSize)EVENT_COUNT);
    maximumTimestamp = 0;
    for (index = 0; index < (dcpSize)EVENT_COUNT; index++)
    {
        if (events[index].timestamp > maximumTimestamp)
        {
            maximumTimestamp = events[index].timestamp;
        }
    }
    for (index = 0; index < (dcpSize)EVENT_COUNT; index++)
    {
        x[index] = events[index].x;
        y[index] = events[index].y;
        if (maximumTimestamp == 0)
        {
            timeValues[index] = 0;
        }
        else
        {
            ratioValue = eventRoundI64((double)events[index].timestamp / (double)maximumTimestamp *
                                       (double)((1 << EVENT_TIME_RESOLUTION_BITS) - 1));
            timeValues[index] = (dcpI32)ratioValue;
        }
    }
    status = DCP_Morton3DSortOrder(x, y, timeValues, (dcpSize)EVENT_COUNT, order, DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    for (index = 0; index < (dcpSize)EVENT_COUNT; index++)
    {
        morton[index] = events[order[index]];
    }
    mortonDistance = eventAveragePrefixDistance(morton, (dcpSize)EVENT_COUNT);
    result = DCP_NULL;
    status =
        DCP_EventCameraQuadtreeEncode(morton, (dcpSize)EVENT_COUNT, EVENT_WIDTH, EVENT_HEIGHT,
                                      EVENT_MINIMUM_BLOCK, EVENT_MAXIMUM_BLOCK, DCP_NULL, &result);
    if (status != DCP_OK)
    {
        return 1;
    }
    decoded = DCP_NULL;
    decodedCount = 0;
    status = DCP_EventCameraQuadtreeDecode(result, DCP_NULL, &decoded, &decodedCount);
    if (status != DCP_OK)
    {
        DCP_EventCameraQuadtreeResultDestroy(result);
        return 1;
    }
    roundTrip = eventSameMultiset(events, (dcpSize)EVENT_COUNT, decoded, decodedCount);
    encodedBytes = eventEstimateSerializedBytes(result);
    status = DCP_EventCameraQuadtreeBlockCount(result, &blockCount);
    printf("Event camera Morton: events=%lu blocks=%lu prefixDist temporal=%.2f morton=%.2f "
           "raw=%lu bytes encoded=%d exact=%s\n",
           (unsigned long)EVENT_COUNT, (unsigned long)blockCount, temporalDistance, mortonDistance,
           (unsigned long)(EVENT_COUNT * EVENT_RAW_BYTES_PER_EVENT), encodedBytes,
           roundTrip != 0 ? "true" : "false");
    if (decoded != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
    }
    DCP_EventCameraQuadtreeResultDestroy(result);
    return status == DCP_OK && roundTrip != 0 && encodedBytes >= 0 ? 0 : 1;
}
