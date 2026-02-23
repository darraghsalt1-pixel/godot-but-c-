/**************************************************************************/
/*  cppscript.cpp                                                         */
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

#include "cppscript.h"

#include "cppscript_compiler.h"
#include "cppscript_language.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/os/os.h"

// ============================================================================
// Variant type conversion helpers
// ============================================================================

static Variant::Type _cppscript_variant_type(CppScriptVariantType p_type) {
	switch (p_type) {
		case CPPSCRIPT_TYPE_NIL:
			return Variant::NIL;
		case CPPSCRIPT_TYPE_BOOL:
			return Variant::BOOL;
		case CPPSCRIPT_TYPE_INT:
			return Variant::INT;
		case CPPSCRIPT_TYPE_FLOAT:
			return Variant::FLOAT;
		case CPPSCRIPT_TYPE_STRING:
			return Variant::STRING;
		case CPPSCRIPT_TYPE_VECTOR2:
			return Variant::VECTOR2;
		case CPPSCRIPT_TYPE_VECTOR2I:
			return Variant::VECTOR2I;
		case CPPSCRIPT_TYPE_RECT2:
			return Variant::RECT2;
		case CPPSCRIPT_TYPE_RECT2I:
			return Variant::RECT2I;
		case CPPSCRIPT_TYPE_VECTOR3:
			return Variant::VECTOR3;
		case CPPSCRIPT_TYPE_VECTOR3I:
			return Variant::VECTOR3I;
		case CPPSCRIPT_TYPE_TRANSFORM2D:
			return Variant::TRANSFORM2D;
		case CPPSCRIPT_TYPE_VECTOR4:
			return Variant::VECTOR4;
		case CPPSCRIPT_TYPE_VECTOR4I:
			return Variant::VECTOR4I;
		case CPPSCRIPT_TYPE_PLANE:
			return Variant::PLANE;
		case CPPSCRIPT_TYPE_QUATERNION:
			return Variant::QUATERNION;
		case CPPSCRIPT_TYPE_AABB:
			return Variant::AABB;
		case CPPSCRIPT_TYPE_BASIS:
			return Variant::BASIS;
		case CPPSCRIPT_TYPE_TRANSFORM3D:
			return Variant::TRANSFORM3D;
		case CPPSCRIPT_TYPE_PROJECTION:
			return Variant::PROJECTION;
		case CPPSCRIPT_TYPE_COLOR:
			return Variant::COLOR;
		case CPPSCRIPT_TYPE_STRING_NAME:
			return Variant::STRING_NAME;
		case CPPSCRIPT_TYPE_NODE_PATH:
			return Variant::NODE_PATH;
		case CPPSCRIPT_TYPE_RID:
			return Variant::RID;
		case CPPSCRIPT_TYPE_OBJECT:
			return Variant::OBJECT;
		case CPPSCRIPT_TYPE_CALLABLE:
			return Variant::CALLABLE;
		case CPPSCRIPT_TYPE_SIGNAL:
			return Variant::SIGNAL;
		case CPPSCRIPT_TYPE_DICTIONARY:
			return Variant::DICTIONARY;
		case CPPSCRIPT_TYPE_ARRAY:
			return Variant::ARRAY;
		default:
			return Variant::NIL;
	}
}

static PropertyHint _cppscript_property_hint(CppScriptPropertyHint p_hint) {
	switch (p_hint) {
		case CPPSCRIPT_PROPERTY_HINT_NONE:
			return PROPERTY_HINT_NONE;
		case CPPSCRIPT_PROPERTY_HINT_RANGE:
			return PROPERTY_HINT_RANGE;
		case CPPSCRIPT_PROPERTY_HINT_ENUM:
			return PROPERTY_HINT_ENUM;
		case CPPSCRIPT_PROPERTY_HINT_FILE:
			return PROPERTY_HINT_FILE;
		case CPPSCRIPT_PROPERTY_HINT_DIR:
			return PROPERTY_HINT_DIR;
		case CPPSCRIPT_PROPERTY_HINT_GLOBAL_FILE:
			return PROPERTY_HINT_GLOBAL_FILE;
		case CPPSCRIPT_PROPERTY_HINT_GLOBAL_DIR:
			return PROPERTY_HINT_GLOBAL_DIR;
		case CPPSCRIPT_PROPERTY_HINT_MULTILINE_TEXT:
			return PROPERTY_HINT_MULTILINE_TEXT;
		case CPPSCRIPT_PROPERTY_HINT_COLOR_NO_ALPHA:
			return PROPERTY_HINT_COLOR_NO_ALPHA;
		default:
			return PROPERTY_HINT_NONE;
	}
}

