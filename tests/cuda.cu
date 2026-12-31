#include <cuda_runtime.h>
#include "dcp/dcp.h"
#include "dcp/util/bitutil.h"

__global__ void dcpSmokeKernel(unsigned char *output)
{
    unsigned char mask;
    mask = DCP_BitUtilMask(4);
    output[0] = mask;
}

int main(void)
{
    unsigned int bits;
    if (DCP_EliasGammaSize(42, &bits) != DCP_OK)
    {
        return 1;
    }
    return bits == 11 ? 0 : 1;
}
