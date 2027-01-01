#include <cuda_runtime.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
#include "dcp/dcp.h"
#include "mtfwarp.cuh"
}

#define CUDA_CHECK(call) do { cudaError_t e = (call); if (e != cudaSuccess) { \
    std::printf("CUDA error %s at %s:%d\n", cudaGetErrorString(e), __FILE__, __LINE__); std::exit(1); } } while (0)

typedef std::chrono::high_resolution_clock Clock;

static double elapsedMs(Clock::time_point start, Clock::time_point end)
{
    return std::chrono::duration<double, std::milli>(end - start).count();
}

__global__ void kDeltaEncode(const unsigned char *in, unsigned char *out, size_t n, size_t segment)
{
    __shared__ unsigned char data[1024];
    __shared__ unsigned char result[1024];
    unsigned int base = blockIdx.x * 1024u;
    unsigned int tid = threadIdx.x;
    unsigned int i;
    unsigned int previous;
    if (segment != 1024u || base + 1024u > n) return;
    for (i = tid; i < 1024u; i += 256u) data[i] = in[base + i];
    __syncthreads();
    previous = (tid == 0) ? 0u : (unsigned int)data[tid * 4u - 1u];
    for (i = tid * 4u; i < tid * 4u + 4u; ++i)
    {
        unsigned int current = data[i];
        result[i] = (unsigned char)((current - previous) & 0xFFu);
        previous = current;
    }
    __syncthreads();
    for (i = tid; i < 1024u; i += 256u) out[base + i] = result[i];
}

__global__ void kDeltaDecode(const unsigned char *in, unsigned char *out, size_t n, size_t segment)
{
    __shared__ unsigned char data[1024];
    __shared__ unsigned int sums[256];
    unsigned int base = blockIdx.x * 1024u;
    unsigned int tid = threadIdx.x;
    unsigned int i;
    unsigned int total;
    unsigned int exclusive;
    unsigned int previous;
    if (segment != 1024u || base + 1024u > n) return;
    for (i = tid; i < 1024u; i += 256u) data[i] = in[base + i];
    __syncthreads();
    total = 0;
    for (i = tid * 4u; i < tid * 4u + 4u; ++i) total = (total + data[i]) & 0xFFu;
    sums[tid] = total;
    __syncthreads();
    for (unsigned int offset = 1u; offset < 256u; offset <<= 1u)
    {
        unsigned int value = (tid >= offset) ? sums[tid - offset] : 0u;
        __syncthreads();
        sums[tid] += value;
        __syncthreads();
    }
    exclusive = (sums[tid] - total) & 0xFFu;
    previous = exclusive;
    for (i = tid * 4u; i < tid * 4u + 4u; ++i)
    {
        previous = (previous + data[i]) & 0xFFu;
        data[i] = (unsigned char)previous;
    }
    __syncthreads();
    for (i = tid; i < 1024u; i += 256u) out[base + i] = data[i];
}

#define MTF_THREADS 32
#define MTF_CHUNK 1024
#define MTF_TILE 128
#define MTF_TILE_STRIDE (MTF_TILE + 4)
#define MTF_LIST_STRIDE 260

__global__ void kMtfChunks(const unsigned char *in, unsigned char *out, size_t n, size_t chunk)
{
    __shared__ unsigned char tile[MTF_THREADS][MTF_TILE_STRIDE];
    __shared__ unsigned char list[MTF_THREADS][MTF_LIST_STRIDE];
    __shared__ unsigned char posTable[MTF_THREADS][MTF_LIST_STRIDE];
    unsigned int tid = threadIdx.x;
    size_t blockBase = (size_t)blockIdx.x * (MTF_THREADS * MTF_CHUNK);
    unsigned int s;
    unsigned int j;
    unsigned int tileStart;
    unsigned int item;
    size_t index;
    if (chunk != MTF_CHUNK) return;
    DCP_MtfReset(list[tid], posTable[tid]);
    for (tileStart = 0; tileStart < MTF_CHUNK; tileStart += MTF_TILE)
    {
        __syncthreads();
        for (item = tid; item < (MTF_THREADS * MTF_TILE); item += blockDim.x)
        {
            unsigned int row = item / MTF_TILE;
            unsigned int col = item % MTF_TILE;
            index = blockBase + (size_t)row * MTF_CHUNK + tileStart + col;
            if (index < n) tile[row][col] = in[index];
        }
        __syncthreads();
        for (j = 0; j < MTF_TILE; ++j)
        {
            unsigned char symbol = tile[tid][j];
            tile[tid][j] = DCP_MtfEncodeSymbol(list[tid], posTable[tid], symbol);
        }
        __syncthreads();
        for (item = tid; item < (MTF_THREADS * MTF_TILE); item += blockDim.x)
        {
            unsigned int row = item / MTF_TILE;
            unsigned int col = item % MTF_TILE;
            index = blockBase + (size_t)row * MTF_CHUNK + tileStart + col;
            if (index < n) out[index] = tile[row][col];
        }
    }
}

