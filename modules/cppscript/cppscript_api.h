/**************************************************************************/
/*  cppscript_api.h                                                      */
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

// ===================================================================
// Godot C++ Script API
// ===================================================================
// Include this header in your .cpp script files. It provides:
//   - GodotScript base class with virtual callbacks
//   - Property/method/signal binding macros
//   - Convenience wrappers for engine interaction
//   - REGISTER_SCRIPT() macro to export the script
//
// Example usage:
//
//   #include "cppscript_api.h"
//
//   class Player : public GodotScript {
//   public:
//       float speed = 200.0f;
//       int health = 100;
//
//       static void _bind(ScriptClassInfo &info) {
//           info.bind_float("speed", 200.0f);
//           info.bind_int("health", 100);
//       }
//
//       void _ready() override {
//           print("Player ready!");
//       }
//
//       void _process(double delta) override {
//           CppVec2 pos = get_position_2d();
//           double h = get_axis("ui_left", "ui_right");
//           pos.x += h * speed * delta;
//           set_position_2d(pos);
//       }
//   };
//
//   REGISTER_SCRIPT(Player, "CharacterBody2D")
//
// ===================================================================

#pragma once

#include "cppscript_defs.h"
#include <cstring>
#include <cstdio>

// ===================================================================
// ScriptClassInfo - collects metadata during _bind()
// ===================================================================

class ScriptClassInfo {
	CppScriptInfo *info;

public:
	ScriptClassInfo(CppScriptInfo *p_info) :
			info(p_info) {}

	void bind_float(const char *name, double default_val, const char *hint = "", int hint_type = 0) {
		if (info->property_count >= CPP_MAX_PROPERTIES) {
			return;
		}
		CppPropertyDef &p = info->properties[info->property_count++];
		std::memset(&p, 0, sizeof(p));
		std::strncpy(p.name, name, CPP_NAME_MAX - 1);
		p.type = CPP_TYPE_FLOAT;
		p.default_value.type = CPP_TYPE_FLOAT;
		p.default_value.data.float_val = default_val;
		if (hint) {
			std::strncpy(p.hint_string, hint, CPP_STRING_MAX - 1);
		}
		p.hint_type = hint_type;
	}

	void bind_int(const char *name, int64_t default_val, const char *hint = "", int hint_type = 0) {
		if (info->property_count >= CPP_MAX_PROPERTIES) {
			return;
		}
		CppPropertyDef &p = info->properties[info->property_count++];
		std::memset(&p, 0, sizeof(p));
		std::strncpy(p.name, name, CPP_NAME_MAX - 1);
		p.type = CPP_TYPE_INT;
		p.default_value.type = CPP_TYPE_INT;
		p.default_value.data.int_val = default_val;
		if (hint) {
			std::strncpy(p.hint_string, hint, CPP_STRING_MAX - 1);
		}
		p.hint_type = hint_type;
	}

	void bind_bool(const char *name, bool default_val) {
		if (info->property_count >= CPP_MAX_PROPERTIES) {
			return;
		}
		CppPropertyDef &p = info->properties[info->property_count++];
		std::memset(&p, 0, sizeof(p));
		std::strncpy(p.name, name, CPP_NAME_MAX - 1);
		p.type = CPP_TYPE_BOOL;
		p.default_value.type = CPP_TYPE_BOOL;
		p.default_value.data.bool_val = default_val ? 1 : 0;
	}

	void bind_string(const char *name, const char *default_val = "") {
		if (info->property_count >= CPP_MAX_PROPERTIES) {
			return;
		}
		CppPropertyDef &p = info->properties[info->property_count++];
		std::memset(&p, 0, sizeof(p));
		std::strncpy(p.name, name, CPP_NAME_MAX - 1);
		p.type = CPP_TYPE_STRING;
		p.default_value.type = CPP_TYPE_STRING;
		std::strncpy(p.default_value.data.string_val, default_val ? default_val : "", CPP_STRING_MAX - 1);
	}

	void bind_vec2(const char *name, double dx = 0, double dy = 0) {
		if (info->property_count >= CPP_MAX_PROPERTIES) {
			return;
		}
		CppPropertyDef &p = info->properties[info->property_count++];
		std::memset(&p, 0, sizeof(p));
		std::strncpy(p.name, name, CPP_NAME_MAX - 1);
		p.type = CPP_TYPE_VECTOR2;
		p.default_value.type = CPP_TYPE_VECTOR2;
		p.default_value.data.vec2_val = { dx, dy };
	}

