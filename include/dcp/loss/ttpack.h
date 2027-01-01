/*!
 * @file dcp/loss/ttpack.h
 * @brief Tensor-train core packing.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_TTPACK_H
#define DCP_LOSS_TTPACK_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Tensor-train core with ranks and values.
 */
typedef struct DCP_TTCore
{
    dcpSize leftRank;
    dcpSize physicalSize;
    dcpSize rightRank;
    double *values;
    const DCP_Allocator *allocator;
} DCP_TTCore;

/**
 * @brief Initializes a tensor-train core with copied values.
 * @param core Core to initialize.
 * @param leftRank Left rank.
 * @param physicalSize Physical dimension size.
 * @param rightRank Right rank.
 * @param values Coefficient values to copy.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TensorTrainCoreInit(DCP_TTCore *core, dcpSize leftRank, dcpSize physicalSize,
                                   dcpSize rightRank, const double *values,
                                   const DCP_Allocator *allocator);
/**
 * @brief Destroys a tensor-train core.
 * @param core Core to destroy.
 */
void DCP_TensorTrainCoreDestroy(DCP_TTCore *core);
/**
 * @brief Reads one entry of a tensor-train core.
 * @param core Core to read.
 * @param left Left rank index.
 * @param physical Physical index.
 * @param right Right rank index.
 * @param value Receives the coefficient.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TensorTrainCoreGet(const DCP_TTCore *core, dcpSize left, dcpSize physical,
                                  dcpSize right, double *value);
/**
 * @brief Packs tensor-train cores to a bit output.
 * @param output Destination bit output.
 * @param cores Array of cores to pack.
 * @param coreCount Number of cores.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TensorTrainPack(DCP_BitOutput *output, const DCP_TTCore *cores, dcpSize coreCount);
/**
 * @brief Unpacks tensor-train cores from a bit input.
 * @param input Source bit input.
 * @param coresOut Receives an allocated core array.
 * @param coreCountOut Receives the number of cores.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TensorTrainUnpack(DCP_BitInput *input, DCP_TTCore **coresOut, dcpSize *coreCountOut,
                                 const DCP_Allocator *allocator);
/**
 * @brief Destroys an array of tensor-train cores.
 * @param cores Core array to destroy.
 * @param coreCount Number of cores.
 */
void DCP_TensorTrainCoresDestroy(DCP_TTCore *cores, dcpSize coreCount);
/**
 * @brief Contracts tensor-train cores into a dense tensor.
 * @param cores Array of cores to contract.
 * @param coreCount Number of cores.
 * @param valuesOut Receives the dense tensor.
 * @param capacity Capacity of the valuesOut array.
 * @param countOut Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TensorTrainContract(const DCP_TTCore *cores, dcpSize coreCount, double *valuesOut,
                                   dcpSize capacity, dcpSize *countOut);
/**
 * @brief Contracts tensor-train cores at one coordinate.
 * @param cores Array of cores to contract.
 * @param coreCount Number of cores.
 * @param coordinates Coordinate for each core.
 * @param valueOut Receives the contracted value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TensorTrainContractAt(const DCP_TTCore *cores, dcpSize coreCount,
                                     const dcpSize *coordinates, double *valueOut);

DCP_END_EXTERN_C

#endif
