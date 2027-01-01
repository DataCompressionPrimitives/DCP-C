/*!
 * @file dcp/device.h
 * @brief Portable host/device and optional OpenMP parallel-loop qualifiers.
 * @ingroup dcp_core
 */

#ifndef DCP_DEVICE_H
#define DCP_DEVICE_H

#if defined(__CUDACC__) || defined(__HIPCC__)
/**
 * @brief Marks a function usable on host and device.
 */
#define DCP_HOST_DEVICE __host__ __device__
/**
 * @brief Marks a function usable on device only.
 */
#define DCP_DEVICE __device__
#else
/**
 * @brief Marks a function usable on host and device.
 */
#define DCP_HOST_DEVICE
/**
 * @brief Marks a function usable on device only.
 */
#define DCP_DEVICE
#endif

#if defined(_OPENMP)
#if defined(_MSC_VER)
/**
 * @brief Opens an OpenMP parallel for loop; empty in non-OpenMP builds.
 */
#define DCP_PARALLEL_FOR __pragma(omp parallel for)
/**
 * @brief Opens an OpenMP simd loop; empty in non-OpenMP builds.
 */
#define DCP_SIMD_FOR __pragma(omp simd)
#else
/**
 * @brief Opens an OpenMP parallel for loop; empty in non-OpenMP builds.
 */
#define DCP_PARALLEL_FOR _Pragma("omp parallel for")
/**
 * @brief Opens an OpenMP simd loop; empty in non-OpenMP builds.
 */
#define DCP_SIMD_FOR _Pragma("omp simd")
#endif
#else
/**
 * @brief Opens an OpenMP parallel for loop; empty in non-OpenMP builds.
 */
#define DCP_PARALLEL_FOR
/**
 * @brief Opens an OpenMP simd loop; empty in non-OpenMP builds.
 */
#define DCP_SIMD_FOR
#endif

#endif
