#if !defined(__HIPCC__)
#error "tests/hipdev.cpp must be compiled with hipcc (HIP)"
#endif

#include <hip/hip_runtime.h>

#include "gpudev.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(DCP_GPU_COMPILE_ONLY) && DCP_GPU_COMPILE_ONLY
#define DCP_GPU_DEFAULT_COMPILE_ONLY 1
#else
#define DCP_GPU_DEFAULT_COMPILE_ONLY 0
#endif

__global__ void dcpGpuMaskKernel(const dcpU32 *bitCounts, dcpU8 *outputs, unsigned int count)
{
    unsigned int index = blockIdx.x * blockDim.x + threadIdx.x;
    if (index < count)
    {
        outputs[index] = DCP_BitUtilMask(bitCounts[index]);
    }
}

__global__ void dcpGpuReverse8Kernel(const dcpU8 *inputs, dcpU32 *outputs, unsigned int count)
{
    unsigned int index = blockIdx.x * blockDim.x + threadIdx.x;
    if (index < count)
    {
        outputs[index] = DCP_BitUtilReverse8(inputs[index]);
    }
}

__global__ void dcpGpuZigZag32EncodeKernel(const dcpI32 *inputs, dcpU32 *encoded, dcpI32 *roundtrip,
                                           unsigned int count)
{
    unsigned int index = blockIdx.x * blockDim.x + threadIdx.x;
    if (index < count)
    {
        dcpU32 value = DCP_ZigZagEncode32(inputs[index]);
        encoded[index] = value;
        roundtrip[index] = DCP_ZigZagDecode32(value);
    }
}

__global__ void dcpGpuZigZag32DecodeKernel(const dcpU32 *inputs, dcpI32 *decoded,
                                           unsigned int count)
{
    unsigned int index = blockIdx.x * blockDim.x + threadIdx.x;
    if (index < count)
    {
        decoded[index] = DCP_ZigZagDecode32(inputs[index]);
    }
}

__global__ void dcpGpuZigZag64EncodeKernel(const dcpI64 *inputs, dcpU64 *encoded, dcpI64 *roundtrip,
                                           unsigned int count)
{
    unsigned int index = blockIdx.x * blockDim.x + threadIdx.x;
    if (index < count)
    {
        dcpU64 value = DCP_ZigZagEncode64(inputs[index]);
        encoded[index] = value;
        roundtrip[index] = DCP_ZigZagDecode64(value);
    }
}

__global__ void dcpGpuZigZag64DecodeKernel(const dcpU64 *inputs, dcpI64 *decoded,
                                           unsigned int count)
{
    unsigned int index = blockIdx.x * blockDim.x + threadIdx.x;
    if (index < count)
    {
        decoded[index] = DCP_ZigZagDecode64(inputs[index]);
    }
}

static bool reportHipError(hipError_t status, const char *what)
{
    if (status == hipSuccess)
    {
        return true;
    }
    printf("ERROR: HIP %s failed: %s (%d)\n", what, hipGetErrorString(status), (int)status);
    return false;
}

template <typename T> struct DeviceArray
{
    T *data;

    DeviceArray() : data(0)
    {
    }

    ~DeviceArray()
    {
        if (data != 0)
        {
            hipFree(data);
        }
    }

    bool allocate(dcpSize count, const char *name)
    {
        char label[160];
        snprintf(label, sizeof(label), "hipMalloc(%s)", name);
        return reportHipError(hipMalloc(reinterpret_cast<void **>(&data), count * sizeof(T)),
                              label);
    }

    bool upload(const T *host, dcpSize count, const char *name)
    {
        char label[160];
        snprintf(label, sizeof(label), "hipMemcpy host->device (%s)", name);
        return reportHipError(hipMemcpy(data, host, count * sizeof(T), hipMemcpyHostToDevice),
                              label);
    }

    bool download(T *host, dcpSize count, const char *name)
    {
        char label[160];
        snprintf(label, sizeof(label), "hipMemcpy device->host (%s)", name);
        return reportHipError(hipMemcpy(host, data, count * sizeof(T), hipMemcpyDeviceToHost),
                              label);
    }

  private:
    DeviceArray(const DeviceArray &);
    DeviceArray &operator=(const DeviceArray &);
};

template <typename T>
static bool uploadArray(DeviceArray<T> &device, const T *host, dcpSize count, const char *name)
{
    return device.allocate(count, name) && device.upload(host, count, name);
}