// ============================================================================
// CppScript
// ============================================================================

void CppScript::_bind_methods() {
}

CppScript::CppScript() {
}

CppScript::~CppScript() {
	_unload_library();
}

Error CppScript::_compile() {
	CppScriptCompiler *compiler = CppScriptLanguage::get_singleton()->get_compiler();
	if (!compiler) {
		ERR_PRINT("CppScript: No compiler available.");
		return ERR_UNAVAILABLE;
	}

	String project_path = ProjectSettings::get_singleton()->get_resource_path();

	so_path = compiler->compile(path, project_path);
	if (so_path.is_empty()) {
		compilation_failed = true;
		valid = false;
		ERR_PRINT("CppScript: Compilation failed for: " + path);
		return ERR_COMPILATION_FAILED;
	}

	compilation_failed = false;
	return OK;
}

Error CppScript::_load_library() {
	if (so_path.is_empty()) {
		return ERR_FILE_NOT_FOUND;
	}

	// Unload previous library if any.
	_unload_library();

	Error err = OS::get_singleton()->open_dynamic_library(so_path, library_handle);
	if (err != OK) {
		ERR_PRINT("CppScript: Failed to load compiled library: " + so_path);
		library_handle = nullptr;
		return err;
	}

	// Get the entry point.
	void *symbol = nullptr;
	err = OS::get_singleton()->get_dynamic_library_symbol_handle(library_handle, "cppscript_get_entry_point", symbol);
	if (err != OK || symbol == nullptr) {
		ERR_PRINT("CppScript: Failed to find cppscript_get_entry_point in: " + so_path);
		OS::get_singleton()->close_dynamic_library(library_handle);
		library_handle = nullptr;
		return ERR_INVALID_DATA;
	}

	typedef CppScriptEntryPoint *(*EntryPointFunc)();
	EntryPointFunc get_entry = (EntryPointFunc)symbol;
	entry_point = get_entry();

	if (!entry_point) {
		ERR_PRINT("CppScript: Entry point returned null in: " + so_path);
		OS::get_singleton()->close_dynamic_library(library_handle);
		library_handle = nullptr;
		return ERR_INVALID_DATA;
	}

	if (entry_point->api_version != CPPSCRIPT_API_VERSION) {
		ERR_PRINT("CppScript: API version mismatch in: " + so_path +
				" (expected " + itos(CPPSCRIPT_API_VERSION) +
				", got " + itos(entry_point->api_version) + ")");
		OS::get_singleton()->close_dynamic_library(library_handle);
		library_handle = nullptr;
		entry_point = nullptr;
		return ERR_INVALID_DATA;
	}

	// Get class info.
	class_info = entry_point->get_class_info();
	if (!class_info) {
		ERR_PRINT("CppScript: get_class_info returned null in: " + so_path);
		OS::get_singleton()->close_dynamic_library(library_handle);
		library_handle = nullptr;
		entry_point = nullptr;
		return ERR_INVALID_DATA;
	}

	// Set metadata.
	if (class_info->base_type) {
		base_type = StringName(class_info->base_type);
	} else {
		base_type = StringName("Object");
	}

	if (class_info->class_name) {
		class_name_internal = StringName(class_info->class_name);
	}

	tool = class_info->is_tool;
	valid = true;

	_update_member_cache();

	return OK;
}

void CppScript::_unload_library() {
	if (library_handle) {
		entry_point = nullptr;
		class_info = nullptr;
		OS::get_singleton()->close_dynamic_library(library_handle);
		library_handle = nullptr;
	}
	valid = false;
}