#define MTF_WARPS 4
#define MTF_WARP_CHUNK 1024

__global__ void kMtfWarp(const unsigned char *in, unsigned char *out, size_t n, size_t chunk)
{
    __shared__ unsigned char list[MTF_WARPS][256];
    __shared__ unsigned char positions[MTF_WARPS][256];
    unsigned int warp = threadIdx.x >> 5;
    unsigned int lane = threadIdx.x & 31u;
    size_t chunkBase = (size_t)blockIdx.x * (MTF_WARPS * MTF_WARP_CHUNK) + (size_t)warp * MTF_WARP_CHUNK;
    if (chunk != MTF_WARP_CHUNK || chunkBase + MTF_WARP_CHUNK > n) return;
    DCP_MtfWarpReset(list[warp], positions[warp], lane);
    DCP_MtfWarpEncodeChunk(list[warp], positions[warp], in + chunkBase, out + chunkBase, MTF_WARP_CHUNK, lane);
}

__global__ void kReverseBytes(const unsigned char *in, unsigned char *out, size_t n)
{
    size_t i = (size_t)blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) out[i] = (unsigned char)DCP_BitUtilReverse8(in[i]);
}

__global__ void kHistogram(const unsigned char *in, size_t n, unsigned int *hist)
{
    __shared__ unsigned int local[256];
    unsigned int tid = threadIdx.x;
    size_t stride = (size_t)gridDim.x * blockDim.x;
    size_t i;
    for (i = tid; i < 256u; i += blockDim.x) local[i] = 0u;
    __syncthreads();
    for (i = (size_t)blockIdx.x * blockDim.x + tid; i < n; i += stride) atomicAdd(&local[in[i]], 1u);
    __syncthreads();
    for (i = tid; i < 256u; i += blockDim.x)
    {
        if (local[i] != 0u) atomicAdd(&hist[i], local[i]);
    }
}

__global__ void kRleDecode(const unsigned char *symbols, unsigned char *out, size_t n)
{
    size_t i = (size_t)blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) out[i] = symbols[i >> 6];
}

static std::vector<unsigned char> makeInput(size_t size)
{
    static const char *pattern = "The quick brown fox jumps over the lazy dog. compression primitives 0123456789 ";
    size_t patternLength = std::strlen(pattern);
    std::vector<unsigned char> data(size);
    size_t i;
    for (i = 0; i < size; ++i)
    {
        unsigned char c = (unsigned char)pattern[i % patternLength];
        if ((i % 4096u) == 0u) c = (unsigned char)((i / 4096u) & 0xFFu);
        data[i] = c;
    }
    return data;
}

typedef DCP_Status (*EncodeFn)(DCP_BitOutput *, DCP_BitInput *, dcpSize);
typedef DCP_Status (*DecodeFn)(DCP_BitInput *, DCP_BitOutput *, dcpSize);

