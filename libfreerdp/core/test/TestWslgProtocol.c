/* SPDX-License-Identifier: Apache-2.0 */
#include <winpr/crt.h>
#include <winpr/stream.h>
#include <winpr/wlog.h>
#include <freerdp/freerdp.h>
#include <freerdp/settings.h>

#include "../gcc.h"
#include "../mcs.h"
#include "../capabilities.h"

static BOOL test_gcc_case(rdpMcs* mcs, const BYTE* bytes, size_t size, BOOL valid,
                          BOOL suffix)
{
	wStream* data = Stream_New(nullptr, size);
	wStream* packet = Stream_New(nullptr, size + 128);
	BOOL ok = FALSE;
	if (!data || !packet)
		goto out;
	Stream_Write(data, bytes, size);
	if (!gcc_write_conference_create_request(packet, data))
		goto out;
	const size_t end = Stream_GetPosition(packet);
	if (suffix)
		Stream_Zero(packet, 8);
	Stream_SealLength(packet);
	if (!Stream_SetPosition(packet, 0))
		goto out;
	const BOOL result = gcc_read_conference_create_request(packet, mcs);
	ok = (result == valid) && (!result || (Stream_GetPosition(packet) == end));
out:
	Stream_Free(data, TRUE);
	Stream_Free(packet, TRUE);
	return ok;
}

static BOOL test_gcc(void)
{
	const BYTE unused[] = { 0x0c, 0xc0, 6, 0, 0, 0 };
	const BYTE padded[] = { 0x0c, 0xc0, 8, 0, 0, 0, 0, 0 };
	const BYTE unknown[] = { 0x0d, 0xc0, 8, 0, 1, 2, 3, 4 };
	const BYTE combined[] = { 0x0c, 0xc0, 6, 0, 0, 0, 0x0d, 0xc0, 5, 0, 7 };
	const BYTE shortUnused[] = { 0x0c, 0xc0, 5, 0, 0 };
	const BYTE shortHeader[] = { 0x0d, 0xc0, 4 };
	const BYTE shortPayload[] = { 0x0d, 0xc0, 8, 0, 1 };
	const BYTE invalidLength[] = { 0x0d, 0xc0, 3, 0 };
	const BYTE trailing[] = { 0x0d, 0xc0, 4, 0, 0 };
	rdpContext context = WINPR_C_ARRAY_INIT;
	context.settings = freerdp_settings_new(FREERDP_SETTINGS_SERVER_MODE);
	if (!context.settings)
		return FALSE;
	rdpMcs* mcs = mcs_new(&context);
	const BOOL ok = mcs &&
	                test_gcc_case(mcs, unused, sizeof(unused), TRUE, FALSE) &&
	                test_gcc_case(mcs, padded, sizeof(padded), TRUE, FALSE) &&
	                test_gcc_case(mcs, unknown, sizeof(unknown), TRUE, FALSE) &&
	                test_gcc_case(mcs, combined, sizeof(combined), TRUE, TRUE) &&
	                test_gcc_case(mcs, shortUnused, sizeof(shortUnused), FALSE, FALSE) &&
	                test_gcc_case(mcs, shortHeader, sizeof(shortHeader), FALSE, TRUE) &&
	                test_gcc_case(mcs, shortPayload, sizeof(shortPayload), FALSE, TRUE) &&
	                test_gcc_case(mcs, invalidLength, sizeof(invalidLength), FALSE, FALSE) &&
	                test_gcc_case(mcs, trailing, sizeof(trailing), FALSE, TRUE);
	if (mcs)
		mcs_free(mcs);
	freerdp_settings_free(context.settings);
	return ok;
}

static BOOL test_input(BOOL server)
{
	rdpSettings* settings = freerdp_settings_new(server ? FREERDP_SETTINGS_SERVER_MODE : 0);
	wStream* s = Stream_New(nullptr, 128);
	BOOL ok = FALSE;
	if (!settings || !s)
		goto out;
	if (freerdp_settings_get_uint32(settings, FreeRDP_RemoteWndSupportLevel) !=
	    WINDOW_LEVEL_SUPPORTED_EX)
		goto out;
	if (!freerdp_settings_set_uint32(settings, FreeRDP_KeyboardLayout, 0x452) ||
	    !freerdp_settings_set_uint32(settings, FreeRDP_KeyboardType, 4) ||
	    !freerdp_settings_set_uint32(settings, FreeRDP_KeyboardSubType, 1) ||
	    !freerdp_settings_set_uint32(settings, FreeRDP_KeyboardFunctionKey, 12))
		goto out;
	if (!rdp_write_input_capability_set(WLog_Get("TestWslgProtocol"), s, settings))
		goto out;
	if (Stream_GetPosition(s) != 88)
		goto out;
	Stream_SealLength(s);
	if (!Stream_SetPosition(s, 0))
		goto out;
	UINT16 type = 0;
	UINT16 length = 0;
	Stream_Read_UINT16(s, type);
	Stream_Read_UINT16(s, length);
	if (type != CAPSET_TYPE_INPUT || length != 88 || !Stream_SafeSeek(s, 4))
		goto out;
	const UINT32 expected[] = { 0x452, 4, 1, 12 };
	for (size_t i = 0; i < ARRAYSIZE(expected); i++)
	{
		UINT32 value = 0;
		Stream_Read_UINT32(s, value);
		if (value != (server ? 0 : expected[i]))
			goto out;
	}
	ok = TRUE;
out:
	Stream_Free(s, TRUE);
	freerdp_settings_free(settings);
	return ok;
}

int TestWslgProtocol(WINPR_ATTR_UNUSED int argc, WINPR_ATTR_UNUSED char* argv[])
{
	if (!test_gcc())
	{
		fprintf(stderr, "GCC framing regression\n");
		return -1;
	}
	if (!test_input(TRUE) || !test_input(FALSE))
	{
		fprintf(stderr, "Input capability or window support regression\n");
		return -1;
	}
	return 0;
}
