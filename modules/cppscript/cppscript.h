/**************************************************************************/
/*  cppscript.h                                                           */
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

#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/object/script_language.h"
#include "core/templates/hash_set.h"
#include "include/cppscript_api.h"

class CppScriptInstance;
class CppScriptLanguage;

class CppScript : public Script {
	GDCLASS(CppScript, Script);

	friend class CppScriptInstance;
	friend class CppScriptLanguage;

	bool tool = false;
	bool valid = false;
	bool compilation_failed = false;

	String source;
	String path;
	String so_path; // Path to compiled shared library.

	void *library_handle = nullptr;
	CppScriptEntryPoint *entry_point = nullptr;
	CppScriptClassInfo *class_info = nullptr;

	StringName base_type;
	StringName class_name_internal;

	HashMap<StringName, int> member_indices;
	List<PropertyInfo> properties_cache;
	List<MethodInfo> methods_cache;
	List<MethodInfo> signals_cache;
	Dictionary rpc_config;

	HashSet<Object *> instances;

	Error _compile();
	Error _load_library();
	void _unload_library();
	void _update_member_cache();

	Variant _get_default_value_for_type(Variant::Type p_type) const;

protected:
	static void _bind_methods();

public:
	virtual bool can_instantiate() const override;

	virtual Ref<Script> get_base_script() const override;
	virtual StringName get_global_name() const override;
	virtual bool inherits_script(const Ref<Script> &p_script) const override;

	virtual StringName get_instance_base_type() const override;
	virtual ScriptInstance *instance_create(Object *p_this) override;
	virtual bool instance_has(const Object *p_this) const override;

	virtual bool has_source_code() const override;
	virtual String get_source_code() const override;
	virtual void set_source_code(const String &p_code) override;
	virtual Error reload(bool p_keep_state = false) override;

#ifdef TOOLS_ENABLED
	virtual StringName get_doc_class_name() const override;
	virtual Vector<DocData::ClassDoc> get_documentation() const override;
	virtual String get_class_icon_path() const override;
#endif

	virtual bool has_method(const StringName &p_method) const override;
	virtual bool has_static_method(const StringName &p_method) const override;
	virtual int get_script_method_argument_count(const StringName &p_method, bool *r_is_valid = nullptr) const override;
	virtual MethodInfo get_method_info(const StringName &p_method) const override;

	virtual bool is_tool() const override;
	virtual bool is_valid() const override;
	virtual bool is_abstract() const override;

	virtual ScriptLanguage *get_language() const override;

	virtual bool has_script_signal(const StringName &p_signal) const override;
	virtual void get_script_signal_list(List<MethodInfo> *r_signals) const override;

	virtual bool get_property_default_value(const StringName &p_property, Variant &r_value) const override;

	virtual void get_script_method_list(List<MethodInfo> *p_list) const override;
	virtual void get_script_property_list(List<PropertyInfo> *p_list) const override;

	virtual const Variant get_rpc_config() const override;

	// CppScript-specific methods.
	Error compile();
	Error load_source_code_internal(const String &p_path);
	bool is_compiled() const { return library_handle != nullptr && entry_point != nullptr; }
	String get_so_path() const { return so_path; }
	CppScriptEntryPoint *get_entry_point() const { return entry_point; }
	CppScriptClassInfo *get_class_info() const { return class_info; }

	CppScript();
	~CppScript();
};

class CppScriptInstance : public ScriptInstance {
	friend class CppScript;
	friend class CppScriptLanguage;

	ObjectID owner_id;
	Object *owner = nullptr;
	Ref<CppScript> script;
	void *native_instance = nullptr; // Pointer to the user's C++ object.

public:
	virtual bool set(const StringName &p_name, const Variant &p_value) override;
	virtual bool get(const StringName &p_name, Variant &r_ret) const override;
	virtual void get_property_list(List<PropertyInfo> *p_properties) const override;
	virtual Variant::Type get_property_type(const StringName &p_name, bool *r_is_valid = nullptr) const override;
	virtual void validate_property(PropertyInfo &p_property) const override;

	virtual bool property_can_revert(const StringName &p_name) const override;
	virtual bool property_get_revert(const StringName &p_name, Variant &r_ret) const override;

	virtual Object *get_owner() override { return owner; }

	virtual void get_method_list(List<MethodInfo> *p_list) const override;
	virtual bool has_method(const StringName &p_method) const override;
	virtual int get_method_argument_count(const StringName &p_method, bool *r_is_valid = nullptr) const override;

	virtual Variant callp(const StringName &p_method, const Variant **p_args, int p_argcount, Callable::CallError &r_error) override;
	virtual void notification(int p_notification, bool p_reversed = false) override;
	virtual String to_string(bool *r_valid) override;

	virtual Ref<Script> get_script() const override;
	virtual ScriptLanguage *get_language() override;

	virtual const Variant get_rpc_config() const override;

	void *get_native_instance() const { return native_instance; }

	CppScriptInstance();
	~CppScriptInstance();
};

// Resource loader for .cpp script files.
class ResourceFormatLoaderCppScript : public ResourceFormatLoader {
	GDSOFTCLASS(ResourceFormatLoaderCppScript, ResourceFormatLoader);

public:
	virtual Ref<Resource> load(const String &p_path, const String &p_original_path = "", Error *r_error = nullptr, bool p_use_sub_threads = false, float *r_progress = nullptr, CacheMode p_cache_mode = CACHE_MODE_REUSE) override;
	virtual void get_recognized_extensions(List<String> *p_extensions) const override;
	virtual bool handles_type(const String &p_type) const override;
	virtual String get_resource_type(const String &p_path) const override;
};

// Resource saver for .cpp script files.
class ResourceFormatSaverCppScript : public ResourceFormatSaver {
	GDSOFTCLASS(ResourceFormatSaverCppScript, ResourceFormatSaver);

public:
	virtual Error save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags = 0) override;
	virtual void get_recognized_extensions(const Ref<Resource> &p_resource, List<String> *p_extensions) const override;
	virtual bool recognize(const Ref<Resource> &p_resource) const override;
};