	void bind_vec3(const char *name, double dx = 0, double dy = 0, double dz = 0) {
		if (info->property_count >= CPP_MAX_PROPERTIES) {
			return;
		}
		CppPropertyDef &p = info->properties[info->property_count++];
		std::memset(&p, 0, sizeof(p));
		std::strncpy(p.name, name, CPP_NAME_MAX - 1);
		p.type = CPP_TYPE_VECTOR3;
		p.default_value.type = CPP_TYPE_VECTOR3;
		p.default_value.data.vec3_val = { dx, dy, dz };
	}

	void bind_color(const char *name, float r = 1, float g = 1, float b = 1, float a = 1) {
		if (info->property_count >= CPP_MAX_PROPERTIES) {
			return;
		}
		CppPropertyDef &p = info->properties[info->property_count++];
		std::memset(&p, 0, sizeof(p));
		std::strncpy(p.name, name, CPP_NAME_MAX - 1);
		p.type = CPP_TYPE_COLOR;
		p.default_value.type = CPP_TYPE_COLOR;
		p.default_value.data.color_val = { r, g, b, a };
	}

	void bind_node_path(const char *name, const char *default_val = "") {
		if (info->property_count >= CPP_MAX_PROPERTIES) {
			return;
		}
		CppPropertyDef &p = info->properties[info->property_count++];
		std::memset(&p, 0, sizeof(p));
		std::strncpy(p.name, name, CPP_NAME_MAX - 1);
		p.type = CPP_TYPE_NODE_PATH;
		p.default_value.type = CPP_TYPE_NODE_PATH;
		std::strncpy(p.default_value.data.node_path_val, default_val ? default_val : "", CPP_STRING_MAX - 1);
	}

	// Bind a user-callable method.
	void bind_method(const char *name, int arg_count = 0,
			CppVariantType return_type = CPP_TYPE_NIL) {
		if (info->method_count >= CPP_MAX_METHODS) {
			return;
		}
		CppMethodDef &m = info->methods[info->method_count++];
		std::memset(&m, 0, sizeof(m));
		std::strncpy(m.name, name, CPP_NAME_MAX - 1);
		m.arg_count = arg_count;
		m.return_type = return_type;
	}

	// Bind a signal.
	void bind_signal(const char *name, int arg_count = 0) {
		if (info->signal_count >= CPP_MAX_SIGNALS) {
			return;
		}
		CppSignalDef &s = info->signals[info->signal_count++];
		std::memset(&s, 0, sizeof(s));
		std::strncpy(s.name, name, CPP_NAME_MAX - 1);
		s.arg_count = arg_count;
	}
};

// ===================================================================
// GodotScript - base class for user C++ scripts
// ===================================================================

class GodotScript {
protected:
	const CppEngineAPI *_engine = nullptr;
	void *_owner = nullptr; // Opaque Godot Object*

public:
	void _init(const CppEngineAPI *api, void *owner) {
		_engine = api;
		_owner = owner;
	}

	// ---- Virtual callbacks (override these in your script) ----

	virtual void _ready() {}
	virtual void _process(double delta) {}
	virtual void _physics_process(double delta) {}
	virtual void _enter_tree() {}
	virtual void _exit_tree() {}
	virtual void _notification(int what) {}

	// Called by engine for custom property get/set (beyond registered ones).
	virtual bool _set_property(const char * /*name*/, const CppVariant * /*value*/) { return false; }
	virtual bool _get_property(const char * /*name*/, CppVariant * /*out*/) { return false; }

	// Called by engine for custom method calls (beyond registered ones).
	virtual bool _call_method(const char * /*method*/, const CppVariant * /*args*/,
			int /*arg_count*/, CppVariant * /*ret*/) {
		return false;
	}

	// ---- Engine convenience wrappers ----

	void print(const char *msg) const {
		if (_engine && _engine->print) {
			_engine->print(msg);
		}
	}

	void print_error(const char *msg, const char *file = __builtin_FILE(),
			int line = __builtin_LINE()) const {
		if (_engine && _engine->print_error) {
			_engine->print_error(msg, file, line);
		}
	}

	// --- Property access on owner ---

