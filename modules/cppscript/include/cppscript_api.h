/**************************************************************************/
/*  cppscript_api.h                                                       */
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

// This header is included by user C++ scripts to access the scripting API.
// It provides macros and base infrastructure for writing C++ scripts that
// integrate with the Godot engine's scripting system.

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

// ============================================================================
// Variant type enumeration (mirrors Godot's Variant::Type)
// ============================================================================

enum CppScriptVariantType {
	CPPSCRIPT_TYPE_NIL = 0,
	CPPSCRIPT_TYPE_BOOL,
	CPPSCRIPT_TYPE_INT,
	CPPSCRIPT_TYPE_FLOAT,
	CPPSCRIPT_TYPE_STRING,
	CPPSCRIPT_TYPE_VECTOR2,
	CPPSCRIPT_TYPE_VECTOR2I,
	CPPSCRIPT_TYPE_RECT2,
	CPPSCRIPT_TYPE_RECT2I,
	CPPSCRIPT_TYPE_VECTOR3,
	CPPSCRIPT_TYPE_VECTOR3I,
	CPPSCRIPT_TYPE_TRANSFORM2D,
	CPPSCRIPT_TYPE_VECTOR4,
	CPPSCRIPT_TYPE_VECTOR4I,
	CPPSCRIPT_TYPE_PLANE,
	CPPSCRIPT_TYPE_QUATERNION,
	CPPSCRIPT_TYPE_AABB,
	CPPSCRIPT_TYPE_BASIS,
	CPPSCRIPT_TYPE_TRANSFORM3D,
	CPPSCRIPT_TYPE_PROJECTION,
	CPPSCRIPT_TYPE_COLOR,
	CPPSCRIPT_TYPE_STRING_NAME,
	CPPSCRIPT_TYPE_NODE_PATH,
	CPPSCRIPT_TYPE_RID,
	CPPSCRIPT_TYPE_OBJECT,
	CPPSCRIPT_TYPE_CALLABLE,
	CPPSCRIPT_TYPE_SIGNAL,
	CPPSCRIPT_TYPE_DICTIONARY,
	CPPSCRIPT_TYPE_ARRAY,
	CPPSCRIPT_TYPE_MAX,
};

// ============================================================================
// Property hint enumeration (mirrors Godot's PropertyHint)
// ============================================================================

enum CppScriptPropertyHint {
	CPPSCRIPT_PROPERTY_HINT_NONE = 0,
	CPPSCRIPT_PROPERTY_HINT_RANGE,
	CPPSCRIPT_PROPERTY_HINT_ENUM,
	CPPSCRIPT_PROPERTY_HINT_FILE,
	CPPSCRIPT_PROPERTY_HINT_DIR,
	CPPSCRIPT_PROPERTY_HINT_GLOBAL_FILE,
	CPPSCRIPT_PROPERTY_HINT_GLOBAL_DIR,
	CPPSCRIPT_PROPERTY_HINT_MULTILINE_TEXT,
	CPPSCRIPT_PROPERTY_HINT_COLOR_NO_ALPHA,
};

// ============================================================================
// Property usage flags (mirrors Godot's PropertyUsageFlags)
// ============================================================================

enum CppScriptPropertyUsage {
	CPPSCRIPT_PROPERTY_USAGE_NONE = 0,
	CPPSCRIPT_PROPERTY_USAGE_STORAGE = 2,
	CPPSCRIPT_PROPERTY_USAGE_EDITOR = 4,
	CPPSCRIPT_PROPERTY_USAGE_DEFAULT = 2 | 4,
	CPPSCRIPT_PROPERTY_USAGE_SCRIPT_VARIABLE = 4096,
};

// ============================================================================
// Method flags (mirrors Godot's MethodFlags)
// ============================================================================

enum CppScriptMethodFlags {
	CPPSCRIPT_METHOD_FLAG_NORMAL = 1,
	CPPSCRIPT_METHOD_FLAG_VIRTUAL = 32,
	CPPSCRIPT_METHOD_FLAG_CONST = 64,
};

// ============================================================================
// Property info structure
// ============================================================================

struct CppScriptPropertyInfo {
	const char *name;
	CppScriptVariantType type;
	CppScriptPropertyHint hint;
	const char *hint_string;
	uint32_t usage;

	// Property getter/setter function pointers.
	// These operate on a void* pointing to the script instance data.
	bool (*getter)(void *instance, void *r_value);
	bool (*setter)(void *instance, const void *p_value);
};

// ============================================================================
// Method argument info
// ============================================================================

