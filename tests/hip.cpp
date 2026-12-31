#include <hip/hip_runtime.h>
#include "dcp/dcp.h"
#include "dcp/util/bitutil.h"

__global__ void dcpHipSmokeKernel(unsigned char *output)
{
    unsigned char mask;
    mask = DCP_BitUtilMask(4);
    output[0] = mask;
}

int main(void)
{
    dcpU32 bits;
    if (DCP_EliasGammaSize(42, &bits) != DCP_OK)
    {
        return 1;
    }
    return bits == 11 ? 0 : 1;
}