	bool set(const char *property, const CppVariant &value) const {
		return _engine && _engine->object_set && _engine->object_set(_owner, property, &value);
	}

	bool get(const char *property, CppVariant &out) const {
		return _engine && _engine->object_get && _engine->object_get(_owner, property, &out);
	}

	double get_float(const char *property) const {
		CppVariant v;
		v.type = CPP_TYPE_NIL;
		get(property, v);
		if (v.type == CPP_TYPE_FLOAT)
			return v.data.float_val;
		if (v.type == CPP_TYPE_INT)
			return (double)v.data.int_val;
		return 0.0;
	}

	int64_t get_int(const char *property) const {
		CppVariant v;
		v.type = CPP_TYPE_NIL;
		get(property, v);
		if (v.type == CPP_TYPE_INT)
			return v.data.int_val;
		if (v.type == CPP_TYPE_FLOAT)
			return (int64_t)v.data.float_val;
		return 0;
	}

	bool get_bool(const char *property) const {
		CppVariant v;
		v.type = CPP_TYPE_NIL;
		get(property, v);
		return v.type == CPP_TYPE_BOOL && v.data.bool_val;
	}

	void set_float(const char *property, double val) const {
		CppVariant v;
		v.type = CPP_TYPE_FLOAT;
		v.data.float_val = val;
		set(property, v);
	}

	void set_int(const char *property, int64_t val) const {
		CppVariant v;
		v.type = CPP_TYPE_INT;
		v.data.int_val = val;
		set(property, v);
	}

	void set_bool(const char *property, bool val) const {
		CppVariant v;
		v.type = CPP_TYPE_BOOL;
		v.data.bool_val = val ? 1 : 0;
		set(property, v);
	}

	// --- Method calls on owner ---

	bool call(const char *method) const {
		if (!_engine || !_engine->object_call)
			return false;
		return _engine->object_call(_owner, method, nullptr, 0, nullptr) == 0;
	}

	bool call(const char *method, const CppVariant &arg1) const {
		if (!_engine || !_engine->object_call)
			return false;
		return _engine->object_call(_owner, method, &arg1, 1, nullptr) == 0;
	}

	bool call(const char *method, const CppVariant &arg1, const CppVariant &arg2) const {
		if (!_engine || !_engine->object_call)
			return false;
		CppVariant args[2] = { arg1, arg2 };
		return _engine->object_call(_owner, method, args, 2, nullptr) == 0;
	}

	bool call_ret(const char *method, CppVariant &ret) const {
		if (!_engine || !_engine->object_call)
			return false;
		return _engine->object_call(_owner, method, nullptr, 0, &ret) == 0;
	}

	// --- Node tree ---

	void *get_node(const char *path) const {
		return (_engine && _engine->get_node) ? _engine->get_node(_owner, path) : nullptr;
	}

	void *get_parent() const {
		return (_engine && _engine->get_parent) ? _engine->get_parent(_owner) : nullptr;
	}

	int get_child_count() const {
		return (_engine && _engine->get_child_count) ? _engine->get_child_count(_owner) : 0;
	}

	void *get_child(int index) const {
		return (_engine && _engine->get_child) ? _engine->get_child(_owner, index) : nullptr;
	}

	void add_child(void *child) const {
		if (_engine && _engine->add_child) {
			_engine->add_child(_owner, child);
		}
	}

	void queue_free() const {
		if (_engine && _engine->queue_free) {
			_engine->queue_free(_owner);
		}
	}

	// --- Input ---

	bool is_action_pressed(const char *action) const {
		return _engine && _engine->is_action_pressed && _engine->is_action_pressed(action);
	}

	bool is_action_just_pressed(const char *action) const {
		return _engine && _engine->is_action_just_pressed && _engine->is_action_just_pressed(action);
	}

	bool is_action_just_released(const char *action) const {
		return _engine && _engine->is_action_just_released && _engine->is_action_just_released(action);
	}

	double get_action_strength(const char *action) const {
		return (_engine && _engine->get_action_strength) ? _engine->get_action_strength(action) : 0.0;
	}

	double get_axis(const char *negative, const char *positive) const {
		return (_engine && _engine->get_axis) ? _engine->get_axis(negative, positive) : 0.0;
	}

	// --- Transform (2D) ---

	CppVec2 get_position_2d() const {
		if (_engine && _engine->get_position_2d)
			return _engine->get_position_2d(_owner);
		return { 0, 0 };
	}