struct CppScriptArgInfo {
	const char *name;
	CppScriptVariantType type;
};

// ============================================================================
// Method info structure
// ============================================================================

struct CppScriptMethodInfo {
	const char *name;
	uint32_t flags;
	CppScriptVariantType return_type;
	int argument_count;
	CppScriptArgInfo *arguments;

	// Method call function pointer.
	// instance: pointer to script instance data
	// p_args: array of pointers to variant-like values
	// p_argcount: number of arguments
	// r_return: pointer to store return value
	// Returns true on success, false on error.
	bool (*call)(void *instance, const void **p_args, int p_argcount, void *r_return);
};

// ============================================================================
// Signal info structure
// ============================================================================

struct CppScriptSignalInfo {
	const char *name;
	int argument_count;
	CppScriptArgInfo *arguments;
};

// ============================================================================
// Class info structure - returned by scripts to describe themselves
// ============================================================================

struct CppScriptClassInfo {
	const char *class_name;
	const char *base_type; // e.g. "Node3D", "CharacterBody3D"
	bool is_tool;

	int property_count;
	CppScriptPropertyInfo *properties;

	int method_count;
	CppScriptMethodInfo *methods;

	int signal_count;
	CppScriptSignalInfo *signals;
};

// ============================================================================
// Notification callback type
// ============================================================================

typedef void (*CppScriptNotificationFunc)(void *instance, int p_what);

// ============================================================================
// To-string callback type
// ============================================================================

typedef const char *(*CppScriptToStringFunc)(void *instance);

// ============================================================================
// Script entry point structure
// Each compiled .so exports this via cppscript_get_entry_point()
// ============================================================================

struct CppScriptEntryPoint {
	int api_version; // Must be CPPSCRIPT_API_VERSION

	// Create a new instance of the scripted class.
	// Returns an opaque pointer to the instance data.
	void *(*create_instance)();

	// Destroy an instance.
	void (*destroy_instance)(void *instance);

	// Get class info (properties, methods, signals, etc.)
	CppScriptClassInfo *(*get_class_info)();

	// Notification handler
	CppScriptNotificationFunc notification_handler;

	// To-string handler (optional, can be nullptr)
	CppScriptToStringFunc to_string_handler;
};

#define CPPSCRIPT_API_VERSION 1

// ============================================================================
// Export macro - makes the entry point visible from the shared library
// ============================================================================

#ifdef _WIN32
#define CPPSCRIPT_EXPORT __declspec(dllexport)
#else
#define CPPSCRIPT_EXPORT __attribute__((visibility("default")))
#endif

// ============================================================================
// Helper macros for defining C++ scripts
// ============================================================================

// Main registration macro - call at file scope after your class definition
#define CPPSCRIPT_REGISTER(m_class, m_base_type)                                              \
	static CppScriptClassInfo _cppscript_class_info_##m_class;                                \
	static bool _cppscript_class_info_initialized_##m_class = false;                          \
                                                                                              \
	static void _cppscript_init_class_info_##m_class();                                       \
                                                                                              \
	static void *_cppscript_create_##m_class() {                                              \
		return new m_class();                                                                  \
	}                                                                                         \
                                                                                              \
	static void _cppscript_destroy_##m_class(void *p_instance) {                              \
		delete static_cast<m_class *>(p_instance);                                             \
	}                                                                                         \
                                                                                              \
	static CppScriptClassInfo *_cppscript_get_class_info_##m_class() {                        \
		if (!_cppscript_class_info_initialized_##m_class) {                                    \
			_cppscript_init_class_info_##m_class();                                            \
			_cppscript_class_info_initialized_##m_class = true;                                \
		}                                                                                     \
		return &_cppscript_class_info_##m_class;                                               \
	}                                                                                         \
                                                                                              \
	static void _cppscript_notification_##m_class(void *p_instance, int p_what) {             \
		static_cast<m_class *>(p_instance)->_notification(p_what);                              \
	}                                                                                         \
                                                                                              \
	static CppScriptEntryPoint _cppscript_entry_##m_class = {                                 \
		CPPSCRIPT_API_VERSION,                                                                 \
		_cppscript_create_##m_class,                                                           \
		_cppscript_destroy_##m_class,                                                          \
		_cppscript_get_class_info_##m_class,                                                   \
		_cppscript_notification_##m_class,                                                     \
		nullptr,                                                                               \
	};                                                                                        \
                                                                                              \
	extern "C" CPPSCRIPT_EXPORT CppScriptEntryPoint *cppscript_get_entry_point() {            \
		return &_cppscript_entry_##m_class;                                                    \
	}                                                                                         \
                                                                                              \
	static void _cppscript_init_class_info_##m_class()

