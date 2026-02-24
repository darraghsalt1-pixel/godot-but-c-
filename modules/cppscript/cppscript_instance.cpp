/**************************************************************************/
/*  cppscript_instance.cpp                                               */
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

#include "cppscript_instance.h"

#include "cppscript_language.h"

#include "core/input/input.h"
#include "core/math/random_number_generator.h"
#include "core/os/os.h"
#include "core/variant/variant.h"
#include "scene/2d/node_2d.h"
#include "scene/3d/node_3d.h"
#include "scene/main/node.h"
#include "scene/main/scene_tree.h"
#include "scene/resources/packed_scene.h"

#include <cstring>

CppEngineAPI CppScriptInstance::engine_api;
bool CppScriptInstance::engine_api_initialized = false;

// ---------------------------------------------------------------------------
// Variant <-> CppVariant conversion
// ---------------------------------------------------------------------------

void CppScriptInstance::variant_to_cpp(const Variant &p_variant, CppVariant &r_cpp) {
	std::memset(&r_cpp, 0, sizeof(r_cpp));

	switch (p_variant.get_type()) {
		case Variant::NIL:
			r_cpp.type = CPP_TYPE_NIL;
			break;
		case Variant::BOOL:
			r_cpp.type = CPP_TYPE_BOOL;
			r_cpp.data.bool_val = (bool)p_variant ? 1 : 0;
			break;
		case Variant::INT:
			r_cpp.type = CPP_TYPE_INT;
			r_cpp.data.int_val = (int64_t)p_variant;
			break;
		case Variant::FLOAT:
			r_cpp.type = CPP_TYPE_FLOAT;
			r_cpp.data.float_val = (double)p_variant;
			break;
		case Variant::STRING: {
			r_cpp.type = CPP_TYPE_STRING;
			CharString cs = ((String)p_variant).utf8();
			std::strncpy(r_cpp.data.string_val, cs.get_data(), CPP_STRING_MAX - 1);
			r_cpp.data.string_val[CPP_STRING_MAX - 1] = '\0';
		} break;
		case Variant::VECTOR2: {
			r_cpp.type = CPP_TYPE_VECTOR2;
			Vector2 v = p_variant;
			r_cpp.data.vec2_val = { v.x, v.y };
		} break;
		case Variant::VECTOR3: {
			r_cpp.type = CPP_TYPE_VECTOR3;
			Vector3 v = p_variant;
			r_cpp.data.vec3_val = { v.x, v.y, v.z };
		} break;
		case Variant::VECTOR2I: {
			r_cpp.type = CPP_TYPE_VECTOR2I;
			Vector2i v = p_variant;
			r_cpp.data.vec2i_val = { v.x, v.y };
		} break;
		case Variant::VECTOR3I: {
			r_cpp.type = CPP_TYPE_VECTOR3I;
			Vector3i v = p_variant;
			r_cpp.data.vec3i_val = { v.x, v.y, v.z };
		} break;
		case Variant::RECT2: {
			r_cpp.type = CPP_TYPE_RECT2;
			Rect2 rect = p_variant;
			r_cpp.data.rect2_val = { rect.position.x, rect.position.y, rect.size.x, rect.size.y };
		} break;
		case Variant::COLOR: {
			r_cpp.type = CPP_TYPE_COLOR;
			Color c = p_variant;
			r_cpp.data.color_val = { c.r, c.g, c.b, c.a };
		} break;
		case Variant::TRANSFORM2D: {
			r_cpp.type = CPP_TYPE_TRANSFORM2D;
			Transform2D t = p_variant;
			r_cpp.data.transform2d_val.columns[0] = { t.columns[0].x, t.columns[0].y };
			r_cpp.data.transform2d_val.columns[1] = { t.columns[1].x, t.columns[1].y };
			r_cpp.data.transform2d_val.columns[2] = { t.columns[2].x, t.columns[2].y };
		} break;
		case Variant::NODE_PATH: {
			r_cpp.type = CPP_TYPE_NODE_PATH;
			CharString cs = ((NodePath)p_variant).operator String().utf8();
			std::strncpy(r_cpp.data.node_path_val, cs.get_data(), CPP_STRING_MAX - 1);
			r_cpp.data.node_path_val[CPP_STRING_MAX - 1] = '\0';
		} break;
		case Variant::OBJECT: {
			r_cpp.type = CPP_TYPE_OBJECT;
			r_cpp.data.object_val = (void *)((Object *)p_variant);
		} break;
		default:
			r_cpp.type = CPP_TYPE_NIL;
			break;
	}
}

