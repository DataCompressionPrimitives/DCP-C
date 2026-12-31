#ifndef DCP_H
#define DCP_H

#include "dcp_types.h"
#include "dcp_status.h"
#include "dcp_allocator.h"
#include "io/bit_input.h"
#include "io/bit_output.h"
#include "io/byte_array.h"
#include "io/stream.h"
#include "io/metrics.h"

#define DCP_VERSION_MAJOR 0
#define DCP_VERSION_MINOR 1
#define DCP_VERSION_PATCH 0
#define DCP_VERSION_STRING "0.1.0"

DCP_BEGIN_EXTERN_C

DCP_API const char *DCP_VersionString(void);

DCP_END_EXTERN_C

#endif
