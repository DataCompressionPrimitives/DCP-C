/*!
 * @file dcp/loss/hll.h
 * @brief HyperLogLog cardinality sketch.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_HLL_H
#define DCP_LOSS_HLL_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque HyperLogLog cardinality sketch.
 */
typedef struct DCP_HyperLogLog DCP_HyperLogLog;

/**
 * @brief Creates a HyperLogLog cardinality sketch.
 * @param out Receives the new sketch.
 * @param precision Precision parameter.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HyperLogLogCreate(DCP_HyperLogLog **out, dcpSize precision,
                                 const DCP_Allocator *allocator);
/**
 * @brief Destroys a HyperLogLog sketch.
 * @param sketch Sketch to destroy.
 */
void DCP_HyperLogLogDestroy(DCP_HyperLogLog *sketch);
/**
 * @brief Inserts a value into a HyperLogLog sketch.
 * @param sketch Sketch to modify.
 * @param value Value to insert.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HyperLogLogAdd(DCP_HyperLogLog *sketch, dcpI64 value);
/**
 * @brief Estimates the distinct cardinality of a HyperLogLog sketch.
 * @param sketch Sketch to query.
 * @param estimate Receives the estimated cardinality.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HyperLogLogEstimate(const DCP_HyperLogLog *sketch, double *estimate);
/**
 * @brief Writes a HyperLogLog sketch to a bit output.
 * @param sketch Sketch to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HyperLogLogWrite(const DCP_HyperLogLog *sketch, DCP_BitOutput *output);
/**
 * @brief Reads a HyperLogLog sketch from a bit input.
 * @param out Receives the decoded sketch.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HyperLogLogRead(DCP_HyperLogLog **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator);
/**
 * @brief Returns the precision parameter of a sketch.
 * @param sketch Sketch to inspect.
 * @param precision Receives the precision.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HyperLogLogPrecision(const DCP_HyperLogLog *sketch, dcpSize *precision);
/**
 * @brief Copies the register array of a sketch.
 * @param sketch Sketch to inspect.
 * @param registers Receives the register values.
 * @param capacity Capacity of the registers array.
 * @param registerCount Receives the number of registers.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HyperLogLogRegisters(const DCP_HyperLogLog *sketch, dcpU8 *registers,
                                    dcpSize capacity, dcpSize *registerCount);

DCP_END_EXTERN_C

#endif