Variant CppScriptInstance::cpp_to_variant(const CppVariant &p_cpp) {
	switch (p_cpp.type) {
		case CPP_TYPE_BOOL:
			return Variant(p_cpp.data.bool_val != 0);
		case CPP_TYPE_INT:
			return Variant(p_cpp.data.int_val);
		case CPP_TYPE_FLOAT:
			return Variant(p_cpp.data.float_val);
		case CPP_TYPE_STRING:
			return Variant(String::utf8(p_cpp.data.string_val));
		case CPP_TYPE_VECTOR2:
			return Variant(Vector2(p_cpp.data.vec2_val.x, p_cpp.data.vec2_val.y));
		case CPP_TYPE_VECTOR3:
			return Variant(Vector3(p_cpp.data.vec3_val.x, p_cpp.data.vec3_val.y, p_cpp.data.vec3_val.z));
		case CPP_TYPE_VECTOR2I:
			return Variant(Vector2i(p_cpp.data.vec2i_val.x, p_cpp.data.vec2i_val.y));
		case CPP_TYPE_VECTOR3I:
			return Variant(Vector3i(p_cpp.data.vec3i_val.x, p_cpp.data.vec3i_val.y, p_cpp.data.vec3i_val.z));
		case CPP_TYPE_RECT2:
			return Variant(Rect2(p_cpp.data.rect2_val.x, p_cpp.data.rect2_val.y,
					p_cpp.data.rect2_val.w, p_cpp.data.rect2_val.h));
		case CPP_TYPE_COLOR:
			return Variant(Color(p_cpp.data.color_val.r, p_cpp.data.color_val.g,
					p_cpp.data.color_val.b, p_cpp.data.color_val.a));
		case CPP_TYPE_TRANSFORM2D: {
			Transform2D t;
			t.columns[0] = Vector2(p_cpp.data.transform2d_val.columns[0].x, p_cpp.data.transform2d_val.columns[0].y);
			t.columns[1] = Vector2(p_cpp.data.transform2d_val.columns[1].x, p_cpp.data.transform2d_val.columns[1].y);
			t.columns[2] = Vector2(p_cpp.data.transform2d_val.columns[2].x, p_cpp.data.transform2d_val.columns[2].y);
			return Variant(t);
		}
		case CPP_TYPE_NODE_PATH:
			return Variant(NodePath(String::utf8(p_cpp.data.node_path_val)));
		case CPP_TYPE_OBJECT:
			return Variant((Object *)p_cpp.data.object_val);
		default:
			return Variant();
	}
}

// ---------------------------------------------------------------------------
// Engine API implementation – these are the callbacks that user scripts invoke
// ---------------------------------------------------------------------------

static void _api_print(const char *message) {
	print_line(String::utf8(message));
}

static void _api_print_error(const char *message, const char *file, int line) {
	_err_print_error("", file ? file : "", line, String::utf8(message));
}

static void _api_print_warning(const char *message, const char *file, int line) {
	WARN_PRINT(String::utf8(message));
}

static int _api_object_set(void *owner, const char *property, const CppVariant *value) {
	Object *obj = (Object *)owner;
	if (!obj || !property || !value) {
		return 0;
	}
	Variant v = CppScriptInstance::cpp_to_variant(*value);
	bool valid = false;
	obj->set(StringName(String::utf8(property)), v, &valid);
	return valid ? 1 : 0;
}

static int _api_object_get(void *owner, const char *property, CppVariant *out) {
	Object *obj = (Object *)owner;
	if (!obj || !property || !out) {
		return 0;
	}
	bool valid = false;
	Variant v = obj->get(StringName(String::utf8(property)), &valid);
	if (valid) {
		CppScriptInstance::variant_to_cpp(v, *out);
		return 1;
	}
	return 0;
}