void CppScript::_update_member_cache() {
	properties_cache.clear();
	methods_cache.clear();
	signals_cache.clear();
	member_indices.clear();

	if (!class_info) {
		return;
	}

	// Cache properties.
	for (int i = 0; i < class_info->property_count; i++) {
		const CppScriptPropertyInfo &prop = class_info->properties[i];
		PropertyInfo pi;
		pi.name = String(prop.name);
		pi.type = _cppscript_variant_type(prop.type);
		pi.hint = _cppscript_property_hint(prop.hint);
		pi.hint_string = prop.hint_string ? String(prop.hint_string) : String();
		pi.usage = prop.usage;
		properties_cache.push_back(pi);
		member_indices[StringName(prop.name)] = i;
	}

	// Cache methods.
	for (int i = 0; i < class_info->method_count; i++) {
		const CppScriptMethodInfo &meth = class_info->methods[i];
		MethodInfo mi;
		mi.name = String(meth.name);
		mi.flags = meth.flags;
		mi.return_val.type = _cppscript_variant_type(meth.return_type);
		for (int j = 0; j < meth.argument_count; j++) {
			PropertyInfo arg;
			arg.name = String(meth.arguments[j].name);
			arg.type = _cppscript_variant_type(meth.arguments[j].type);
			mi.arguments.push_back(arg);
		}
		methods_cache.push_back(mi);
	}

	// Cache signals.
	for (int i = 0; i < class_info->signal_count; i++) {
		const CppScriptSignalInfo &sig = class_info->signals[i];
		MethodInfo si;
		si.name = String(sig.name);
		for (int j = 0; j < sig.argument_count; j++) {
			PropertyInfo arg;
			arg.name = String(sig.arguments[j].name);
			arg.type = _cppscript_variant_type(sig.arguments[j].type);
			si.arguments.push_back(arg);
		}
		signals_cache.push_back(si);
	}
}

Error CppScript::load_source_code_internal(const String &p_path) {
	Error err;
	Ref<FileAccess> f = FileAccess::open(p_path, FileAccess::READ, &err);
	ERR_FAIL_COND_V_MSG(err != OK, err, "Cannot open CppScript source: " + p_path);

	uint64_t len = f->get_length();
	Vector<uint8_t> buf;
	buf.resize(len + 1);
	uint8_t *w = buf.ptrw();
	uint64_t r = f->get_buffer(w, len);
	ERR_FAIL_COND_V(r != len, ERR_CANT_OPEN);
	w[len] = 0;

	String s;
	if (s.append_utf8((const char *)w, len) != OK) {
		ERR_FAIL_V_MSG(ERR_INVALID_DATA, "Script is not valid UTF-8: " + p_path);
	}

	source = s;
	path = p_path;
	return OK;
}

Variant CppScript::_get_default_value_for_type(Variant::Type p_type) const {
	switch (p_type) {
		case Variant::BOOL:
			return false;
		case Variant::INT:
			return 0;
		case Variant::FLOAT:
			return 0.0;
		case Variant::STRING:
			return String();
		case Variant::VECTOR2:
			return Vector2();
		case Variant::VECTOR3:
			return Vector3();
		case Variant::COLOR:
			return Color();
		default:
			return Variant();
	}
}

bool CppScript::can_instantiate() const {
	return valid && (tool || !ScriptServer::is_scripting_enabled());
}

Ref<Script> CppScript::get_base_script() const {
	return Ref<Script>();
}

StringName CppScript::get_global_name() const {
	return class_name_internal;
}

bool CppScript::inherits_script(const Ref<Script> &p_script) const {
	return false;
}

StringName CppScript::get_instance_base_type() const {
	return base_type;
}

ScriptInstance *CppScript::instance_create(Object *p_this) {
	if (!valid || !entry_point) {
		return nullptr;
	}

	CppScriptInstance *instance = memnew(CppScriptInstance);
	instance->owner = p_this;
	instance->owner_id = p_this->get_instance_id();
	instance->script = Ref<CppScript>(this);

	// Create the native C++ instance.
	instance->native_instance = entry_point->create_instance();
	if (!instance->native_instance) {
		memdelete(instance);
		ERR_PRINT("CppScript: Failed to create native instance for: " + path);
		return nullptr;
	}

	instances.insert(p_this);

	return instance;
}

bool CppScript::instance_has(const Object *p_this) const {
	return instances.has(const_cast<Object *>(p_this));
}

bool CppScript::has_source_code() const {
	return !source.is_empty();
}

String CppScript::get_source_code() const {
	return source;
}

