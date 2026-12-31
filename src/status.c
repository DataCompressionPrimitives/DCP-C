#include "dcp/dcp_status.h"

const char *DCP_StatusString(DCP_Status status)
{
    switch (status)
    {
    case DCP_OK:
        return "ok";
    case DCP_ERROR_INVALID_ARGUMENT:
        return "invalid argument";
    case DCP_ERROR_OUT_OF_MEMORY:
        return "out of memory";
    case DCP_ERROR_TRUNCATED_INPUT:
        return "truncated input";
    case DCP_ERROR_MALFORMED_INPUT:
        return "malformed input";
    case DCP_ERROR_OVERFLOW:
        return "overflow";
    case DCP_ERROR_BUFFER_TOO_SMALL:
        return "buffer too small";
    case DCP_ERROR_UNSUPPORTED:
        return "unsupported";
    case DCP_ERROR_INTERNAL:
        return "internal error";
    default:
        return "unknown status";
    }
}