static int _api_object_call(void *owner, const char *method,
		const CppVariant *args, int arg_count, CppVariant *ret) {
	Object *obj = (Object *)owner;
	if (!obj || !method) {
		return -1;
	}

	Vector<Variant> vargs;
	vargs.resize(arg_count);
	const Variant **argptrs = nullptr;

	if (arg_count > 0) {
		argptrs = (const Variant **)alloca(sizeof(const Variant *) * arg_count);
		for (int i = 0; i < arg_count; i++) {
			vargs.write[i] = CppScriptInstance::cpp_to_variant(args[i]);
			argptrs[i] = &vargs[i];
		}
	}

	Callable::CallError ce;
	Variant result = obj->callp(StringName(String::utf8(method)), argptrs, arg_count, ce);

	if (ret) {
		CppScriptInstance::variant_to_cpp(result, *ret);
	}

	return (ce.error == Callable::CallError::CALL_OK) ? 0 : -1;
}

static void *_api_get_node(void *owner, const char *path) {
	Node *node = Object::cast_to<Node>((Object *)owner);
	if (!node || !path) {
		return nullptr;
	}
	return (void *)node->get_node_or_null(NodePath(String::utf8(path)));
}

static void *_api_get_parent(void *owner) {
	Node *node = Object::cast_to<Node>((Object *)owner);
	return node ? (void *)node->get_parent() : nullptr;
}

static int _api_get_child_count(void *owner) {
	Node *node = Object::cast_to<Node>((Object *)owner);
	return node ? node->get_child_count() : 0;
}

static void *_api_get_child(void *owner, int index) {
	Node *node = Object::cast_to<Node>((Object *)owner);
	if (!node || index < 0 || index >= node->get_child_count()) {
		return nullptr;
	}
	return (void *)node->get_child(index);
}

static int _api_is_action_pressed(const char *action) {
	Input *input = Input::get_singleton();
	return (input && input->is_action_pressed(StringName(String::utf8(action)))) ? 1 : 0;
}

static int _api_is_action_just_pressed(const char *action) {
	Input *input = Input::get_singleton();
	return (input && input->is_action_just_pressed(StringName(String::utf8(action)))) ? 1 : 0;
}

static int _api_is_action_just_released(const char *action) {
	Input *input = Input::get_singleton();
	return (input && input->is_action_just_released(StringName(String::utf8(action)))) ? 1 : 0;
}

static double _api_get_action_strength(const char *action) {
	Input *input = Input::get_singleton();
	return input ? input->get_action_strength(StringName(String::utf8(action))) : 0.0;
}

static double _api_get_axis(const char *negative_action, const char *positive_action) {
	Input *input = Input::get_singleton();
	return input ? input->get_axis(StringName(String::utf8(negative_action)),
						  StringName(String::utf8(positive_action)))
				 : 0.0;
}

static void _api_queue_free(void *owner) {
	Node *node = Object::cast_to<Node>((Object *)owner);
	if (node) {
		node->queue_free();
	}
}

static double _api_get_process_delta_time(void *owner) {
	Node *node = Object::cast_to<Node>((Object *)owner);
	if (node) {
		return node->get_process_delta_time();
	}
	return 0.0;
}

static double _api_get_physics_process_delta_time(void *owner) {
	Node *node = Object::cast_to<Node>((Object *)owner);
	if (node) {
		return node->get_physics_process_delta_time();
	}
	return 0.0;
}

static CppVec2 _api_get_position_2d(void *owner) {
	Node2D *node = Object::cast_to<Node2D>((Object *)owner);
	if (node) {
		Vector2 p = node->get_position();
		return { p.x, p.y };
	}
	return { 0, 0 };
}

static void _api_set_position_2d(void *owner, CppVec2 pos) {
	Node2D *node = Object::cast_to<Node2D>((Object *)owner);
	if (node) {
		node->set_position(Vector2(pos.x, pos.y));
	}
}

static CppVec3 _api_get_position_3d(void *owner) {
	Node3D *node = Object::cast_to<Node3D>((Object *)owner);
	if (node) {
		Vector3 p = node->get_position();
		return { p.x, p.y, p.z };
	}
	return { 0, 0, 0 };
}