void CppScript::set_source_code(const String &p_code) {
	if (source == p_code) {
		return;
	}
	source = p_code;
}

Error CppScript::reload(bool p_keep_state) {
	// Recompile and reload.
	Error err = _compile();
	if (err != OK) {
		return err;
	}

	err = _load_library();
	if (err != OK) {
		return err;
	}

	return OK;
}

#ifdef TOOLS_ENABLED
StringName CppScript::get_doc_class_name() const {
	return class_name_internal;
}

Vector<DocData::ClassDoc> CppScript::get_documentation() const {
	return Vector<DocData::ClassDoc>();
}

String CppScript::get_class_icon_path() const {
	return String();
}
#endif

bool CppScript::has_method(const StringName &p_method) const {
	for (const MethodInfo &mi : methods_cache) {
		if (mi.name == p_method) {
			return true;
		}
	}
	return false;
}

bool CppScript::has_static_method(const StringName &p_method) const {
	return false;
}

int CppScript::get_script_method_argument_count(const StringName &p_method, bool *r_is_valid) const {
	for (const MethodInfo &mi : methods_cache) {
		if (mi.name == p_method) {
			if (r_is_valid) {
				*r_is_valid = true;
			}
			return mi.arguments.size();
		}
	}
	if (r_is_valid) {
		*r_is_valid = false;
	}
	return 0;
}

MethodInfo CppScript::get_method_info(const StringName &p_method) const {
	for (const MethodInfo &mi : methods_cache) {
		if (mi.name == p_method) {
			return mi;
		}
	}
	return MethodInfo();
}

bool CppScript::is_tool() const {
	return tool;
}

bool CppScript::is_valid() const {
	return valid;
}

bool CppScript::is_abstract() const {
	return false;
}

ScriptLanguage *CppScript::get_language() const {
	return CppScriptLanguage::get_singleton();
}

bool CppScript::has_script_signal(const StringName &p_signal) const {
	for (const MethodInfo &si : signals_cache) {
		if (si.name == p_signal) {
			return true;
		}
	}
	return false;
}

void CppScript::get_script_signal_list(List<MethodInfo> *r_signals) const {
	for (const MethodInfo &si : signals_cache) {
		r_signals->push_back(si);
	}
}

bool CppScript::get_property_default_value(const StringName &p_property, Variant &r_value) const {
	for (const PropertyInfo &pi : properties_cache) {
		if (pi.name == p_property) {
			r_value = _get_default_value_for_type(pi.type);
			return true;
		}
	}
	return false;
}

void CppScript::get_script_method_list(List<MethodInfo> *p_list) const {
	for (const MethodInfo &mi : methods_cache) {
		p_list->push_back(mi);
	}
}

void CppScript::get_script_property_list(List<PropertyInfo> *p_list) const {
	for (const PropertyInfo &pi : properties_cache) {
		p_list->push_back(pi);
	}
}

const Variant CppScript::get_rpc_config() const {
	return rpc_config;
}

Error CppScript::compile() {
	return reload(false);
}

// ============================================================================
// CppScriptInstance
// ============================================================================

CppScriptInstance::CppScriptInstance() {
}

CppScriptInstance::~CppScriptInstance() {
	if (native_instance && script.is_valid() && script->entry_point) {
		script->entry_point->destroy_instance(native_instance);
		native_instance = nullptr;
	}
	if (script.is_valid()) {
		script->instances.erase(owner);
	}
}

bool CppScriptInstance::set(const StringName &p_name, const Variant &p_value) {
	if (!script.is_valid() || !script->class_info || !native_instance) {
		return false;
	}

	for (int i = 0; i < script->class_info->property_count; i++) {
		const CppScriptPropertyInfo &prop = script->class_info->properties[i];
		if (String(prop.name) == String(p_name)) {
			if (prop.setter) {
				// Convert Variant to the native type and call setter.
				Variant::Type vtype = _cppscript_variant_type(prop.type);
				switch (vtype) {
					case Variant::BOOL: {
						bool val = p_value;
						return prop.setter(native_instance, &val);
					}
					case Variant::INT: {
						int64_t val = p_value;
						return prop.setter(native_instance, &val);
					}
					case Variant::FLOAT: {
						double val = p_value;
						return prop.setter(native_instance, &val);
					}
					case Variant::STRING: {
						String val = p_value;
						return prop.setter(native_instance, &val);
					}
					case Variant::VECTOR2: {
						Vector2 val = p_value;
						return prop.setter(native_instance, &val);
					}
					case Variant::VECTOR3: {
						Vector3 val = p_value;
						return prop.setter(native_instance, &val);
					}
					case Variant::COLOR: {
						Color val = p_value;
						return prop.setter(native_instance, &val);
					}
					default: {
						// For unsupported types, try passing the Variant directly.
						return prop.setter(native_instance, &p_value);
					}
				}
			}
			return false;
		}
	}
	return false;
}

