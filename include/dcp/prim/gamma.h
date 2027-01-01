/*!
 * @file dcp/prim/gamma.h
 * @brief Gamma/Golomb integer code variant.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_GAMMA_GOLOMB_H
#define DCP_PRIMITIVES_GAMMA_GOLOMB_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_GammaGolombIntegerRead(DCP_BitInput *input, dcpU64 parameter, dcpU64 *value);
DCP_Status DCP_GammaGolombIntegerWrite(DCP_BitOutput *output, dcpU64 parameter, dcpU64 value);
DCP_Status DCP_GammaGolombIntegerSize(dcpU64 value, dcpU64 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
