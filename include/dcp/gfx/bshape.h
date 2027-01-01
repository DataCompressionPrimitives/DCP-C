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
/**
 * @brief Checks that a blendshape mask satisfies exclusive groups.
 * @param mask Blendshape mask to validate.
 * @param exclusiveGroups Array of exclusive index groups.
 * @param groupLengths Length of each exclusive group.
 * @param groupCount Number of exclusive groups.
 * @param valid Receives DCP_TRUE when valid.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BlendshapeMaskIsValid(dcpI32 mask, const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpBool *valid);
/**
 * @brief Returns a mask with conflicting blendshape bits cleared.
 * @param mask Blendshape mask to enforce.
 * @param exclusiveGroups Array of exclusive index groups.
 * @param groupLengths Length of each exclusive group.
 * @param groupCount Number of exclusive groups.
 * @param enforced Receives the enforced mask.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BlendshapeMaskEnforce(dcpI32 mask, const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpI32 *enforced);
/**
 * @brief Combines two masks and enforces exclusive groups.
 * @param firstMask First blendshape mask.
 * @param secondMask Second blendshape mask.
 * @param exclusiveGroups Array of exclusive index groups.
 * @param groupLengths Length of each exclusive group.
 * @param groupCount Number of exclusive groups.
 * @param combined Receives the combined mask.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BlendshapeMaskCombine(dcpI32 firstMask, dcpI32 secondMask,
                                     const dcpI32 *const *exclusiveGroups,
                                     const dcpSize *groupLengths, dcpSize groupCount,
                                     dcpI32 *combined);

DCP_END_EXTERN_C

#endif