bool CppScriptInstance::get(const StringName &p_name, Variant &r_ret) const {
	if (!script.is_valid() || !script->class_info || !native_instance) {
		return false;
	}

	for (int i = 0; i < script->class_info->property_count; i++) {
		const CppScriptPropertyInfo &prop = script->class_info->properties[i];
		if (String(prop.name) == String(p_name)) {
			if (prop.getter) {
				Variant::Type vtype = _cppscript_variant_type(prop.type);
				switch (vtype) {
					case Variant::BOOL: {
						bool val = false;
						if (prop.getter(native_instance, &val)) {
							r_ret = val;
							return true;
						}
						return false;
					}
					case Variant::INT: {
						int64_t val = 0;
						if (prop.getter(native_instance, &val)) {
							r_ret = val;
							return true;
						}
						return false;
					}
					case Variant::FLOAT: {
						double val = 0.0;
						if (prop.getter(native_instance, &val)) {
							r_ret = val;
							return true;
						}
						return false;
					}
					case Variant::STRING: {
						String val;
						if (prop.getter(native_instance, &val)) {
							r_ret = val;
							return true;
						}
						return false;
					}
					case Variant::VECTOR2: {
						Vector2 val;
						if (prop.getter(native_instance, &val)) {
							r_ret = val;
							return true;
						}
						return false;
					}
					case Variant::VECTOR3: {
						Vector3 val;
						if (prop.getter(native_instance, &val)) {
							r_ret = val;
							return true;
						}
						return false;
					}
					case Variant::COLOR: {
						Color val;
						if (prop.getter(native_instance, &val)) {
							r_ret = val;
							return true;
						}
						return false;
					}
					default: {
						return false;
					}
				}
			}
			return false;
		}
	}
	return false;
}

void CppScriptInstance::get_property_list(List<PropertyInfo> *p_properties) const {
	if (script.is_valid()) {
		script->get_script_property_list(p_properties);
	}
}

Variant::Type CppScriptInstance::get_property_type(const StringName &p_name, bool *r_is_valid) const {
	if (script.is_valid()) {
		for (const PropertyInfo &pi : script->properties_cache) {
			if (pi.name == p_name) {
				if (r_is_valid) {
					*r_is_valid = true;
				}
				return pi.type;
			}
		}
	}
	if (r_is_valid) {
		*r_is_valid = false;
	}
	return Variant::NIL;
}

void CppScriptInstance::validate_property(PropertyInfo &p_property) const {
}

bool CppScriptInstance::property_can_revert(const StringName &p_name) const {
	return false;
}

bool CppScriptInstance::property_get_revert(const StringName &p_name, Variant &r_ret) const {
	return false;
}

void CppScriptInstance::get_method_list(List<MethodInfo> *p_list) const {
	if (script.is_valid()) {
		script->get_script_method_list(p_list);
	}
}

bool CppScriptInstance::has_method(const StringName &p_method) const {
	if (script.is_valid()) {
		return script->has_method(p_method);
	}
	return false;
}

int CppScriptInstance::get_method_argument_count(const StringName &p_method, bool *r_is_valid) const {
	if (script.is_valid()) {
		return script->get_script_method_argument_count(p_method, r_is_valid);
	}
	if (r_is_valid) {
		*r_is_valid = false;
	}
	return 0;
}

