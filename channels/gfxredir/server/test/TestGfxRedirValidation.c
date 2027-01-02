/* SPDX-License-Identifier: Apache-2.0 */
#include "../gfxredir_validation.h"
#include <stdlib.h>

int TestGfxRedirValidation(int argc, char** argv)
{
	(void)argc;
	(void)argv;
	if (!gfxredir_valid_buffer_extent(0, 400, 100, 20) ||
	    !gfxredir_valid_buffer_extent(UINT64_MAX - 4, 4, 1, 1) ||
	    gfxredir_valid_buffer_extent(UINT64_MAX - 3, 4, 1, 1) ||
	    gfxredir_valid_buffer_extent(0, 399, 100, 20) ||
	    gfxredir_valid_buffer_extent(0, UINT32_MAX, UINT32_MAX, 1) ||
	    gfxredir_valid_buffer_extent(0, 4, 0, 1) ||
	    gfxredir_valid_buffer_extent(0, 4, 1, 0) ||
	    gfxredir_valid_section_length(0) ||
	    !gfxredir_valid_section_length((UINT32_MAX - 28U) / 2U) ||
	    gfxredir_valid_section_length((UINT32_MAX - 28U) / 2U + 1))
		return EXIT_FAILURE;
	return EXIT_SUCCESS;
}