	void set_position_2d(CppVec2 pos) const {
		if (_engine && _engine->set_position_2d)
			_engine->set_position_2d(_owner, pos);
	}

	double get_rotation() const {
		return (_engine && _engine->get_rotation) ? _engine->get_rotation(_owner) : 0.0;
	}

	void set_rotation(double radians) const {
		if (_engine && _engine->set_rotation)
			_engine->set_rotation(_owner, radians);
	}

	CppVec2 get_scale_2d() const {
		if (_engine && _engine->get_scale_2d)
			return _engine->get_scale_2d(_owner);
		return { 1, 1 };
	}

	void set_scale_2d(CppVec2 s) const {
		if (_engine && _engine->set_scale_2d)
			_engine->set_scale_2d(_owner, s);
	}

	// --- Transform (3D) ---

	CppVec3 get_position_3d() const {
		if (_engine && _engine->get_position_3d)
			return _engine->get_position_3d(_owner);
		return { 0, 0, 0 };
	}

	void set_position_3d(CppVec3 pos) const {
		if (_engine && _engine->set_position_3d)
			_engine->set_position_3d(_owner, pos);
	}

	// --- Signals ---

	bool emit_signal(const char *signal_name) const {
		if (!_engine || !_engine->emit_signal)
			return false;
		return _engine->emit_signal(_owner, signal_name, nullptr, 0) == 0;
	}

	bool emit_signal(const char *signal_name, const CppVariant &arg1) const {
		if (!_engine || !_engine->emit_signal)
			return false;
		return _engine->emit_signal(_owner, signal_name, &arg1, 1) == 0;
	}

	bool emit_signal(const char *signal_name, const CppVariant &arg1, const CppVariant &arg2) const {
		if (!_engine || !_engine->emit_signal)
			return false;
		CppVariant args[2] = { arg1, arg2 };
		return _engine->emit_signal(_owner, signal_name, args, 2) == 0;
	}

	// --- Resource loading ---

	void *load_resource(const char *path) const {
		return (_engine && _engine->load_resource) ? _engine->load_resource(path) : nullptr;
	}

	void *instance_scene(void *packed_scene) const {
		return (_engine && _engine->instance_scene) ? _engine->instance_scene(packed_scene) : nullptr;
	}

	// --- Time ---

	double get_time() const {
		return (_engine && _engine->get_time) ? _engine->get_time() : 0.0;
	}

	// --- Random ---

	double randf() const {
		return (_engine && _engine->randf) ? _engine->randf() : 0.0;
	}

	double randf_range(double from, double to) const {
		return (_engine && _engine->randf_range) ? _engine->randf_range(from, to) : from;
	}

	int64_t randi_range(int64_t from, int64_t to) const {
		return (_engine && _engine->randi_range) ? _engine->randi_range(from, to) : from;
	}

	virtual ~GodotScript() {}
};

// ===================================================================
// Helper to create CppVariant values easily
// ===================================================================

namespace cv {

inline CppVariant nil() {
	CppVariant v;
	v.type = CPP_TYPE_NIL;
	return v;
}

inline CppVariant make_bool(bool b) {
	CppVariant v;
	v.type = CPP_TYPE_BOOL;
	v.data.bool_val = b ? 1 : 0;
	return v;
}

inline CppVariant make_int(int64_t i) {
	CppVariant v;
	v.type = CPP_TYPE_INT;
	v.data.int_val = i;
	return v;
}

inline CppVariant make_float(double f) {
	CppVariant v;
	v.type = CPP_TYPE_FLOAT;
	v.data.float_val = f;
	return v;
}

inline CppVariant make_string(const char *s) {
	CppVariant v;
	v.type = CPP_TYPE_STRING;
	std::strncpy(v.data.string_val, s ? s : "", CPP_STRING_MAX - 1);
	v.data.string_val[CPP_STRING_MAX - 1] = '\0';
	return v;
}

inline CppVariant make_vec2(double x, double y) {
	CppVariant v;
	v.type = CPP_TYPE_VECTOR2;
	v.data.vec2_val = { x, y };
	return v;
}

inline CppVariant make_vec3(double x, double y, double z) {
	CppVariant v;
	v.type = CPP_TYPE_VECTOR3;
	v.data.vec3_val = { x, y, z };
	return v;
}

inline CppVariant make_color(float r, float g, float b, float a = 1.0f) {
	CppVariant v;
	v.type = CPP_TYPE_COLOR;
	v.data.color_val = { r, g, b, a };
	return v;
}

} // namespace cv

