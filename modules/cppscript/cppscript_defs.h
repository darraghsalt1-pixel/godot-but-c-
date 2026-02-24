/**************************************************************************/
/*  cppscript_defs.h                                                     */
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

// Shared definitions between the Godot engine CppScript module and
// user-compiled C++ script shared objects. Uses C linkage for ABI stability
// across shared library boundaries.

#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------
// Variant-like type that can cross the .so boundary safely (C ABI).
// ---------------------------------------------------------------------------

typedef enum {
	CPP_TYPE_NIL = 0,
	CPP_TYPE_BOOL,
	CPP_TYPE_INT,
	CPP_TYPE_FLOAT,
	CPP_TYPE_STRING,
	CPP_TYPE_VECTOR2,
	CPP_TYPE_VECTOR3,
	CPP_TYPE_VECTOR2I,
	CPP_TYPE_VECTOR3I,
	CPP_TYPE_RECT2,
	CPP_TYPE_COLOR,
	CPP_TYPE_TRANSFORM2D,
	CPP_TYPE_NODE_PATH,
	CPP_TYPE_OBJECT,
	CPP_TYPE_MAX
} CppVariantType;

typedef struct {
	double x, y;
} CppVec2;

typedef struct {
	double x, y, z;
} CppVec3;

typedef struct {
	int32_t x, y;
} CppVec2i;

typedef struct {
	int32_t x, y, z;
} CppVec3i;

typedef struct {
	double x, y, w, h;
} CppRect2;

typedef struct {
	float r, g, b, a;
} CppColor;

typedef struct {
	// Column-major 2D transform: columns [x, y, origin], each is Vec2.
	CppVec2 columns[3];
} CppTransform2D;

#define CPP_STRING_MAX 1024

typedef struct {
	CppVariantType type;
	union {
		int bool_val;
		int64_t int_val;
		double float_val;
		char string_val[CPP_STRING_MAX];
		CppVec2 vec2_val;
		CppVec3 vec3_val;
		CppVec2i vec2i_val;
		CppVec3i vec3i_val;
		CppRect2 rect2_val;
		CppColor color_val;
		CppTransform2D transform2d_val;
		char node_path_val[CPP_STRING_MAX];
		void *object_val;
	} data;
} CppVariant;

// ---------------------------------------------------------------------------
// Property and method descriptors (filled by user scripts during registration)
// ---------------------------------------------------------------------------

#define CPP_NAME_MAX 256

typedef struct {
	char name[CPP_NAME_MAX];
	CppVariantType type;
	CppVariant default_value;
	char hint_string[CPP_STRING_MAX]; // e.g. "0,100,1" for range hints
	int hint_type; // Maps to Godot PropertyHint enum; 0 = NONE.
} CppPropertyDef;

typedef struct {
	char name[CPP_NAME_MAX];
	int arg_count;
	CppVariantType return_type;
	CppVariantType arg_types[16]; // Max 16 args.
	char arg_names[16][CPP_NAME_MAX];
} CppMethodDef;

typedef struct {
	char name[CPP_NAME_MAX];
	int arg_count;
	CppVariantType arg_types[16];
	char arg_names[16][CPP_NAME_MAX];
} CppSignalDef;

// ---------------------------------------------------------------------------
// Engine API – function table passed from the engine to user scripts so they
// can call back into the engine without linking against it.
// ---------------------------------------------------------------------------

