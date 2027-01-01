/*!
 * @file dcp/gfx/bshape.h
 * @brief Blendshape mask validation and enforcement.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_BSHAPE_H
#define DCP_GFX_BSHAPE_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * Mutual-exclusion validation and enforcement for 32-bit blendshape masks.
 * Valid masks and indices are non-negative with index in [0, 30] (bit 31 is
 * reserved).  Groups are arrays of index lists: exclusiveGroups[g] has
 * groupLengths[g] entries; every group must be non-empty with unique indices.
 * enforce keeps the first active index in each group's listed order and
 * clears the remaining conflicting active bits, matching the Java reference.
 */
DCP_Status DCP_BlendshapeMaskIsValid(dcpI32 mask, const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpBool *valid);
DCP_Status DCP_BlendshapeMaskEnforce(dcpI32 mask, const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpI32 *enforced);
DCP_Status DCP_BlendshapeMaskCombine(dcpI32 firstMask, dcpI32 secondMask,
                                     const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpI32 *combined);

DCP_END_EXTERN_C

#endif
