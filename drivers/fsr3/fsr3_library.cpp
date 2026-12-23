/**************************************************************************/
/*  fsr3_library.cpp                                                      */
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

#include "fsr3_library.h"

#ifdef FSR3_ENABLED

#include "core/config/project_settings.h"
#include "core/io/file_access.h"
#include "core/os/os.h"
#include "core/string/print_string.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

FSR3Library FSR3Library::singleton;

void *FSR3Library::_get_proc(const char *p_name) const {
	if (library == nullptr) {
		return nullptr;
	}
	return (void *)GetProcAddress((HMODULE)library, p_name);
}

bool FSR3Library::load() {
	FSR3Library &lib = singleton;
	if (lib.load_attempted) {
		return lib.library != nullptr;
	}
	lib.load_attempted = true;

	// Beside the executable (exported games and the editor), then in the
	// project's folder (runs with --path), then the usual DLL search path.
	// The loader looks for amd_fidelityfx_upscaler_vk.dll in the executable's
	// folder and in its own folder.
	const String loader_name = "amd_fidelityfx_loader_vk.dll";
	Vector<String> candidates;
	candidates.push_back(OS::get_singleton()->get_executable_path().get_base_dir().path_join(loader_name));
	if (ProjectSettings::get_singleton() != nullptr && !ProjectSettings::get_singleton()->get_resource_path().is_empty()) {
		candidates.push_back(ProjectSettings::get_singleton()->get_resource_path().path_join(loader_name));
	}
	candidates.push_back(loader_name);

	for (const String &candidate : candidates) {
		if (candidate.is_absolute_path() && !FileAccess::exists(candidate)) {
			continue;
		}
		HMODULE module = LoadLibraryW((LPCWSTR)candidate.replace_char('/', '\\').utf16().get_data());
		if (module != nullptr) {
			lib.library = (void *)module;
			lib.loaded_path = candidate;
			break;
		}
	}
	if (lib.library == nullptr) {
		print_verbose("FSR3: amd_fidelityfx_loader_vk.dll not found, FSR upscaling is unavailable.");
		return false;
	}

	bool ok = true;
	ok &= lib.get_proc(lib.CreateContext, "ffxCreateContext");
	ok &= lib.get_proc(lib.DestroyContext, "ffxDestroyContext");
	ok &= lib.get_proc(lib.Configure, "ffxConfigure");
	ok &= lib.get_proc(lib.Query, "ffxQuery");
	ok &= lib.get_proc(lib.Dispatch, "ffxDispatch");
	if (!ok) {
		WARN_PRINT(vformat("FSR3: %s lacks functions this engine needs; FSR upscaling is unavailable.", lib.loaded_path));
		lib.CreateContext = nullptr;
		lib.DestroyContext = nullptr;
		lib.Configure = nullptr;
		lib.Query = nullptr;
		lib.Dispatch = nullptr;
		FreeLibrary((HMODULE)lib.library);
		lib.library = nullptr;
		return false;
	}

	print_verbose(vformat("FSR3: loaded %s.", lib.loaded_path));
	return true;
}

const char *FSR3Library::result_to_string(ffxReturnCode_t p_result) {
	switch (p_result) {
		case FFX_API_RETURN_OK:
			return "OK";
		case FFX_API_RETURN_ERROR:
			return "ERROR";
		case FFX_API_RETURN_ERROR_UNKNOWN_DESCTYPE:
			return "ERROR_UNKNOWN_DESCTYPE";
		case FFX_API_RETURN_ERROR_RUNTIME_ERROR:
			return "ERROR_RUNTIME_ERROR";
		case FFX_API_RETURN_NO_PROVIDER:
			return "NO_PROVIDER";
		case FFX_API_RETURN_ERROR_MEMORY:
			return "ERROR_MEMORY";
		case FFX_API_RETURN_ERROR_PARAMETER:
			return "ERROR_PARAMETER";
		case FFX_API_RETURN_PROVIDER_NO_SUPPORT_NEW_DESCTYPE:
			return "PROVIDER_NO_SUPPORT_NEW_DESCTYPE";
		default:
			return "ERROR_UNKNOWN";
	}
}

#endif // FSR3_ENABLED