static bool launchMask(const dcpU32 *bitCounts, dcpU8 *outputs, unsigned int count)
{
    unsigned int block = 64u;
    unsigned int grid = (count + block - 1u) / block;
    hipLaunchKernelGGL(dcpGpuMaskKernel, dim3(grid), dim3(block), 0, 0, bitCounts, outputs, count);
    return reportHipError(hipGetLastError(), "launch dcpGpuMaskKernel");
}

static bool launchReverse8(const dcpU8 *inputs, dcpU32 *outputs, unsigned int count)
{
    unsigned int block = 64u;
    unsigned int grid = (count + block - 1u) / block;
    hipLaunchKernelGGL(dcpGpuReverse8Kernel, dim3(grid), dim3(block), 0, 0, inputs, outputs, count);
    return reportHipError(hipGetLastError(), "launch dcpGpuReverse8Kernel");
}

static bool launchZigZag32Encode(const dcpI32 *inputs, dcpU32 *encoded, dcpI32 *roundtrip,
                                 unsigned int count)
{
    unsigned int block = 64u;
    unsigned int grid = (count + block - 1u) / block;
    hipLaunchKernelGGL(dcpGpuZigZag32EncodeKernel, dim3(grid), dim3(block), 0, 0, inputs, encoded,
                       roundtrip, count);
    return reportHipError(hipGetLastError(), "launch dcpGpuZigZag32EncodeKernel");
}

static bool launchZigZag32Decode(const dcpU32 *inputs, dcpI32 *decoded, unsigned int count)
{
    unsigned int block = 64u;
    unsigned int grid = (count + block - 1u) / block;
    hipLaunchKernelGGL(dcpGpuZigZag32DecodeKernel, dim3(grid), dim3(block), 0, 0, inputs, decoded,
                       count);
    return reportHipError(hipGetLastError(), "launch dcpGpuZigZag32DecodeKernel");
}

static bool launchZigZag64Encode(const dcpI64 *inputs, dcpU64 *encoded, dcpI64 *roundtrip,
                                 unsigned int count)
{
    unsigned int block = 64u;
    unsigned int grid = (count + block - 1u) / block;
    hipLaunchKernelGGL(dcpGpuZigZag64EncodeKernel, dim3(grid), dim3(block), 0, 0, inputs, encoded,
                       roundtrip, count);
    return reportHipError(hipGetLastError(), "launch dcpGpuZigZag64EncodeKernel");
}

static bool launchZigZag64Decode(const dcpU64 *inputs, dcpI64 *decoded, unsigned int count)
{
    unsigned int block = 64u;
    unsigned int grid = (count + block - 1u) / block;
    hipLaunchKernelGGL(dcpGpuZigZag64DecodeKernel, dim3(grid), dim3(block), 0, 0, inputs, decoded,
                       count);
    return reportHipError(hipGetLastError(), "launch dcpGpuZigZag64DecodeKernel");
}

static bool envFlagSet(const char *name)
{
    const char *value = getenv(name);
    if (value == 0 || value[0] == '\0')
    {
        return false;
    }
    if (strcmp(value, "0") == 0 || strcmp(value, "false") == 0 || strcmp(value, "FALSE") == 0)
    {
        return false;
    }
    return true;
}

static void printUsage(const char *program)
{
    printf("Usage: %s [options]\n", program);
    printf("  --compile-only, --compile-link-only  verify compile/link only; do not use a GPU\n");
    printf("  --require-gpu                        fail if no HIP device is available\n");
    printf("  --help, -h                           show this help\n");
    printf("Environment: DCP_GPU_COMPILE_ONLY=1 (same as --compile-only), "
           "DCP_GPU_REQUIRE=1 (same as --require-gpu)\n");
}