// ===================================================================
// REGISTER_SCRIPT macro – generates the C ABI exports
// ===================================================================

// Notification constants matching Godot's values.
#define CPPSCRIPT_NOTIFICATION_ENTER_TREE 10
#define CPPSCRIPT_NOTIFICATION_EXIT_TREE 11
#define CPPSCRIPT_NOTIFICATION_READY 13
#define CPPSCRIPT_NOTIFICATION_PROCESS 17
#define CPPSCRIPT_NOTIFICATION_PHYSICS_PROCESS 16

#define REGISTER_SCRIPT(ClassName, BaseClass)                                                           \
	static_assert(sizeof(#ClassName) > 1, "ClassName must not be empty");                               \
	static_assert(sizeof(#BaseClass) > 1, "BaseClass must not be empty");                               \
                                                                                                        \
	extern "C" {                                                                                        \
                                                                                                        \
	void cppscript_register(CppScriptInfo *info) {                                                      \
		std::memset(info, 0, sizeof(*info));                                                             \
		std::strncpy(info->class_name, #ClassName, CPP_NAME_MAX - 1);                                   \
		std::strncpy(info->base_class, #BaseClass, CPP_NAME_MAX - 1);                                   \
		info->is_tool = 0;                                                                              \
		ScriptClassInfo ci(info);                                                                       \
		ClassName::_bind(ci);                                                                           \
		/* Always register the built-in virtual methods so engine knows we handle them. */               \
		ci.bind_method("_ready", 0, CPP_TYPE_NIL);                                                      \
		ci.bind_method("_process", 1, CPP_TYPE_NIL);                                                    \
		ci.bind_method("_physics_process", 1, CPP_TYPE_NIL);                                            \
		ci.bind_method("_enter_tree", 0, CPP_TYPE_NIL);                                                 \
		ci.bind_method("_exit_tree", 0, CPP_TYPE_NIL);                                                  \
	}                                                                                                   \
                                                                                                        \
	void *cppscript_create(const CppEngineAPI *api, void *owner) {                                      \
		ClassName *inst = new ClassName();                                                               \
		inst->_init(api, owner);                                                                        \
		return static_cast<void *>(inst);                                                               \
	}                                                                                                   \
                                                                                                        \
	void cppscript_destroy(void *instance) {                                                            \
		delete static_cast<ClassName *>(instance);                                                      \
	}                                                                                                   \
                                                                                                        \
	void cppscript_notification(void *instance, int what) {                                             \
		ClassName *self = static_cast<ClassName *>(instance);                                            \
		switch (what) {                                                                                 \
			case CPPSCRIPT_NOTIFICATION_READY:                                                          \
				self->_ready();                                                                         \
				break;                                                                                  \
			case CPPSCRIPT_NOTIFICATION_PROCESS:                                                        \
				self->_process(self->_engine ? self->_engine->get_process_delta_time(self->_owner) : 0); \
				break;                                                                                  \
			case CPPSCRIPT_NOTIFICATION_PHYSICS_PROCESS:                                                \
				self->_physics_process(                                                                  \
						self->_engine ? self->_engine->get_physics_process_delta_time(self->_owner) : 0); \
				break;                                                                                  \
			case CPPSCRIPT_NOTIFICATION_ENTER_TREE:                                                     \
				self->_enter_tree();                                                                    \
				break;                                                                                  \
			case CPPSCRIPT_NOTIFICATION_EXIT_TREE:                                                      \
				self->_exit_tree();                                                                     \
				break;                                                                                  \
			default:                                                                                    \
				self->_notification(what);                                                               \
				break;                                                                                  \
		}                                                                                               \
	}                                                                                                   \
                                                                                                        \
	int cppscript_set(void *instance, const char *name, const CppVariant *value) {                      \
		return static_cast<ClassName *>(instance)->_set_property(name, value) ? 1 : 0;                  \
	}                                                                                                   \
                                                                                                        \
	int cppscript_get(void *instance, const char *name, CppVariant *out) {                              \
		return static_cast<ClassName *>(instance)->_get_property(name, out) ? 1 : 0;                    \
	}                                                                                                   \
                                                                                                        \
	int cppscript_call(void *instance, const char *method,                                              \
			const CppVariant *args, int arg_count, CppVariant *ret) {                                   \
		return static_cast<ClassName *>(instance)->_call_method(method, args, arg_count, ret) ? 0 : -1; \
	}                                                                                                   \
                                                                                                        \
	} /* extern "C" */

// Tool script variant (runs in editor)
#define REGISTER_TOOL_SCRIPT(ClassName, BaseClass)                                                      \
	static_assert(sizeof(#ClassName) > 1, "ClassName must not be empty");                               \
	static_assert(sizeof(#BaseClass) > 1, "BaseClass must not be empty");                               \
                                                                                                        \
	extern "C" {                                                                                        \
                                                                                                        \
	void cppscript_register(CppScriptInfo *info) {                                                      \
		std::memset(info, 0, sizeof(*info));                                                             \
		std::strncpy(info->class_name, #ClassName, CPP_NAME_MAX - 1);                                   \
		std::strncpy(info->base_class, #BaseClass, CPP_NAME_MAX - 1);                                   \
		info->is_tool = 1;                                                                              \
		ScriptClassInfo ci(info);                                                                       \
		ClassName::_bind(ci);                                                                           \
		ci.bind_method("_ready", 0, CPP_TYPE_NIL);                                                      \
		ci.bind_method("_process", 1, CPP_TYPE_NIL);                                                    \
		ci.bind_method("_physics_process", 1, CPP_TYPE_NIL);                                            \
		ci.bind_method("_enter_tree", 0, CPP_TYPE_NIL);                                                 \
		ci.bind_method("_exit_tree", 0, CPP_TYPE_NIL);                                                  \
	}                                                                                                   \
                                                                                                        \
	void *cppscript_create(const CppEngineAPI *api, void *owner) {                                      \
		ClassName *inst = new ClassName();                                                               \
		inst->_init(api, owner);                                                                        \
		return static_cast<void *>(inst);                                                               \
	}                                                                                                   \
                                                                                                        \
	void cppscript_destroy(void *instance) {                                                            \
		delete static_cast<ClassName *>(instance);                                                      \
	}                                                                                                   \
                                                                                                        \
	void cppscript_notification(void *instance, int what) {                                             \
		ClassName *self = static_cast<ClassName *>(instance);                                            \
		switch (what) {                                                                                 \
			case CPPSCRIPT_NOTIFICATION_READY:                                                          \
				self->_ready();                                                                         \
				break;                                                                                  \
			case CPPSCRIPT_NOTIFICATION_PROCESS:                                                        \
				self->_process(self->_engine ? self->_engine->get_process_delta_time(self->_owner) : 0); \
				break;                                                                                  \
			case CPPSCRIPT_NOTIFICATION_PHYSICS_PROCESS:                                                \
				self->_physics_process(                                                                  \
						self->_engine ? self->_engine->get_physics_process_delta_time(self->_owner) : 0); \
				break;                                                                                  \
			case CPPSCRIPT_NOTIFICATION_ENTER_TREE:                                                     \
				self->_enter_tree();                                                                    \
				break;                                                                                  \
			case CPPSCRIPT_NOTIFICATION_EXIT_TREE:                                                      \
				self->_exit_tree();                                                                     \
				break;                                                                                  \
			default:                                                                                    \
				self->_notification(what);                                                               \
				break;                                                                                  \
		}                                                                                               \
	}                                                                                                   \
                                                                                                        \
	int cppscript_set(void *instance, const char *name, const CppVariant *value) {                      \
		return static_cast<ClassName *>(instance)->_set_property(name, value) ? 1 : 0;                  \
	}                                                                                                   \
                                                                                                        \
	int cppscript_get(void *instance, const char *name, CppVariant *out) {                              \
		return static_cast<ClassName *>(instance)->_get_property(name, out) ? 1 : 0;                    \
	}                                                                                                   \
                                                                                                        \
	int cppscript_call(void *instance, const char *method,                                              \
			const CppVariant *args, int arg_count, CppVariant *ret) {                                   \
		return static_cast<ClassName *>(instance)->_call_method(method, args, arg_count, ret) ? 0 : -1; \
	}                                                                                                   \
                                                                                                        \
	} /* extern "C" */
