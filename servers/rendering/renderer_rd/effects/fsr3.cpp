/**************************************************************************/
/*  fsr3.cpp                                                              */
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

#include "fsr3.h"

#ifdef FSR3_ENABLED

using namespace RendererRD;

FSR3Context *FSR3Effect::create_context(Size2i p_render_size, Size2i p_output_size) {
	_free_pending(false);

	RDD::FSR3ContextCreateInfo info;
	info.render_size = p_render_size;
	info.output_size = p_output_size;

	FSR3Context *context = memnew(FSR3Context);
	context->render_size = p_render_size;
	context->output_size = p_output_size;
	context->handle = RD::get_singleton()->get_device_driver()->fsr3_context_create(info);
	ERR_FAIL_NULL_V_MSG(context->handle, context, "FSR: the context could not be created; the 3D image will not be upscaled.");
	return context;
}

void FSR3Effect::free_context(FSR3Context *p_context) {
	if (p_context->handle != nullptr) {
		pending_free.push_back({ p_context->handle, RD::get_singleton()->get_frames_drawn() });
	}
	memdelete(p_context);
}

void FSR3Effect::_free_pending(bool p_all) {
	RenderingDevice *rd = RD::get_singleton();
	uint64_t frames_drawn = rd->get_frames_drawn();
	uint64_t frame_delay = rd->get_frame_delay();
	for (uint32_t i = 0; i < pending_free.size();) {
		if (p_all || frames_drawn > pending_free[i].frame + frame_delay) {
			rd->get_device_driver()->fsr3_context_free(pending_free[i].handle);
			pending_free.remove_at_unordered(i);
		} else {
			i++;
		}
	}
}

void FSR3Effect::upscale(const Parameters &p_params) {
	_free_pending(false);
	if (p_params.context == nullptr || p_params.context->handle == nullptr) {
		return;
	}

	RenderingDevice *rd = RD::get_singleton();
	CallbackArgs *args = args_allocator.alloc();
	args->owner = this;
	args->context = p_params.context;
	RDD::FSR3ExecuteInfo &info = args->info;
	info = RDD::FSR3ExecuteInfo();
	info.color = rd->texture_get_driver_id(p_params.color);
	info.depth = rd->texture_get_driver_id(p_params.depth);
	info.velocity = rd->texture_get_driver_id(p_params.velocity);
	info.output = rd->texture_get_driver_id(p_params.output);
	if (p_params.exposure.is_valid()) {
		info.exposure = rd->texture_get_driver_id(p_params.exposure);
	}
	info.render_size = p_params.context->render_size;
	info.upscale_size = p_params.context->output_size;
	info.jitter = p_params.jitter;
	info.frame_time_ms = p_params.delta_time * 1000.0f;
	info.sharpness = p_params.sharpness;
	info.z_near = p_params.z_near;
	info.z_far = p_params.z_far;
	info.fovy = p_params.fovy;
	info.reset = p_params.context->reset;
	p_params.context->reset = false;

	// The render graph puts the inputs in a shader-read layout and the output
	// in a storage-image layout for the callback. FSR also accepts an optional
	// 1x1 exposure resource.
	RD::CallbackResource resources[5] = {
		{ p_params.color, RD::CALLBACK_RESOURCE_TYPE_TEXTURE, RD::CALLBACK_RESOURCE_USAGE_TEXTURE_SAMPLE },
		{ p_params.depth, RD::CALLBACK_RESOURCE_TYPE_TEXTURE, RD::CALLBACK_RESOURCE_USAGE_TEXTURE_SAMPLE },
		{ p_params.velocity, RD::CALLBACK_RESOURCE_TYPE_TEXTURE, RD::CALLBACK_RESOURCE_USAGE_TEXTURE_SAMPLE },
		{ p_params.output, RD::CALLBACK_RESOURCE_TYPE_TEXTURE, RD::CALLBACK_RESOURCE_USAGE_STORAGE_IMAGE_READ_WRITE },
		{ p_params.exposure, RD::CALLBACK_RESOURCE_TYPE_TEXTURE, RD::CALLBACK_RESOURCE_USAGE_TEXTURE_SAMPLE },
	};
	const uint32_t resource_count = p_params.exposure.is_valid() ? 5 : 4;
	rd->driver_callback_add((RDD::DriverCallback)FSR3Effect::callback, args, VectorView<RD::CallbackResource>(resources, resource_count));
}

void FSR3Effect::callback(RDD *p_driver, RDD::CommandBufferID p_command_buffer, CallbackArgs *p_userdata) {
	p_driver->command_fsr3_execute(p_command_buffer, p_userdata->context->handle, p_userdata->info);
	CallbackArgs::free(&p_userdata);
}

FSR3Effect::~FSR3Effect() {
	_free_pending(true);
}

#endif // FSR3_ENABLED