int main(int argc, char **argv)
{
    bool compileOnly = DCP_GPU_DEFAULT_COMPILE_ONLY != 0;
    bool requireGpu = envFlagSet("DCP_GPU_REQUIRE");
    int argIndex;

    if (envFlagSet("DCP_GPU_COMPILE_ONLY"))
    {
        compileOnly = true;
    }
    for (argIndex = 1; argIndex < argc; ++argIndex)
    {
        if (strcmp(argv[argIndex], "--compile-only") == 0 ||
            strcmp(argv[argIndex], "--compile-link-only") == 0)
        {
            compileOnly = true;
        }
        else if (strcmp(argv[argIndex], "--require-gpu") == 0)
        {
            requireGpu = true;
        }
        else if (strcmp(argv[argIndex], "--help") == 0 || strcmp(argv[argIndex], "-h") == 0)
        {
            printUsage(argv[0]);
            return 0;
        }
        else
        {
            printf("ERROR: unknown option: %s\n", argv[argIndex]);
            printUsage(argv[0]);
            return 2;
        }
    }

    if (compileOnly)
    {
        printf("PASS: HIP compile/link-only mode (kernels compiled and linked, not launched; "
               "no device required)\n");
        return 0;
    }

    int deviceCount = 0;
    hipError_t countStatus = hipGetDeviceCount(&deviceCount);
    if (countStatus != hipSuccess || deviceCount <= 0)
    {
        if (countStatus != hipSuccess)
        {
            printf("%s: HIP device unavailable: %s (%d)\n", requireGpu ? "ERROR" : "SKIP",
                   hipGetErrorString(countStatus), (int)countStatus);
        }
        else
        {
            printf("%s: HIP device unavailable: runtime reported 0 devices\n",
                   requireGpu ? "ERROR" : "SKIP");
        }
        if (requireGpu)
        {
            printf("ERROR: HIP device required but no usable GPU is available\n");
            return 2;
        }
        printf("SKIP: no HIP device available; kernel execution tests were not run. "
               "Use --compile-only for compile/link verification without a GPU.\n");
        return 0;
    }

    printf("INFO: HIP device tests: %d device(s) available; using device 0\n", deviceCount);
    if (!reportHipError(hipSetDevice(0), "hipSetDevice(0)"))
    {
        return 2;
    }

    const dcpSize nMask = dcp_gpu_dev::kMaskCount;
    const dcpSize nReverse = dcp_gpu_dev::kReverseCount;
    const dcpSize nZigZag32Signed = dcp_gpu_dev::kZigZag32SignedCount;
    const dcpSize nZigZag32Unsigned = dcp_gpu_dev::kZigZag32UnsignedCount;
    const dcpSize nZigZag64Signed = dcp_gpu_dev::kZigZag64SignedCount;
    const dcpSize nZigZag64Unsigned = dcp_gpu_dev::kZigZag64UnsignedCount;

    dcpU8 hMaskOut[dcp_gpu_dev::kMaskCount];
    dcpU8 hReverseIn[dcp_gpu_dev::kReverseCount];
    dcpU32 hReverseOut[dcp_gpu_dev::kReverseCount];
    dcpU32 hZigZag32Encoded[dcp_gpu_dev::kZigZag32SignedCount];
    dcpI32 hZigZag32Roundtrip[dcp_gpu_dev::kZigZag32SignedCount];
    dcpI32 hZigZag32Decoded[dcp_gpu_dev::kZigZag32UnsignedCount];
    dcpU64 hZigZag64Encoded[dcp_gpu_dev::kZigZag64SignedCount];
    dcpI64 hZigZag64Roundtrip[dcp_gpu_dev::kZigZag64SignedCount];
    dcpI64 hZigZag64Decoded[dcp_gpu_dev::kZigZag64UnsignedCount];

    dcp_gpu_dev::FillReverseInput(hReverseIn, nReverse);

    DeviceArray<dcpU32> dMaskIn;
    DeviceArray<dcpU8> dMaskOut;
    DeviceArray<dcpU8> dReverseIn;
    DeviceArray<dcpU32> dReverseOut;
    DeviceArray<dcpI32> dZigZag32In;
    DeviceArray<dcpU32> dZigZag32Encoded;
    DeviceArray<dcpI32> dZigZag32Roundtrip;
    DeviceArray<dcpU32> dZigZag32DecodeIn;
    DeviceArray<dcpI32> dZigZag32Decoded;
    DeviceArray<dcpI64> dZigZag64In;
    DeviceArray<dcpU64> dZigZag64Encoded;
    DeviceArray<dcpI64> dZigZag64Roundtrip;
    DeviceArray<dcpU64> dZigZag64DecodeIn;
    DeviceArray<dcpI64> dZigZag64Decoded;

    if (!uploadArray(dMaskIn, dcp_gpu_dev::kMaskInputs, nMask, "maskIn") ||
        !dMaskOut.allocate(nMask, "maskOut") ||
        !uploadArray(dReverseIn, hReverseIn, nReverse, "reverseIn") ||
        !dReverseOut.allocate(nReverse, "reverseOut") ||
        !uploadArray(dZigZag32In, dcp_gpu_dev::kZigZag32SignedInputs, nZigZag32Signed,
                     "zigzag32In") ||
        !dZigZag32Encoded.allocate(nZigZag32Signed, "zigzag32Encoded") ||
        !dZigZag32Roundtrip.allocate(nZigZag32Signed, "zigzag32Roundtrip") ||
        !uploadArray(dZigZag32DecodeIn, dcp_gpu_dev::kZigZag32UnsignedInputs, nZigZag32Unsigned,
                     "zigzag32DecodeIn") ||
        !dZigZag32Decoded.allocate(nZigZag32Unsigned, "zigzag32Decoded") ||
        !uploadArray(dZigZag64In, dcp_gpu_dev::kZigZag64SignedInputs, nZigZag64Signed,
                     "zigzag64In") ||
        !dZigZag64Encoded.allocate(nZigZag64Signed, "zigzag64Encoded") ||
        !dZigZag64Roundtrip.allocate(nZigZag64Signed, "zigzag64Roundtrip") ||
        !uploadArray(dZigZag64DecodeIn, dcp_gpu_dev::kZigZag64UnsignedInputs, nZigZag64Unsigned,
                     "zigzag64DecodeIn") ||
        !dZigZag64Decoded.allocate(nZigZag64Unsigned, "zigzag64Decoded"))
    {
        return 2;
    }

    if (!launchMask(dMaskIn.data, dMaskOut.data, (unsigned int)nMask) ||
        !launchReverse8(dReverseIn.data, dReverseOut.data, (unsigned int)nReverse) ||
        !launchZigZag32Encode(dZigZag32In.data, dZigZag32Encoded.data, dZigZag32Roundtrip.data,
                              (unsigned int)nZigZag32Signed) ||
        !launchZigZag32Decode(dZigZag32DecodeIn.data, dZigZag32Decoded.data,
                              (unsigned int)nZigZag32Unsigned) ||
        !launchZigZag64Encode(dZigZag64In.data, dZigZag64Encoded.data, dZigZag64Roundtrip.data,
                              (unsigned int)nZigZag64Signed) ||
        !launchZigZag64Decode(dZigZag64DecodeIn.data, dZigZag64Decoded.data,
                              (unsigned int)nZigZag64Unsigned))
    {
        return 2;
    }

    if (!reportHipError(hipDeviceSynchronize(), "hipDeviceSynchronize"))
    {
        return 2;
    }

    if (!dMaskOut.download(hMaskOut, nMask, "maskOut") ||
        !dReverseOut.download(hReverseOut, nReverse, "reverseOut") ||
        !dZigZag32Encoded.download(hZigZag32Encoded, nZigZag32Signed, "zigzag32Encoded") ||
        !dZigZag32Roundtrip.download(hZigZag32Roundtrip, nZigZag32Signed, "zigzag32Roundtrip") ||
        !dZigZag32Decoded.download(hZigZag32Decoded, nZigZag32Unsigned, "zigzag32Decoded") ||
        !dZigZag64Encoded.download(hZigZag64Encoded, nZigZag64Signed, "zigzag64Encoded") ||
        !dZigZag64Roundtrip.download(hZigZag64Roundtrip, nZigZag64Signed, "zigzag64Roundtrip") ||
        !dZigZag64Decoded.download(hZigZag64Decoded, nZigZag64Unsigned, "zigzag64Decoded"))
    {
        return 2;
    }

    int failures = 0;
    dcp_gpu_dev::ReportResult("DCP_BitUtilMask (device)", dcp_gpu_dev::CheckMask(hMaskOut, nMask),
                              &failures);
    dcp_gpu_dev::ReportResult("DCP_BitUtilReverse8 (device, all 256 inputs)",
                              dcp_gpu_dev::CheckReverse8(hReverseOut, nReverse), &failures);
    dcp_gpu_dev::ReportResult(
        "DCP_ZigZagEncode32/Decode32 roundtrip (device)",
        dcp_gpu_dev::CheckZigZag32Encode(hZigZag32Encoded, hZigZag32Roundtrip, nZigZag32Signed),
        &failures);
    dcp_gpu_dev::ReportResult("DCP_ZigZagDecode32 (device)",
                              dcp_gpu_dev::CheckZigZag32Decode(hZigZag32Decoded, nZigZag32Unsigned),
                              &failures);
    dcp_gpu_dev::ReportResult(
        "DCP_ZigZagEncode64/Decode64 roundtrip (device)",
        dcp_gpu_dev::CheckZigZag64Encode(hZigZag64Encoded, hZigZag64Roundtrip, nZigZag64Signed),
        &failures);
    dcp_gpu_dev::ReportResult("DCP_ZigZagDecode64 (device)",
                              dcp_gpu_dev::CheckZigZag64Decode(hZigZag64Decoded, nZigZag64Unsigned),
                              &failures);

    if (failures != 0)
    {
        printf("FAIL: HIP device tests produced wrong output (%d mismatch(es))\n", failures);
        return 1;
    }
    printf("PASS: HIP device tests passed (kernel results copied back and checked on host)\n");
    return 0;
}