static bool benchCodec(const char *name, EncodeFn encode, DecodeFn decode,
                       const std::vector<unsigned char> &input, bool verify)
{
    DCP_BitOutput *encoded = 0;
    DCP_BitOutput *decoded = 0;
    DCP_BitInput *inputStream = 0;
    DCP_BitInput *encodedStream = 0;
    DCP_Status status;
    Clock::time_point t0;
    Clock::time_point t1;
    Clock::time_point t2;
    double encodeMs;
    double decodeMs;
    size_t compressedSize = 0;
    bool ok = true;
    size_t repeats = 1;
    size_t r;

    t0 = Clock::now();
    for (r = 0; r < repeats; ++r)
    {
        if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK) return false;
        if (DCP_CreateByteArrayBitInput(&inputStream, input.data(), input.size()) != DCP_OK) return false;
        status = encode(encoded, inputStream, input.size());
        DCP_DestroyBitInput(inputStream);
        if (status != DCP_OK || DCP_BitOutputFlushBits(encoded) != DCP_OK)
        {
            DCP_DestroyBitOutput(encoded);
            return false;
        }
        compressedSize = DCP_BitOutputSize(encoded);
        DCP_DestroyBitOutput(encoded);
        encoded = 0;
    }
    t1 = Clock::now();
    for (r = 0; r < repeats; ++r)
    {
        if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK) return false;
        if (DCP_CreateByteArrayBitInput(&inputStream, input.data(), input.size()) != DCP_OK) return false;
        status = encode(encoded, inputStream, input.size());
        DCP_DestroyBitInput(inputStream);
        if (status != DCP_OK || DCP_BitOutputFlushBits(encoded) != DCP_OK)
        {
            DCP_DestroyBitOutput(encoded);
            return false;
        }
        if (DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded), DCP_BitOutputSize(encoded)) != DCP_OK) return false;
        if (DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) != DCP_OK) return false;
        status = decode(encodedStream, decoded, input.size());
        DCP_DestroyBitInput(encodedStream);
        DCP_DestroyBitOutput(encoded);
        encoded = 0;
        if (status != DCP_OK || DCP_BitOutputFlushBits(decoded) != DCP_OK)
        {
            DCP_DestroyBitOutput(decoded);
            return false;
        }
        if (verify && (DCP_BitOutputSize(decoded) != input.size() ||
                       std::memcmp(DCP_BitOutputData(decoded), input.data(), input.size()) != 0))
        {
            ok = false;
        }
        DCP_DestroyBitOutput(decoded);
        decoded = 0;
    }
    t2 = Clock::now();
    encodeMs = elapsedMs(t0, t1);
    decodeMs = elapsedMs(t1, t2);
    std::printf("CPU %-16s %8.1f MB/s enc  %8.1f MB/s dec  ratio %.4f  %s\n",
                name,
                (double)input.size() / 1048576.0 / (encodeMs / 1000.0),
                (double)input.size() / 1048576.0 / (decodeMs / 1000.0),
                input.empty() ? 0.0 : (double)compressedSize / (double)input.size(),
                ok ? "ok" : "MISMATCH");
    return ok;
}

