/* SPDX-License-Identifier: Apache-2.0 */
#ifndef GFXREDIR_VALIDATION_H
#define GFXREDIR_VALIDATION_H
#include <stdbool.h>
#include <stdint.h>

static inline bool gfxredir_valid_buffer_extent(uint64_t offset, uint32_t stride,
                                                uint32_t width, uint32_t height)
{
	if (!width || !height || (uint64_t)width * 4 > stride)
		return false;
	const uint64_t span = (uint64_t)stride * (height - 1) + (uint64_t)width * 4;
	return offset <= UINT64_MAX - span;
}

static inline bool gfxredir_valid_section_length(uint32_t count)
{
	/* Eight-byte PDU header, twenty-byte open-pool fixed payload. */
	return count != 0 && count <= (UINT32_MAX - 28U) / 2U;
}
#endif
