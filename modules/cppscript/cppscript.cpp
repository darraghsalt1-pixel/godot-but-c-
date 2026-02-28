/**************************************************************************/
/*  cppscript.cpp                                                        */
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

#include "cppscript_instance.h"
#include "cppscript_language.h"

#include "core/io/file_access.h"
#include "core/os/os.h"

void CppScript::_bind_methods() {
}

static Variant::Type _cpp_type_to_variant(CppVariantType t) {
	switch (t) {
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
		case CPP_TYPE_VECTOR2I:
			return Variant::VECTOR2I;
		case CPP_TYPE_VECTOR3I:
			return Variant::VECTOR3I;
		case CPP_TYPE_RECT2:
			return Variant::RECT2;
		case CPP_TYPE_COLOR:
			return Variant::COLOR;
		case CPP_TYPE_TRANSFORM2D:
			return Variant::TRANSFORM2D;
		case CPP_TYPE_NODE_PATH:
			return Variant::NODE_PATH;
		case CPP_TYPE_OBJECT:
			return Variant::OBJECT;
		default:
			return Variant::NIL;
	}
}

bool CppScript::_compile() {
	CppScriptCompiler *compiler = CppScriptCompiler::get_singleton();
	if (!compiler) {
		return false;
	}

	CppScriptCompiler::CompileResult result = compiler->compile(script_path, source_code);
	if (!result.success) {
		valid = false;
		ERR_PRINT("CppScript: Failed to compile " + script_path + ": " + result.error_output);
		return false;
	}

	CppScriptCompiler::LoadedLibrary lib;
	if (!compiler->load_library(script_path, result.so_path, lib)) {
		valid = false;
		return false;
	}

	library = lib;
	valid = true;
	_update_metadata();
	return true;
}

void CppScript::_update_metadata() {
	if (!library.handle) {
		return;
	}

	class_name = String(library.info.class_name);
	base_class_name = String(library.info.base_class);
	tool_script = library.info.is_tool != 0;

	properties.clear();
	for (int i = 0; i < library.info.property_count; i++) {
		properties.push_back(library.info.properties[i]);
	}

	methods.clear();
	for (int i = 0; i < library.info.method_count; i++) {
		methods.push_back(library.info.methods[i]);
	}

	signals_defined.clear();
	for (int i = 0; i < library.info.signal_count; i++) {
		signals_defined.push_back(library.info.signals[i]);
	}
}

bool CppScript::can_instantiate() const {
	return valid && library.handle != nullptr;
}

Ref<Script> CppScript::get_base_script() const {
	return Ref<Script>();
}

StringName CppScript::get_global_name() const {
	return class_name;
}

bool CppScript::inherits_script(const Ref<Script> &p_script) const {
	return false;
}

StringName CppScript::get_instance_base_type() const {
	if (!base_class_name.is_empty()) {
		return StringName(base_class_name);
	}
	return StringName("Object");
}

ScriptInstance *CppScript::instance_create(Object *p_this) {
	if (!can_instantiate()) {
		return nullptr;
	}

	CppScriptInstance *inst = memnew(CppScriptInstance(p_this, Ref<CppScript>(this)));
	inst->create_native_instance();

	{
		MutexLock lock(instances_mutex);
		instances.insert(p_this);
	}

	return inst;
}

bool CppScript::instance_has(const Object *p_this) const {
	MutexLock lock(instances_mutex);
	return instances.has(const_cast<Object *>(p_this));
}

bool CppScript::has_source_code() const {
	return !source_code.is_empty();
}

String CppScript::get_source_code() const {
	return source_code;
}

void CppScript::set_source_code(const String &p_code) {
	if (source_code == p_code) {
		return;
	}
	source_code = p_code;
}

Error CppScript::reload(bool p_keep_state) {
	// Recompile.
	if (source_code.is_empty() && !script_path.is_empty()) {
		Ref<FileAccess> fa = FileAccess::open(script_path, FileAccess::READ);
		if (fa.is_valid()) {
			source_code = fa->get_as_text();
		}
	}

	valid = false;

	if (!_compile()) {
		return ERR_COMPILATION_FAILED;
	}

	return OK;
}

#ifdef TOOLS_ENABLED
StringName CppScript::get_doc_class_name() const {
	return class_name.is_empty() ? StringName("CppScript") : StringName(class_name);
}

Vector<DocData::ClassDoc> CppScript::get_documentation() const {
	return Vector<DocData::ClassDoc>();
}

String CppScript::get_class_icon_path() const {
	return String();
}
#endif

bool CppScript::has_method(const StringName &p_method) const {
	for (const CppMethodDef &m : methods) {
		if (String(m.name) == String(p_method)) {
			return true;
		}
	}
	return false;
}

MethodInfo CppScript::get_method_info(const StringName &p_method) const {
	for (const CppMethodDef &m : methods) {
		if (String(m.name) == String(p_method)) {
			MethodInfo mi;
			mi.name = p_method;
			mi.return_val.type = _cpp_type_to_variant(m.return_type);
			for (int j = 0; j < m.arg_count && j < 16; j++) {
				PropertyInfo arg;
				arg.name = String(m.arg_names[j]).is_empty() ? "arg" + itos(j) : String(m.arg_names[j]);
				arg.type = _cpp_type_to_variant(m.arg_types[j]);
				mi.arguments.push_back(arg);
			}
			return mi;
		}
	}
	return MethodInfo();
}

bool CppScript::is_tool() const {
	return tool_script;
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
	for (const CppSignalDef &s : signals_defined) {
		if (String(s.name) == String(p_signal)) {
			return true;
		}
	}
	return false;
}

