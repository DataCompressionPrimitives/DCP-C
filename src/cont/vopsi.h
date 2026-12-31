#ifndef DCP_CONT_INTERNAL_VOPS_H
#define DCP_CONT_INTERNAL_VOPS_H

#include "dcp/cont/vops.h"
#include "dcp/alloc.h"

DCP_Status dcpValueOpsValidate(const DCP_ValueOps *ops);
dcpSize dcpValueSlotSize(const DCP_ValueOps *ops);
DCP_Status dcpSelectAllocator(const DCP_Allocator *requested, const DCP_Allocator **selected);
DCP_Status dcpAllocateSlots(const DCP_Allocator *allocator, dcpSize slotSize, dcpSize count,
                            dcpU8 **out);
DCP_Status dcpValueCopy(const DCP_ValueOps *ops, void *destination, const void *source);
dcpBool dcpValueEquals(const DCP_ValueOps *ops, const void *left, const void *right);

#endif