static void _api_set_position_3d(void *owner, CppVec3 pos) {
	Node3D *node = Object::cast_to<Node3D>((Object *)owner);
	if (node) {
		node->set_position(Vector3(pos.x, pos.y, pos.z));
	}
}

static double _api_get_rotation(void *owner) {
	Node2D *n2d = Object::cast_to<Node2D>((Object *)owner);
	if (n2d) {
		return n2d->get_rotation();
	}
	Node3D *n3d = Object::cast_to<Node3D>((Object *)owner);
	if (n3d) {
		return n3d->get_rotation().y; // Return Y rotation for 3D.
	}
	return 0.0;
}

static void _api_set_rotation(void *owner, double radians) {
	Node2D *n2d = Object::cast_to<Node2D>((Object *)owner);
	if (n2d) {
		n2d->set_rotation(radians);
		return;
	}
	Node3D *n3d = Object::cast_to<Node3D>((Object *)owner);
	if (n3d) {
		Vector3 rot = n3d->get_rotation();
		rot.y = radians;
		n3d->set_rotation(rot);
	}
}

static CppVec2 _api_get_scale_2d(void *owner) {
	Node2D *node = Object::cast_to<Node2D>((Object *)owner);
	if (node) {
		Vector2 s = node->get_scale();
		return { s.x, s.y };
	}
	return { 1, 1 };
}

static void _api_set_scale_2d(void *owner, CppVec2 scale) {
	Node2D *node = Object::cast_to<Node2D>((Object *)owner);
	if (node) {
		node->set_scale(Vector2(scale.x, scale.y));
	}
}

static int _api_emit_signal(void *owner, const char *signal_name,
		const CppVariant *args, int arg_count) {
	Object *obj = (Object *)owner;
	if (!obj || !signal_name) {
		return -1;
	}

	Vector<Variant> vargs;
	vargs.resize(arg_count);
	const Variant **argptrs = nullptr;

	if (arg_count > 0) {
		argptrs = (const Variant **)alloca(sizeof(const Variant *) * arg_count);
		for (int i = 0; i < arg_count; i++) {
			vargs.write[i] = CppScriptInstance::cpp_to_variant(args[i]);
			argptrs[i] = &vargs[i];
		}
	}

	Error err = obj->emit_signalp(StringName(String::utf8(signal_name)), argptrs, arg_count);
	return (err == OK) ? 0 : -1;
}

static void *_api_load_resource(const char *path) {
	Ref<Resource> res = ResourceLoader::load(String::utf8(path));
	if (res.is_valid()) {
		// Return a raw pointer. The resource is kept alive by the resource cache.
		return (void *)res.ptr();
	}
	return nullptr;
}

static void *_api_instance_scene(void *packed_scene_handle) {
	PackedScene *ps = Object::cast_to<PackedScene>((Object *)packed_scene_handle);
	if (ps) {
		Node *inst = ps->instantiate();
		return (void *)inst;
	}
	return nullptr;
}

static void _api_add_child(void *parent, void *child) {
	Node *p = Object::cast_to<Node>((Object *)parent);
	Node *c = Object::cast_to<Node>((Object *)child);
	if (p && c) {
		p->add_child(c);
	}
}

static void _api_remove_child(void *parent, void *child) {
	Node *p = Object::cast_to<Node>((Object *)parent);
	Node *c = Object::cast_to<Node>((Object *)child);
	if (p && c) {
		p->remove_child(c);
	}
}

static double _api_get_time() {
	return OS::get_singleton()->get_ticks_msec() / 1000.0;
}

static double _api_randf() {
	return Math::randf();
}

static double _api_randf_range(double from, double to) {
	return Math::randf() * (to - from) + from;
}

static int64_t _api_randi_range(int64_t from, int64_t to) {
	if (from > to) {
		int64_t tmp = from;
		from = to;
		to = tmp;
	}
	return from + ((int64_t)(Math::randf() * (to - from + 1)));
}

