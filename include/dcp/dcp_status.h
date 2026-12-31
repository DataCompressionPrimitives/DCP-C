#ifndef DCP_STATUS_H
#define DCP_STATUS_H

#include "dcp_types.h"

DCP_BEGIN_EXTERN_C

typedef enum DCP_Status
{
    DCP_OK = 0,
    DCP_ERROR_INVALID_ARGUMENT = 1,
    DCP_ERROR_OUT_OF_MEMORY = 2,
    DCP_ERROR_TRUNCATED_INPUT = 3,
    DCP_ERROR_MALFORMED_INPUT = 4,
    DCP_ERROR_OVERFLOW = 5,
    DCP_ERROR_BUFFER_TOO_SMALL = 6,
    DCP_ERROR_UNSUPPORTED = 7,
    DCP_ERROR_INTERNAL = 8
} DCP_Status;

DCP_API const char *DCP_StatusString(DCP_Status status);

DCP_END_EXTERN_C

#endif
