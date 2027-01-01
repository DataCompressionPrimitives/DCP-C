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

typedef struct DCP_TTCore
{
    dcpSize leftRank;
    dcpSize physicalSize;
    dcpSize rightRank;
    double *values;
    const DCP_Allocator *allocator;
} DCP_TTCore;

DCP_Status DCP_TensorTrainCoreInit(DCP_TTCore *core, dcpSize leftRank, dcpSize physicalSize,
                                   dcpSize rightRank, const double *values,
                                   const DCP_Allocator *allocator);
void DCP_TensorTrainCoreDestroy(DCP_TTCore *core);
DCP_Status DCP_TensorTrainCoreGet(const DCP_TTCore *core, dcpSize left, dcpSize physical,
                                  dcpSize right, double *value);
DCP_Status DCP_TensorTrainPack(DCP_BitOutput *output, const DCP_TTCore *cores, dcpSize coreCount);
DCP_Status DCP_TensorTrainUnpack(DCP_BitInput *input, DCP_TTCore **coresOut, dcpSize *coreCountOut,
                                 const DCP_Allocator *allocator);
void DCP_TensorTrainCoresDestroy(DCP_TTCore *cores, dcpSize coreCount);
DCP_Status DCP_TensorTrainContract(const DCP_TTCore *cores, dcpSize coreCount, double *valuesOut,
                                   dcpSize capacity, dcpSize *countOut);
DCP_Status DCP_TensorTrainContractAt(const DCP_TTCore *cores, dcpSize coreCount,
                                     const dcpSize *coordinates, double *valueOut);

DCP_END_EXTERN_C

#endif