void CppScriptInstance::_init_engine_api() {
	if (engine_api_initialized) {
		return;
	}

	std::memset(&engine_api, 0, sizeof(engine_api));

	engine_api.print = _api_print;
	engine_api.print_error = _api_print_error;
	engine_api.print_warning = _api_print_warning;

	engine_api.object_set = _api_object_set;
	engine_api.object_get = _api_object_get;
	engine_api.object_call = _api_object_call;

	engine_api.get_node = _api_get_node;
	engine_api.get_parent = _api_get_parent;
	engine_api.get_child_count = _api_get_child_count;
	engine_api.get_child = _api_get_child;

	engine_api.is_action_pressed = _api_is_action_pressed;
	engine_api.is_action_just_pressed = _api_is_action_just_pressed;
	engine_api.is_action_just_released = _api_is_action_just_released;
	engine_api.get_action_strength = _api_get_action_strength;
	engine_api.get_axis = _api_get_axis;

	engine_api.queue_free = _api_queue_free;
	engine_api.get_process_delta_time = _api_get_process_delta_time;
	engine_api.get_physics_process_delta_time = _api_get_physics_process_delta_time;

	engine_api.get_position_2d = _api_get_position_2d;
	engine_api.set_position_2d = _api_set_position_2d;
	engine_api.get_position_3d = _api_get_position_3d;
	engine_api.set_position_3d = _api_set_position_3d;
	engine_api.get_rotation = _api_get_rotation;
	engine_api.set_rotation = _api_set_rotation;
	engine_api.get_scale_2d = _api_get_scale_2d;
	engine_api.set_scale_2d = _api_set_scale_2d;

	engine_api.emit_signal = _api_emit_signal;

	engine_api.load_resource = _api_load_resource;
	engine_api.instance_scene = _api_instance_scene;
	engine_api.add_child = _api_add_child;
	engine_api.remove_child = _api_remove_child;

	engine_api.get_time = _api_get_time;
	engine_api.randf = _api_randf;
	engine_api.randf_range = _api_randf_range;
	engine_api.randi_range = _api_randi_range;

	engine_api_initialized = true;
}

// ---------------------------------------------------------------------------
// CppScriptInstance implementation
// ---------------------------------------------------------------------------

CppScriptInstance::CppScriptInstance(Object *p_owner, Ref<CppScript> p_script) :
		owner(p_owner), script(p_script) {
	_init_engine_api();

	// Initialize property values from defaults.
	for (const CppPropertyDef &prop : script->properties) {
		property_values[StringName(String(prop.name))] = cpp_to_variant(prop.default_value);
	}
}

CppScriptInstance::~CppScriptInstance() {
	destroy_native_instance();

	if (script.is_valid()) {
		MutexLock lock(script->instances_mutex);
		script->instances.erase(owner);
	}
}

void CppScriptInstance::create_native_instance() {
	if (!script.is_valid() || !script->is_compiled()) {
		return;
	}

	const CppScriptCallbacks &cb = script->library.callbacks;
	if (cb.create_func) {
		native_instance = cb.create_func(&engine_api, (void *)owner);
	}
}

void CppScriptInstance::destroy_native_instance() {
	if (native_instance && script.is_valid() && script->library.callbacks.destroy_func) {
		script->library.callbacks.destroy_func(native_instance);
		native_instance = nullptr;
	}
}

bool CppScriptInstance::set(const StringName &p_name, const Variant &p_value) {
	// Check if it's a registered property.
	if (property_values.has(p_name)) {
		property_values[p_name] = p_value;

		// Also forward to native instance if it has a setter.
		if (native_instance && script->library.callbacks.set_func) {
			CppVariant cv;
			variant_to_cpp(p_value, cv);
			script->library.callbacks.set_func(native_instance, String(p_name).utf8().get_data(), &cv);
		}
		return true;
	}

	// Try the native instance's custom setter.
	if (native_instance && script->library.callbacks.set_func) {
		CppVariant cv;
		variant_to_cpp(p_value, cv);
		if (script->library.callbacks.set_func(native_instance, String(p_name).utf8().get_data(), &cv)) {
			return true;
		}
	}

	return false;
}

bool CppScriptInstance::get(const StringName &p_name, Variant &r_ret) const {
	// Check registered properties first.
	if (property_values.has(p_name)) {
		r_ret = property_values[p_name];
		return true;
	}

	// Try native instance getter.
	if (native_instance && script->library.callbacks.get_func) {
		CppVariant cv;
		if (script->library.callbacks.get_func(native_instance, String(p_name).utf8().get_data(), &cv)) {
			r_ret = cpp_to_variant(cv);
			return true;
		}
	}

	return false;
}