// Begin property list
#define CPPSCRIPT_PROPERTIES_BEGIN(m_class)                                   \
	static CppScriptPropertyInfo _cppscript_props_##m_class[] = {

// Define a property
#define CPPSCRIPT_PROPERTY(m_class, m_name, m_type, m_hint, m_hint_string)   \
	{                                                                         \
		#m_name,                                                              \
		m_type,                                                               \
		m_hint,                                                               \
		m_hint_string,                                                        \
		CPPSCRIPT_PROPERTY_USAGE_DEFAULT | CPPSCRIPT_PROPERTY_USAGE_SCRIPT_VARIABLE, \
		[](void *inst, void *r_val) -> bool {                                 \
			*static_cast<decltype(m_class::m_name) *>(r_val) =                \
				static_cast<m_class *>(inst)->m_name;                          \
			return true;                                                      \
		},                                                                    \
		[](void *inst, const void *p_val) -> bool {                           \
			static_cast<m_class *>(inst)->m_name =                            \
				*static_cast<const decltype(m_class::m_name) *>(p_val);       \
			return true;                                                      \
		},                                                                    \
	},

// End property list
#define CPPSCRIPT_PROPERTIES_END()  \
	};

// Begin method list
#define CPPSCRIPT_METHODS_BEGIN(m_class)                                      \
	static CppScriptMethodInfo _cppscript_methods_##m_class[] = {

// End method list
#define CPPSCRIPT_METHODS_END()  \
	};

// Begin signal list
#define CPPSCRIPT_SIGNALS_BEGIN(m_class)                                      \
	static CppScriptSignalInfo _cppscript_signals_##m_class[] = {

// End signal list
#define CPPSCRIPT_SIGNALS_END()  \
	};

// Helper to set class info in the init function body
#define CPPSCRIPT_SET_CLASS_INFO(m_class, m_base, m_tool, m_nprop, m_nmeth, m_nsig)  \
	_cppscript_class_info_##m_class.class_name = #m_class;                           \
	_cppscript_class_info_##m_class.base_type = #m_base;                             \
	_cppscript_class_info_##m_class.is_tool = m_tool;                                \
	_cppscript_class_info_##m_class.property_count = m_nprop;                        \
	_cppscript_class_info_##m_class.properties = (m_nprop > 0) ? _cppscript_props_##m_class : nullptr; \
	_cppscript_class_info_##m_class.method_count = m_nmeth;                          \
	_cppscript_class_info_##m_class.methods = (m_nmeth > 0) ? _cppscript_methods_##m_class : nullptr; \
	_cppscript_class_info_##m_class.signal_count = m_nsig;                           \
	_cppscript_class_info_##m_class.signals = (m_nsig > 0) ? _cppscript_signals_##m_class : nullptr;

// Convenience: simple class with only properties, no methods/signals
#define CPPSCRIPT_REGISTER_SIMPLE(m_class, m_base_type, m_is_tool)                   \
	CPPSCRIPT_REGISTER(m_class, m_base_type) {                                       \
		_cppscript_class_info_##m_class.class_name = #m_class;                        \
		_cppscript_class_info_##m_class.base_type = #m_base_type;                     \
		_cppscript_class_info_##m_class.is_tool = m_is_tool;                          \
		_cppscript_class_info_##m_class.property_count = 0;                           \
		_cppscript_class_info_##m_class.properties = nullptr;                         \
		_cppscript_class_info_##m_class.method_count = 0;                             \
		_cppscript_class_info_##m_class.methods = nullptr;                            \
		_cppscript_class_info_##m_class.signal_count = 0;                             \
		_cppscript_class_info_##m_class.signals = nullptr;                            \
	}

// Godot notification constants that scripts can use
#define CPPSCRIPT_NOTIFICATION_POSTINITIALIZE 0
#define CPPSCRIPT_NOTIFICATION_PREDELETE 1
#define CPPSCRIPT_NOTIFICATION_ENTER_TREE 10
#define CPPSCRIPT_NOTIFICATION_EXIT_TREE 11
#define CPPSCRIPT_NOTIFICATION_READY 13
#define CPPSCRIPT_NOTIFICATION_PROCESS 17
#define CPPSCRIPT_NOTIFICATION_PHYSICS_PROCESS 18
#define CPPSCRIPT_NOTIFICATION_DRAW 30
#define CPPSCRIPT_NOTIFICATION_VISIBILITY_CHANGED 31