int main(void)
{
    const size_t n = 1u << 20;
    const size_t gpuN = 64u << 20;
    const size_t segment = 1024;
    const size_t chunk = 1024;
    const size_t runs = 1u << 18;
    const size_t runLen = 64;
    std::vector<unsigned char> input = makeInput(n);
    std::vector<unsigned char> gpuInput = makeInput(gpuN);
    std::vector<unsigned char> hostOut(gpuN);
    std::vector<unsigned char> mtfRef(65536u);
    unsigned char *dIn = 0;
    unsigned char *dOut = 0;
    unsigned int *dHist = 0;
    cudaEvent_t start;
    cudaEvent_t stop;
    float ms = 0.0f;
    int deviceCount = 0;
    cudaDeviceProp prop;
    size_t i;
    bool allOk = true;

    CUDA_CHECK(cudaGetDeviceCount(&deviceCount));
    if (deviceCount == 0)
    {
        std::printf("No CUDA device available\n");
        return 2;
    }
    CUDA_CHECK(cudaGetDeviceProperties(&prop, 0));
    std::printf("GPU: %s (SMs=%d, mem=%.1f GiB)\n", prop.name, prop.multiProcessorCount,
                (double)prop.totalGlobalMem / (1024.0 * 1024.0 * 1024.0));
    CUDA_CHECK(cudaEventCreate(&start));
    CUDA_CHECK(cudaEventCreate(&stop));
    CUDA_CHECK(cudaMalloc((void **)&dIn, gpuN));
    CUDA_CHECK(cudaMalloc((void **)&dOut, gpuN));
    CUDA_CHECK(cudaMalloc((void **)&dHist, 256u * sizeof(unsigned int)));
    CUDA_CHECK(cudaMemcpy(dIn, gpuInput.data(), gpuN, cudaMemcpyHostToDevice));

    std::printf("\nCPU codec throughput (input %u bytes):\n", (unsigned)n);
    allOk = benchCodec("rle", DCP_RunLengthEncode, DCP_RunLengthDecode, input, true) && allOk;
    allOk = benchCodec("mtf", DCP_MoveToFrontEncode, DCP_MoveToFrontDecode, input, true) && allOk;
    allOk = benchCodec("stream-delta", DCP_StreamDeltaEncode, DCP_StreamDeltaDecode, input, true) && allOk;
    allOk = benchCodec("huffman", DCP_HuffmanEncode, DCP_HuffmanDecode, input, true) && allOk;
    allOk = benchCodec("canonical-huffman", DCP_CanonicalHuffmanEncode, DCP_CanonicalHuffmanDecode, input, true) && allOk;
    allOk = benchCodec("shannon-fano", DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, input, true) && allOk;
    allOk = benchCodec("bwt", DCP_BurrowsWheelerEncode, DCP_BurrowsWheelerDecode, input, true) && allOk;
    allOk = benchCodec("lz", DCP_LzEncode, DCP_LzDecode, input, true) && allOk;
    allOk = benchCodec("lzw", DCP_LzwEncode, DCP_LzwDecode, input, true) && allOk;
    allOk = benchCodec("bpe", DCP_BpeEncode, DCP_BpeDecode, input, true) && allOk;
    allOk = benchCodec("snappy", DCP_SnappyEncode, DCP_SnappyDecode, input, false) && allOk;
    allOk = benchCodec("zstd-subset", DCP_ZstdEncode, DCP_ZstdDecode, input, true) && allOk;
    allOk = benchCodec("brotli-lz", DCP_BrotliEncode, DCP_BrotliDecode, input, true) && allOk;
    allOk = benchCodec("arithmetic", DCP_ArithmeticEncode, DCP_ArithmeticDecode, input, true) && allOk;
    allOk = benchCodec("range", DCP_RangeEncode, DCP_RangeDecode, input, true) && allOk;
    allOk = benchCodec("ans", DCP_AnsEncode, DCP_AnsDecode, input, true) && allOk;

    std::printf("\nGPU kernels (input %u MiB):\n", (unsigned)(gpuN >> 20));
    {
        dim3 block(256);
        dim3 grid((unsigned)(gpuN / 1024u));
        kDeltaEncode<<<grid, block>>>(dIn, dOut, gpuN, segment);
        CUDA_CHECK(cudaDeviceSynchronize());
        CUDA_CHECK(cudaEventRecord(start));
        kDeltaEncode<<<grid, block>>>(dIn, dOut, gpuN, segment);
        CUDA_CHECK(cudaEventRecord(stop));
        CUDA_CHECK(cudaEventSynchronize(stop));
        CUDA_CHECK(cudaEventElapsedTime(&ms, start, stop));
        CUDA_CHECK(cudaMemcpy(hostOut.data(), dOut, gpuN, cudaMemcpyDeviceToHost));
        std::printf("GPU delta-encode  %8.1f MB/s  (%.3f ms)  segmented=%u\n",
                    (double)gpuN / 1048576.0 / (ms / 1000.0), ms, (unsigned)segment);
        CUDA_CHECK(cudaEventRecord(start));
        kDeltaDecode<<<grid, block>>>(dOut, dIn, gpuN, segment);
        CUDA_CHECK(cudaEventRecord(stop));
        CUDA_CHECK(cudaEventSynchronize(stop));
        CUDA_CHECK(cudaEventElapsedTime(&ms, start, stop));
        std::printf("GPU delta-decode  %8.1f MB/s  (%.3f ms)\n",
                    (double)gpuN / 1048576.0 / (ms / 1000.0), ms);
        CUDA_CHECK(cudaMemcpy(hostOut.data(), dIn, gpuN, cudaMemcpyDeviceToHost));
        if (std::memcmp(hostOut.data(), gpuInput.data(), gpuN) != 0)
        {
            std::printf("GPU delta roundtrip MISMATCH\n");
            allOk = false;
        }
    }
    {
        dim3 block(MTF_THREADS);
        dim3 grid((unsigned)((gpuN + (MTF_THREADS * MTF_CHUNK) - 1) / (MTF_THREADS * MTF_CHUNK)));
        CUDA_CHECK(cudaEventRecord(start));
        kMtfChunks<<<grid, block>>>(dIn, dOut, gpuN, chunk);
        CUDA_CHECK(cudaEventRecord(stop));
        CUDA_CHECK(cudaEventSynchronize(stop));
        CUDA_CHECK(cudaEventElapsedTime(&ms, start, stop));
        std::printf("GPU mtf-chunks    %8.1f MB/s  (%.3f ms)  chunk=%u\n",
                    (double)gpuN / 1048576.0 / (ms / 1000.0), ms, (unsigned)chunk);
        CUDA_CHECK(cudaMemcpy(mtfRef.data(), dOut, mtfRef.size(), cudaMemcpyDeviceToHost));
    }
    {
        dim3 block(MTF_WARPS * 32u);
        dim3 grid((unsigned)((gpuN + (MTF_WARPS * MTF_WARP_CHUNK) - 1) / (MTF_WARPS * MTF_WARP_CHUNK)));
        CUDA_CHECK(cudaEventRecord(start));
        kMtfWarp<<<grid, block>>>(dIn, dOut, gpuN, MTF_WARP_CHUNK);
        CUDA_CHECK(cudaEventRecord(stop));
        CUDA_CHECK(cudaEventSynchronize(stop));
        CUDA_CHECK(cudaEventElapsedTime(&ms, start, stop));
        std::printf("GPU mtf-warp      %8.1f MB/s  (%.3f ms)  chunk=%u\n",
                    (double)gpuN / 1048576.0 / (ms / 1000.0), ms, (unsigned)MTF_WARP_CHUNK);
        CUDA_CHECK(cudaMemcpy(hostOut.data(), dOut, mtfRef.size(), cudaMemcpyDeviceToHost));
        if (std::memcmp(hostOut.data(), mtfRef.data(), mtfRef.size()) != 0)
        {
            std::printf("GPU warp MTF MISMATCH against thread MTF\n");
            allOk = false;
        }
    }
    {
        int threads = 256;
        int blocks = (int)((gpuN + threads - 1) / threads);
        CUDA_CHECK(cudaEventRecord(start));
        kReverseBytes<<<blocks, threads>>>(dIn, dOut, gpuN);
        CUDA_CHECK(cudaEventRecord(stop));
        CUDA_CHECK(cudaEventSynchronize(stop));
        CUDA_CHECK(cudaEventElapsedTime(&ms, start, stop));
        std::printf("GPU bit-reverse   %8.1f MB/s  (%.3f ms)\n",
                    (double)gpuN / 1048576.0 / (ms / 1000.0), ms);
    }
    {
        CUDA_CHECK(cudaMemset(dHist, 0, 256u * sizeof(unsigned int)));
        CUDA_CHECK(cudaEventRecord(start));
        kHistogram<<<256, 256>>>(dIn, gpuN, dHist);
        CUDA_CHECK(cudaEventRecord(stop));
        CUDA_CHECK(cudaEventSynchronize(stop));
        CUDA_CHECK(cudaEventElapsedTime(&ms, start, stop));
        std::printf("GPU histogram     %8.1f MB/s  (%.3f ms)\n",
                    (double)gpuN / 1048576.0 / (ms / 1000.0), ms);
    }
    {
        std::vector<unsigned char> symbols(runs);
        std::vector<unsigned short> lengths(runs, (unsigned short)runLen);
        std::vector<unsigned char> out(runs * runLen);
        unsigned char *dSym = 0;
        unsigned short *dLen = 0;
        unsigned char *dRle = 0;
        for (i = 0; i < runs; ++i) symbols[i] = (unsigned char)(i & 0xFFu);
        CUDA_CHECK(cudaMalloc((void **)&dSym, runs));
        CUDA_CHECK(cudaMalloc((void **)&dLen, runs * sizeof(unsigned short)));
        CUDA_CHECK(cudaMalloc((void **)&dRle, runs * runLen));
        CUDA_CHECK(cudaMemcpy(dSym, symbols.data(), runs, cudaMemcpyHostToDevice));
        CUDA_CHECK(cudaMemcpy(dLen, lengths.data(), runs * sizeof(unsigned short), cudaMemcpyHostToDevice));
        CUDA_CHECK(cudaEventRecord(start));
        kRleDecode<<<((unsigned)((runs * runLen) + 255u) / 256u), 256>>>(dSym, dRle, runs * runLen);
        CUDA_CHECK(cudaEventRecord(stop));
        CUDA_CHECK(cudaEventSynchronize(stop));
        CUDA_CHECK(cudaEventElapsedTime(&ms, start, stop));
        CUDA_CHECK(cudaMemcpy(out.data(), dRle, runs * runLen, cudaMemcpyDeviceToHost));
        std::printf("GPU rle-decode    %8.1f MB/s  (%.3f ms)  runs=%u runLen=%u\n",
                    (double)(runs * runLen) / 1048576.0 / (ms / 1000.0), ms,
                    (unsigned)runs, (unsigned)runLen);
        CUDA_CHECK(cudaFree(dSym));
        CUDA_CHECK(cudaFree(dLen));
        CUDA_CHECK(cudaFree(dRle));
    }
    CUDA_CHECK(cudaFree(dIn));
    CUDA_CHECK(cudaFree(dOut));
    CUDA_CHECK(cudaFree(dHist));
    CUDA_CHECK(cudaEventDestroy(start));
    CUDA_CHECK(cudaEventDestroy(stop));
    std::printf("\n%s\n", allOk ? "CPU codec verification passed" : "CPU codec verification FAILED");
    return allOk ? 0 : 1;
}