typedef struct CppEngineAPI {
	// --- Printing / logging ---
	void (*print)(const char *message);
	void (*print_error)(const char *message, const char *file, int line);
	void (*print_warning)(const char *message, const char *file, int line);

	// --- Object property access (owner object) ---
	// variant_out / variant_in are CppVariant*.
	int (*object_set)(void *owner, const char *property, const CppVariant *value);
	int (*object_get)(void *owner, const char *property, CppVariant *out);

	// --- Object method calls ---
	// Returns 0 on success, -1 on error.
	int (*object_call)(void *owner, const char *method,
			const CppVariant *args, int arg_count, CppVariant *ret);

	// --- Node tree helpers ---
	void *(*get_node)(void *owner, const char *path); // Returns opaque Object*
	void *(*get_parent)(void *owner);
	int (*get_child_count)(void *owner);
	void *(*get_child)(void *owner, int index);

	// --- Input helpers ---
	int (*is_action_pressed)(const char *action);
	int (*is_action_just_pressed)(const char *action);
	int (*is_action_just_released)(const char *action);
	double (*get_action_strength)(const char *action);
	double (*get_axis)(const char *negative_action, const char *positive_action);

	// --- Scene tree ---
	void (*queue_free)(void *owner);
	double (*get_process_delta_time)(void *owner);
	double (*get_physics_process_delta_time)(void *owner);

	// --- Node2D/Node3D convenience ---
	CppVec2 (*get_position_2d)(void *owner);
	void (*set_position_2d)(void *owner, CppVec2 pos);
	CppVec3 (*get_position_3d)(void *owner);
	void (*set_position_3d)(void *owner, CppVec3 pos);
	double (*get_rotation)(void *owner);
	void (*set_rotation)(void *owner, double radians);
	CppVec2 (*get_scale_2d)(void *owner);
	void (*set_scale_2d)(void *owner, CppVec2 scale);

	// --- Signal emission ---
	int (*emit_signal)(void *owner, const char *signal_name,
			const CppVariant *args, int arg_count);

	// --- Resource loading ---
	// Returns an opaque resource handle. The script should not free it.
	void *(*load_resource)(const char *path);

	// --- Instantiate a scene ---
	void *(*instance_scene)(void *packed_scene_handle);

	// --- Add/remove child ---
	void (*add_child)(void *parent, void *child);
	void (*remove_child)(void *parent, void *child);

	// --- Delta / time ---
	double (*get_time)(void); // Engine run time in seconds

	// --- Math helpers ---
	double (*randf)(void);
	double (*randf_range)(double from, double to);
	int64_t (*randi_range)(int64_t from, int64_t to);
} CppEngineAPI;

// ---------------------------------------------------------------------------
// Script callbacks – exported by the user's compiled .so
// ---------------------------------------------------------------------------

// The maximum number of properties / methods / signals a single script
// can register.
#define CPP_MAX_PROPERTIES 64
#define CPP_MAX_METHODS 64
#define CPP_MAX_SIGNALS 32

// Registration info filled by the script's cppscript_register() function.
typedef struct {
	char class_name[CPP_NAME_MAX];
	char base_class[CPP_NAME_MAX];
	int is_tool; // 1 if this is a tool script (runs in editor)

	CppPropertyDef properties[CPP_MAX_PROPERTIES];
	int property_count;

	CppMethodDef methods[CPP_MAX_METHODS];
	int method_count;

	CppSignalDef signals[CPP_MAX_SIGNALS];
	int signal_count;
} CppScriptInfo;

// Function signatures that a compiled script .so must export.
// cppscript_register: Fill CppScriptInfo with class metadata.
typedef void (*cppscript_register_fn)(CppScriptInfo *info);

// cppscript_create: Create a new script instance. Returns an opaque handle.
// engine_api is a pointer to CppEngineAPI that the script can store.
// owner is the opaque Godot Object* that this script is attached to.
typedef void *(*cppscript_create_fn)(const CppEngineAPI *engine_api, void *owner);

// cppscript_destroy: Destroy a script instance.
typedef void (*cppscript_destroy_fn)(void *instance);

// cppscript_notification: Handle engine notification.
typedef void (*cppscript_notification_fn)(void *instance, int what);

// cppscript_set: Set a property. Returns 1 if handled, 0 if not.
typedef int (*cppscript_set_fn)(void *instance, const char *name, const CppVariant *value);

// cppscript_get: Get a property. Returns 1 if handled, 0 if not.
typedef int (*cppscript_get_fn)(void *instance, const char *name, CppVariant *out);

// cppscript_call: Call a method. Returns 0 on success, -1 if method not found.
typedef int (*cppscript_call_fn)(void *instance, const char *method,
		const CppVariant *args, int arg_count, CppVariant *ret);

// All function pointers bundled for convenience.
typedef struct {
	cppscript_register_fn register_func;
	cppscript_create_fn create_func;
	cppscript_destroy_fn destroy_func;
	cppscript_notification_fn notification_func;
	cppscript_set_fn set_func;
	cppscript_get_fn get_func;
	cppscript_call_fn call_func;
} CppScriptCallbacks;

#ifdef __cplusplus
}
#endif
