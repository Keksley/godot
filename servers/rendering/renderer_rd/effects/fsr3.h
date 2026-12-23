/**************************************************************************/
/*  fsr3.h                                                                */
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

#include "core/templates/local_vector.h"
#include "core/templates/paged_allocator.h"
#include "servers/rendering/rendering_device.h"

namespace RendererRD {

// One per render-buffer size (RenderBufferDataForwardClustered::ensure_fsr3).
struct FSR3Context {
	void *handle = nullptr; // FidelityFX API's ffxContext (or null if creation failed).
	Size2i render_size;
	Size2i output_size;
	bool reset = true; // Next frame starts a new history.
};

// AMD FSR Upscaling (FSR 4.1.2, FSR 3.1.6 or FSR 2, the newest provider the
// FidelityFX API 2.4.0 picks for this GPU) through the Vulkan loader DLL
// (drivers/fsr3), from the same inputs as FSR 2.2: linear HDR colour, reversed
// depth, motion vectors, jitter. Reactive/T&C masks are left empty for now:
// FSR 3.1 computes shading-change reactivity itself and FSR 4 needs no masks.
class FSR3Effect {
	struct CallbackArgs {
		FSR3Effect *owner = nullptr;
		FSR3Context *context = nullptr;
		RDD::FSR3ExecuteInfo info;

		static void free(CallbackArgs **p_args) {
			(*p_args)->owner->args_allocator.free(*p_args);
			*p_args = nullptr;
		}
	};

	PagedAllocator<CallbackArgs, true, 16> args_allocator;
	static void callback(RDD *p_driver, RDD::CommandBufferID p_command_buffer, CallbackArgs *p_userdata);

	// Contexts freed while the GPU may still run frames that use them.
	struct PendingFree {
		void *handle = nullptr;
		uint64_t frame = 0;
	};
	LocalVector<PendingFree> pending_free;
	void _free_pending(bool p_all);

public:
	struct Parameters {
		FSR3Context *context = nullptr;
		RID color; // Render resolution, linear HDR.
		RID depth; // Render resolution, reversed Z.
		RID velocity; // Render resolution, current to previous position, in UV.
		RID output; // Output size, a storage image.
		RID exposure; // Optional 1x1 exposure.
		Vector2 jitter; // Render pixels.
		float delta_time = 0.0f; // Seconds.
		float sharpness = 0.0f; // 0..1, 0 disables the sharpening pass.
		float z_near = 0.05f;
		float z_far = 4000.0f;
		float fovy = 1.0f; // Vertical FOV, radians.
	};

	FSR3Context *create_context(Size2i p_render_size, Size2i p_output_size);
	void free_context(FSR3Context *p_context);
	void upscale(const Parameters &p_params);

	~FSR3Effect();
};

} // namespace RendererRD

#endif // FSR3_ENABLED