void CppScriptInstance::get_property_list(List<PropertyInfo> *p_properties) const {
	script->get_script_property_list(p_properties);
}

Variant::Type CppScriptInstance::get_property_type(const StringName &p_name, bool *r_is_valid) const {
	for (const CppPropertyDef &prop : script->properties) {
		if (String(prop.name) == String(p_name)) {
			if (r_is_valid) {
				*r_is_valid = true;
			}
			switch (prop.type) {
				case CPP_TYPE_BOOL:
					return Variant::BOOL;
				case CPP_TYPE_INT:
					return Variant::INT;
				case CPP_TYPE_FLOAT:
					return Variant::FLOAT;
				case CPP_TYPE_STRING:
					return Variant::STRING;
				case CPP_TYPE_VECTOR2:
					return Variant::VECTOR2;
				case CPP_TYPE_VECTOR3:
					return Variant::VECTOR3;
				case CPP_TYPE_COLOR:
					return Variant::COLOR;
				default:
					return Variant::NIL;
			}
		}
	}
	if (r_is_valid) {
		*r_is_valid = false;
	}
	return Variant::NIL;
}

void CppScriptInstance::validate_property(PropertyInfo &p_property) const {
	// No additional validation.
}

bool CppScriptInstance::property_can_revert(const StringName &p_name) const {
	// Check if we have a default value.
	for (const CppPropertyDef &prop : script->properties) {
		if (String(prop.name) == String(p_name)) {
			return true;
		}
	}
	return false;
}

bool CppScriptInstance::property_get_revert(const StringName &p_name, Variant &r_ret) const {
	for (const CppPropertyDef &prop : script->properties) {
		if (String(prop.name) == String(p_name)) {
			r_ret = cpp_to_variant(prop.default_value);
			return true;
		}
	}
	return false;
}

void CppScriptInstance::get_method_list(List<MethodInfo> *p_list) const {
	script->get_script_method_list(p_list);
}

bool CppScriptInstance::has_method(const StringName &p_method) const {
	return script->has_method(p_method);
}

int CppScriptInstance::get_method_argument_count(const StringName &p_method, bool *r_is_valid) const {
	for (const CppMethodDef &m : script->methods) {
		if (String(m.name) == String(p_method)) {
			if (r_is_valid) {
				*r_is_valid = true;
			}
			return m.arg_count;
		}
	}
	if (r_is_valid) {
		*r_is_valid = false;
	}
	return 0;
}

Variant CppScriptInstance::callp(const StringName &p_method, const Variant **p_args,
		int p_argcount, Callable::CallError &r_error) {
	if (!native_instance || !script->library.callbacks.call_func) {
		r_error.error = Callable::CallError::CALL_ERROR_INVALID_METHOD;
		return Variant();
	}

	// Convert args to CppVariant.
	Vector<CppVariant> cpp_args;
	cpp_args.resize(p_argcount);
	for (int i = 0; i < p_argcount; i++) {
		variant_to_cpp(*p_args[i], cpp_args.write[i]);
	}

	CppVariant ret;
	std::memset(&ret, 0, sizeof(ret));

	int result = script->library.callbacks.call_func(native_instance,
			String(p_method).utf8().get_data(),
			p_argcount > 0 ? cpp_args.ptr() : nullptr,
			p_argcount, &ret);

	if (result == 0) {
		r_error.error = Callable::CallError::CALL_OK;
		return cpp_to_variant(ret);
	} else {
		r_error.error = Callable::CallError::CALL_ERROR_INVALID_METHOD;
		return Variant();
	}
}

void CppScriptInstance::notification(int p_notification, bool p_reversed) {
	if (!native_instance || !script->library.callbacks.notification_func) {
		return;
	}

	script->library.callbacks.notification_func(native_instance, p_notification);
}

Ref<Script> CppScriptInstance::get_script() const {
	return script;
}

ScriptLanguage *CppScriptInstance::get_language() {
	return CppScriptLanguage::get_singleton();
}

const Variant CppScriptInstance::get_rpc_config() const {
	return Dictionary();
}
