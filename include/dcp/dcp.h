#ifndef DCP_H
#define DCP_H

#include "types.h"
#include "status.h"
#include "alloc.h"
#include "io/bitin.h"
#include "io/bitout.h"
#include "io/bytearr.h"
#include "io/stream.h"
#include "io/metrics.h"
#include "util/bitutil.h"
#include "util/zigzag.h"
#include "prim/boolean.h"
#include "prim/unsigned.h"
#include "prim/integer.h"
#include "prim/unary.h"
#include "prim/elias/gamma.h"
#include "prim/elias/delta.h"
#include "prim/elias/omega.h"
#include "prim/golomb.h"
#include "prim/gamma.h"
#include "prim/rice.h"
#include "prim/exp.h"
#include "prim/adaptive.h"
#include "prim/varint.h"
#include "prim/fib.h"
#include "prim/evenrode.h"
#include "prim/leven.h"
#include "prim/comma.h"
#include "prim/taboo.h"
#include "prim/escape.h"
#include "prim/startstp.h"
#include "prim/boldi.h"
#include "codes/rle.h"
#include "codes/mtf.h"
#include "codes/sdelta.h"
#include "codes/delta.h"

#define DCP_VERSION_MAJOR 0
#define DCP_VERSION_MINOR 3
#define DCP_VERSION_PATCH 0
#define DCP_VERSION_STRING "0.3.0"

DCP_BEGIN_EXTERN_C

DCP_API const char *DCP_VersionString(void);

DCP_END_EXTERN_C

#endif
