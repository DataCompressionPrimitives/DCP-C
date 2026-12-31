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
#include "util/bit_util.h"
#include "util/zigzag.h"
#include "primitives/boolean.h"
#include "primitives/unsigned_integer.h"
#include "primitives/integer.h"
#include "primitives/unary_integer.h"
#include "primitives/elias_gamma.h"
#include "primitives/elias_delta.h"
#include "primitives/elias_omega.h"
#include "primitives/golomb.h"
#include "primitives/gamma_golomb.h"
#include "primitives/rice.h"
#include "primitives/exponential_golomb.h"
#include "primitives/adaptive_rice.h"
#include "primitives/base128_varint.h"

#define DCP_VERSION_MAJOR 0
#define DCP_VERSION_MINOR 1
#define DCP_VERSION_PATCH 0
#define DCP_VERSION_STRING "0.1.0"

DCP_BEGIN_EXTERN_C

DCP_API const char *DCP_VersionString(void);

DCP_END_EXTERN_C

#endif