void CppScript::get_script_signal_list(List<MethodInfo> *r_signals) const {
	for (const CppSignalDef &s : signals_defined) {
		MethodInfo mi;
		mi.name = String(s.name);
		for (int j = 0; j < s.arg_count && j < 16; j++) {
			PropertyInfo arg;
			arg.name = String(s.arg_names[j]).is_empty() ? "arg" + itos(j) : String(s.arg_names[j]);
			arg.type = _cpp_type_to_variant(s.arg_types[j]);
			mi.arguments.push_back(arg);
		}
		r_signals->push_back(mi);
	}
}

bool CppScript::get_property_default_value(const StringName &p_property, Variant &r_value) const {
	for (const CppPropertyDef &p : properties) {
		if (String(p.name) == String(p_property)) {
			r_value = CppScriptInstance::cpp_to_variant(p.default_value);
			return true;
		}
	}
	return false;
}

void CppScript::get_script_method_list(List<MethodInfo> *p_list) const {
	for (const CppMethodDef &m : methods) {
		MethodInfo mi;
		mi.name = String(m.name);
		mi.return_val.type = _cpp_type_to_variant(m.return_type);
		for (int j = 0; j < m.arg_count && j < 16; j++) {
			PropertyInfo arg;
			arg.name = String(m.arg_names[j]).is_empty() ? "arg" + itos(j) : String(m.arg_names[j]);
			arg.type = _cpp_type_to_variant(m.arg_types[j]);
			mi.arguments.push_back(arg);
		}
		p_list->push_back(mi);
	}
}

void CppScript::get_script_property_list(List<PropertyInfo> *p_list) const {
	for (const CppPropertyDef &p : properties) {
		PropertyInfo pi;
		pi.name = String(p.name);
		pi.type = _cpp_type_to_variant(p.type);
		pi.hint = (PropertyHint)p.hint_type;
		pi.hint_string = String(p.hint_string);
		p_list->push_back(pi);
	}
}

const Variant CppScript::get_rpc_config() const {
	return Dictionary();
}

void CppScript::hot_reload() {
	// Re-read source from disk.
	if (!script_path.is_empty()) {
		Ref<FileAccess> fa = FileAccess::open(script_path, FileAccess::READ);
		if (fa.is_valid()) {
			source_code = fa->get_as_text();
		}
	}

	// Recompile.
	valid = false;
	if (!_compile()) {
		ERR_PRINT("CppScript: Hot-reload failed for " + script_path);
		return;
	}

	// Recreate all active instances with the new library.
	MutexLock lock(instances_mutex);
	for (Object *obj : instances) {
		ScriptInstance *si = obj->get_script_instance();
		CppScriptInstance *cpp_inst = dynamic_cast<CppScriptInstance *>(si);
		if (cpp_inst) {
			cpp_inst->recreate_native_instance();
		}
	}

	print_verbose("CppScript: Hot-reloaded " + script_path + " (" + itos(instances.size()) + " instances updated)");
}

CppScript::CppScript() {
	library = {};
	// Register with language for hot-reload tracking.
	CppScriptLanguage *lang = CppScriptLanguage::get_singleton();
	if (lang) {
		lang->register_script(this);
	}
}

CppScript::~CppScript() {
	// Unregister from language tracker.
	CppScriptLanguage *lang = CppScriptLanguage::get_singleton();
	if (lang) {
		lang->unregister_script(this);
	}

	CppScriptCompiler *compiler = CppScriptCompiler::get_singleton();
	if (compiler && !script_path.is_empty()) {
		compiler->unload_library(script_path);
	}
}

// ---------------------------------------------------------------------------
// Resource Format Loader
// ---------------------------------------------------------------------------

Ref<Resource> ResourceFormatLoaderCppScript::load(const String &p_path,
		const String &p_original_path, Error *r_error, bool p_use_sub_threads,
		float *r_progress, CacheMode p_cache_mode) {
	Ref<CppScript> script;
	script.instantiate();

	script->script_path = p_path;
	script->set_path(p_path);

	Ref<FileAccess> fa = FileAccess::open(p_path, FileAccess::READ);
	if (fa.is_null()) {
		if (r_error) {
			*r_error = ERR_FILE_NOT_FOUND;
		}
		return Ref<Resource>();
	}

	script->source_code = fa->get_as_text();
	fa.unref();

	Error err = script->reload();
	if (err != OK) {
		// Script failed to compile, but we still return it so the editor can show errors.
		if (r_error) {
			*r_error = err;
		}
	} else {
		if (r_error) {
			*r_error = OK;
		}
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
	if (p_path.get_extension().to_lower() == "cpp") {
		return "CppScript";
	}
	return "";
}

// ---------------------------------------------------------------------------
// Resource Format Saver
// ---------------------------------------------------------------------------

Error ResourceFormatSaverCppScript::save(const Ref<Resource> &p_resource,
		const String &p_path, uint32_t p_flags) {
	Ref<CppScript> script = p_resource;
	ERR_FAIL_COND_V(script.is_null(), ERR_INVALID_PARAMETER);

	String source = script->get_source_code();

	Ref<FileAccess> fa = FileAccess::open(p_path, FileAccess::WRITE);
	ERR_FAIL_COND_V(fa.is_null(), ERR_FILE_CANT_WRITE);

	fa->store_string(source);

	if (fa->get_error() != OK && fa->get_error() != ERR_FILE_EOF) {
		return ERR_FILE_CANT_WRITE;
	}

	return OK;
}

void ResourceFormatSaverCppScript::get_recognized_extensions(
		const Ref<Resource> &p_resource, List<String> *p_extensions) const {
	if (Object::cast_to<CppScript>(*p_resource)) {
		p_extensions->push_back("cpp");
	}
}

bool ResourceFormatSaverCppScript::recognize(const Ref<Resource> &p_resource) const {
	return Object::cast_to<CppScript>(*p_resource) != nullptr;
}