Variant CppScriptInstance::callp(const StringName &p_method, const Variant **p_args, int p_argcount, Callable::CallError &r_error) {
	if (!script.is_valid() || !script->class_info || !native_instance) {
		r_error.error = Callable::CallError::CALL_ERROR_INSTANCE_IS_NULL;
		return Variant();
	}

	// Find the method in class_info.
	for (int i = 0; i < script->class_info->method_count; i++) {
		const CppScriptMethodInfo &meth = script->class_info->methods[i];
		if (String(meth.name) == String(p_method)) {
			if (meth.call) {
				Variant ret;
				if (meth.call(native_instance, (const void **)p_args, p_argcount, &ret)) {
					r_error.error = Callable::CallError::CALL_OK;
					return ret;
				} else {
					r_error.error = Callable::CallError::CALL_ERROR_INVALID_METHOD;
					return Variant();
				}
			}
		}
	}

	r_error.error = Callable::CallError::CALL_ERROR_INVALID_METHOD;
	return Variant();
}

void CppScriptInstance::notification(int p_notification, bool p_reversed) {
	if (script.is_valid() && script->entry_point && script->entry_point->notification_handler && native_instance) {
		script->entry_point->notification_handler(native_instance, p_notification);
	}
}

String CppScriptInstance::to_string(bool *r_valid) {
	if (script.is_valid() && script->entry_point && script->entry_point->to_string_handler && native_instance) {
		const char *str = script->entry_point->to_string_handler(native_instance);
		if (str) {
			if (r_valid) {
				*r_valid = true;
			}
			return String(str);
		}
	}
	if (r_valid) {
		*r_valid = false;
	}
	return String();
}

Ref<Script> CppScriptInstance::get_script() const {
	return script;
}

ScriptLanguage *CppScriptInstance::get_language() {
	return CppScriptLanguage::get_singleton();
}

const Variant CppScriptInstance::get_rpc_config() const {
	if (script.is_valid()) {
		return script->get_rpc_config();
	}
	return Variant();
}

// ============================================================================
// ResourceFormatLoaderCppScript
// ============================================================================

Ref<Resource> ResourceFormatLoaderCppScript::load(const String &p_path, const String &p_original_path, Error *r_error, bool p_use_sub_threads, float *r_progress, CacheMode p_cache_mode) {
	Ref<CppScript> script;
	script.instantiate();

	Error err = script->load_source_code_internal(p_path);
	if (err != OK) {
		if (r_error) {
			*r_error = err;
		}
		return Ref<Resource>();
	}

	script->set_path(p_original_path.is_empty() ? p_path : p_original_path);

	// Attempt to compile and load.
	err = script->reload(false);
	if (err != OK) {
		// Even if compilation fails, return the script with source code so it can be edited.
		WARN_PRINT("CppScript: Failed to compile " + p_path + ". Script will be available for editing but not execution.");
	}

	if (r_error) {
		*r_error = OK;
	}
	return script;
}

void ResourceFormatLoaderCppScript::get_recognized_extensions(List<String> *p_extensions) const {
	p_extensions->push_back("cpp");
}

bool ResourceFormatLoaderCppScript::handles_type(const String &p_type) const {
	return p_type == "Script" || p_type == "CppScript";
}

String ResourceFormatLoaderCppScript::get_resource_type(const String &p_path) const {
	String ext = p_path.get_extension().to_lower();
	if (ext == "cpp") {
		return "CppScript";
	}
	return String();
}

// ============================================================================
// ResourceFormatSaverCppScript
// ============================================================================

Error ResourceFormatSaverCppScript::save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) {
	Ref<CppScript> script = p_resource;
	ERR_FAIL_COND_V(script.is_null(), ERR_INVALID_PARAMETER);

	String source = script->get_source_code();

	{
		Error err;
		Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::WRITE, &err);
		ERR_FAIL_COND_V_MSG(err != OK, err, "Cannot save CppScript to file: " + p_path);
		file->store_string(source);
		if (file->get_error() != OK && file->get_error() != ERR_FILE_EOF) {
			return ERR_CANT_CREATE;
		}
	}

	return OK;
}

void ResourceFormatSaverCppScript::get_recognized_extensions(const Ref<Resource> &p_resource, List<String> *p_extensions) const {
	if (Object::cast_to<CppScript>(*p_resource)) {
		p_extensions->push_back("cpp");
	}
}

bool ResourceFormatSaverCppScript::recognize(const Ref<Resource> &p_resource) const {
	return Object::cast_to<CppScript>(*p_resource) != nullptr;
}
