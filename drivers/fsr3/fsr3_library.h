/**************************************************************************/
/*  fsr3_library.h                                                        */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#ifdef FSR3_ENABLED

#include "core/string/ustring.h"
#include "ffx_api.h"
#include "ffx_upscale.h"

// AMD FSR Upscaling (FSR 4.1.2 / 3.1.6 / 2, whichever the FidelityFX API
// selects as the newest available on this GPU), loaded at run time from
// amd_fidelityfx_loader_vk.dll and amd_fidelityfx_upscaler_vk.dll of FidelityFX
// SDK 2.4.0. Those are shipped beside the executable (or in the project folder
// for the editor). Without them, or on a GPU no provider supports, the Vulkan
// driver reports no SUPPORTS_FSR3 and Viewport's FSR3 mode falls back to FSR 2.
//
// The signed DLLs are under AMD's binary redistribution licence; the API
// headers in thirdparty/amd-fsr3 are MIT. Both notices ship with the game.
// The library stays loaded until the process ends.
class FSR3Library {
	void *library = nullptr;
	bool load_attempted = false;
	String loaded_path;

	static FSR3Library singleton;

	void *_get_proc(const char *p_name) const;

public:
	PfnFfxCreateContext CreateContext = nullptr;
	PfnFfxDestroyContext DestroyContext = nullptr;
	PfnFfxConfigure Configure = nullptr;
	PfnFfxQuery Query = nullptr;
	PfnFfxDispatch Dispatch = nullptr;

	// Loads amd_fidelityfx_loader_vk.dll once; false if it is missing or lacks
	// one of the five FidelityFX API functions.
	static bool load();
	static FSR3Library &get() { return singleton; }

	template <typename T>
	bool get_proc(T &r_function, const char *p_name) const {
		r_function = reinterpret_cast<T>(_get_proc(p_name));
		return r_function != nullptr;
	}

	String get_loaded_path() const { return loaded_path; }
	static const char *result_to_string(ffxReturnCode_t p_result);
};

#endif // FSR3_ENABLED
