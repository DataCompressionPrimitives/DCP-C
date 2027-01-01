/*!
 * @file dcp/cont/vops.h
 * @brief Generic value operation callbacks used by containers.
 * @ingroup dcp_cont
 */

#ifndef DCP_CONT_VOPS_H
#define DCP_CONT_VOPS_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Callbacks for reading, writing, copying and comparing stored values.
 */
typedef struct DCP_ValueOps
{
    void *userData;
    dcpSize valueSize;
    DCP_Status (*read)(void *userData, DCP_BitInput *input, void *value);
    DCP_Status (*write)(void *userData, DCP_BitOutput *output, const void *value);
    DCP_Status (*copy)(void *userData, void *destination, const void *source);
    dcpBool (*equals)(void *userData, const void *left, const void *right);
} DCP_ValueOps;

DCP_END_EXTERN_C

#endif
