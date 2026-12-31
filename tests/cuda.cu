#include <cuda_runtime.h>
#include "dcp/dcp.h"
#include "dcp/util/bit_util.h"

__global__ void dcpSmokeKernel(unsigned char *output)
{
    unsigned char mask;
    mask = DCP_BitUtilMask(4);
    output[0] = mask;
}

int main(void)
{
    return 0;
}
