/**************************************************************************/
/*  cppscript_language.cpp                                               */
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

#include "cppscript_language.h"

#include "cppscript.h"
#include "cppscript_compiler.h"

#include "core/io/file_access.h"

CppScriptLanguage *CppScriptLanguage::singleton = nullptr;

CppScriptLanguage::CppScriptLanguage() {
	singleton = this;
}

CppScriptLanguage::~CppScriptLanguage() {
	singleton = nullptr;
}

void CppScriptLanguage::_bind_methods() {
}

void CppScriptLanguage::register_script(CppScript *p_script) {
	MutexLock lock(scripts_mutex);
	loaded_scripts.insert(p_script);
}

void CppScriptLanguage::unregister_script(CppScript *p_script) {
	MutexLock lock(scripts_mutex);
	loaded_scripts.erase(p_script);
}

String CppScriptLanguage::get_name() const {
	return "CppScript";
}

void CppScriptLanguage::init() {
	// Nothing extra - compiler is initialized in register_types.
}

String CppScriptLanguage::get_type() const {
	return "CppScript";
}

String CppScriptLanguage::get_extension() const {
	return "cpp";
}

void CppScriptLanguage::finish() {
}

Vector<String> CppScriptLanguage::get_reserved_words() const {
	// C++ keywords for syntax highlighting.
	static const char *keywords[] = {
		"alignas", "alignof", "and", "and_eq", "asm", "auto",
		"bitand", "bitor", "bool", "break",
		"case", "catch", "char", "char8_t", "char16_t", "char32_t",
		"class", "co_await", "co_return", "co_yield", "compl",
		"concept", "const", "consteval", "constexpr", "constinit",
		"const_cast", "continue",
		"decltype", "default", "delete", "do", "double", "dynamic_cast",
		"else", "enum", "explicit", "export", "extern",
		"false", "float", "for", "friend",
		"goto",
		"if", "inline", "int",
		"long",
		"mutable",
		"namespace", "new", "noexcept", "not", "not_eq", "nullptr",
		"operator", "or", "or_eq",
		"private", "protected", "public",
		"register", "reinterpret_cast", "requires", "return",
		"short", "signed", "sizeof", "static", "static_assert",
		"static_cast", "struct", "switch",
		"template", "this", "thread_local", "throw", "true", "try",
		"typedef", "typeid", "typename",
		"union", "unsigned", "using",
		"virtual", "void", "volatile",
		"wchar_t", "while",
		"xor", "xor_eq",
		// Common types
		"int8_t", "int16_t", "int32_t", "int64_t",
		"uint8_t", "uint16_t", "uint32_t", "uint64_t",
		"size_t", "nullptr_t",
		"string", "vector", "map", "set", "array",
		// CppScript specific
		"GodotScript", "CppVec2", "CppVec3", "CppColor", "CppVariant",
		"REGISTER_SCRIPT", "REGISTER_TOOL_SCRIPT",
		"override", "final",
		nullptr
	};

	Vector<String> result;
	for (int i = 0; keywords[i]; i++) {
		result.push_back(String(keywords[i]));
	}
	return result;
}

bool CppScriptLanguage::is_control_flow_keyword(const String &p_string) const {
	return p_string == "if" || p_string == "else" || p_string == "for" ||
			p_string == "while" || p_string == "do" || p_string == "switch" ||
			p_string == "case" || p_string == "break" || p_string == "continue" ||
			p_string == "return" || p_string == "goto" || p_string == "throw" ||
			p_string == "try" || p_string == "catch" || p_string == "default";
}

Vector<String> CppScriptLanguage::get_comment_delimiters() const {
	Vector<String> result;
	result.push_back("//");
	result.push_back("/* */");
	return result;
}

Vector<String> CppScriptLanguage::get_doc_comment_delimiters() const {
	Vector<String> result;
	result.push_back("///");
	result.push_back("/** */");
	return result;
}

Vector<String> CppScriptLanguage::get_string_delimiters() const {
	Vector<String> result;
	result.push_back("\" \"");
	result.push_back("' '");
	return result;
}

Ref<Script> CppScriptLanguage::make_template(const String &p_template,
		const String &p_class_name, const String &p_base_class_name) const {
	Ref<CppScript> script;
	script.instantiate();

	String content = p_template;
	content = content.replace("_CLASS_", p_class_name);
	content = content.replace("_BASE_", p_base_class_name);

	script->set_source_code(content);
	return script;
}

Vector<ScriptLanguage::ScriptTemplate> CppScriptLanguage::get_built_in_templates(const StringName &p_object) {
	Vector<ScriptTemplate> templates;

	// Default template
	{
		ScriptTemplate t;
		t.inherit = String(p_object);
		t.name = "Default";
		t.description = "Basic C++ script template with _ready and _process.";
		t.content = R"(#include "cppscript_api.h"

class _CLASS_ : public GodotScript {
public:
    static void _bind(ScriptClassInfo &info) {
        // Register properties:
        // info.bind_float("speed", 200.0f);
        // info.bind_int("health", 100);

        // Register signals:
        // info.bind_signal("my_signal");
    }

    void _ready() override {
        print("_CLASS_ ready!");
    }

    void _process(double delta) override {
        // Called every frame.
    }
};

REGISTER_SCRIPT(_CLASS_, _BASE_)
)";
		t.origin = TemplateLocation::TEMPLATE_BUILT_IN;
		templates.push_back(t);
	}

	// Node2D template
	if (p_object == StringName("Node2D") || p_object == StringName("CharacterBody2D") ||
			p_object == StringName("RigidBody2D") || p_object == StringName("Area2D")) {
		ScriptTemplate t;
		t.inherit = String(p_object);
		t.name = "2D Movement";
		t.description = "C++ script with 2D movement using input actions.";
		t.content = R"(#include "cppscript_api.h"

class _CLASS_ : public GodotScript {
public:
    float speed = 200.0f;

    static void _bind(ScriptClassInfo &info) {
        info.bind_float("speed", 200.0f);
    }

    void _ready() override {
        print("_CLASS_ ready!");
    }

    void _process(double delta) override {
        double h = get_axis("ui_left", "ui_right");
        double v = get_axis("ui_up", "ui_down");

        CppVec2 pos = get_position_2d();
        pos.x += h * speed * delta;
        pos.y += v * speed * delta;
        set_position_2d(pos);
    }
};

REGISTER_SCRIPT(_CLASS_, _BASE_)
)";
		t.origin = TemplateLocation::TEMPLATE_BUILT_IN;
		templates.push_back(t);
	}

	// Node3D template
	if (p_object == StringName("Node3D") || p_object == StringName("CharacterBody3D")) {
		ScriptTemplate t;
		t.inherit = String(p_object);
		t.name = "3D Movement";
		t.description = "C++ script with 3D movement using input actions.";
		t.content = R"(#include "cppscript_api.h"

class _CLASS_ : public GodotScript {
public:
    float speed = 5.0f;

    static void _bind(ScriptClassInfo &info) {
        info.bind_float("speed", 5.0f);
    }

    void _ready() override {
        print("_CLASS_ ready!");
    }

    void _process(double delta) override {
        double h = get_axis("ui_left", "ui_right");
        double v = get_axis("ui_up", "ui_down");

        CppVec3 pos = get_position_3d();
        pos.x += h * speed * delta;
        pos.z += v * speed * delta;
        set_position_3d(pos);
    }
};

REGISTER_SCRIPT(_CLASS_, _BASE_)
)";
		t.origin = TemplateLocation::TEMPLATE_BUILT_IN;
		templates.push_back(t);
	}

	// Empty template
	{
		ScriptTemplate t;
		t.inherit = String(p_object);
		t.name = "Empty";
		t.description = "Minimal C++ script with no default methods.";
		t.content = R"(#include "cppscript_api.h"

class _CLASS_ : public GodotScript {
public:
    static void _bind(ScriptClassInfo &info) {
    }
};

REGISTER_SCRIPT(_CLASS_, _BASE_)
)";
		t.origin = TemplateLocation::TEMPLATE_BUILT_IN;
		templates.push_back(t);
	}

	return templates;
}

bool CppScriptLanguage::is_using_templates() {
	return true;
}

bool CppScriptLanguage::validate(const String &p_script, const String &p_path,
		List<String> *r_functions, List<ScriptError> *r_errors,
		List<Warning> *r_warnings, HashSet<int> *r_safe_lines) const {
	// Basic validation: check for required elements.
	bool has_include = p_script.find("#include") != -1;
	bool has_register = p_script.find("REGISTER_SCRIPT") != -1 || p_script.find("REGISTER_TOOL_SCRIPT") != -1;

	if (!has_include && r_warnings) {
		Warning w;
		w.start_line = 0;
		w.end_line = 0;
		w.code = 1;
		w.string_code = "missing_include";
		w.message = "Script should #include \"cppscript_api.h\"";
		r_warnings->push_back(w);
	}

	if (!has_register && r_errors) {
		ScriptError e;
		e.line = -1;
		e.message = "Script must use REGISTER_SCRIPT(ClassName, BaseClass) macro.";
		r_errors->push_back(e);
		return false;
	}

	// Try to find function definitions.
	if (r_functions) {
		// Simple regex-free search for common patterns.
		Vector<String> lines = p_script.split("\n");
		for (int i = 0; i < lines.size(); i++) {
			String line = lines[i].strip_edges();
			if (line.begins_with("void _ready()") || line.begins_with("void _process(") ||
					line.begins_with("void _physics_process(") || line.begins_with("void _enter_tree()") ||
					line.begins_with("void _exit_tree()")) {
				// Extract function name.
				int paren = line.find("(");
				if (paren > 5) {
					String func = line.substr(5, paren - 5).strip_edges();
					r_functions->push_back(func);
				}
			}
		}
	}

	return true;
}

bool CppScriptLanguage::supports_builtin_mode() const {
	return false; // C++ scripts need to be in separate files.
}

bool CppScriptLanguage::can_inherit_from_file() const {
	return false;
}

int CppScriptLanguage::find_function(const String &p_function, const String &p_code) const {
	// Search for the function definition.
	String pattern = "void " + p_function + "(";
	Vector<String> lines = p_code.split("\n");
	for (int i = 0; i < lines.size(); i++) {
		if (lines[i].find(pattern) != -1) {
			return i;
		}
	}
	return -1;
}

String CppScriptLanguage::make_function(const String &p_class, const String &p_name,
		const PackedStringArray &p_args) const {
	String func = "    void " + p_name + "(";
	for (int i = 0; i < p_args.size(); i++) {
		if (i > 0) {
			func += ", ";
		}
		// Default to Variant-like types.
		func += "const CppVariant &" + p_args[i];
	}
	func += ") {\n        // TODO: Implement " + p_name + "\n    }\n";
	return func;
}

bool CppScriptLanguage::can_make_function() const {
	return true;
}

ScriptLanguage::ScriptNameCasing CppScriptLanguage::preferred_file_name_casing() const {
	return SCRIPT_NAME_CASING_SNAKE_CASE;
}

void CppScriptLanguage::auto_indent_code(String &p_code, int p_from_line, int p_to_line) const {
	// Basic C-style auto-indentation.
	Vector<String> lines = p_code.split("\n");
	int indent = 0;

	for (int i = 0; i < lines.size(); i++) {
		String line = lines[i].strip_edges();

		// Decrease indent for closing braces.
		if (line.begins_with("}")) {
			indent = MAX(0, indent - 1);
		}

		if (i >= p_from_line && i <= p_to_line) {
			String indented;
			for (int j = 0; j < indent; j++) {
				indented += "    ";
			}
			lines.write[i] = indented + line;
		}

		// Increase indent for opening braces.
		for (int j = 0; j < line.length(); j++) {
			if (line[j] == '{') {
				indent++;
			} else if (line[j] == '}') {
				// Already handled above for line-leading braces.
			}
		}
	}

	p_code = String("\n").join(lines);
}

void CppScriptLanguage::add_global_constant(const StringName &p_variable, const Variant &p_value) {
	// Not applicable for C++ scripts.
}

// --- Debug stubs ---

String CppScriptLanguage::debug_get_error() const {
	return String();
}

int CppScriptLanguage::debug_get_stack_level_count() const {
	return 0;
}

int CppScriptLanguage::debug_get_stack_level_line(int p_level) const {
	return 0;
}

String CppScriptLanguage::debug_get_stack_level_function(int p_level) const {
	return String();
}

String CppScriptLanguage::debug_get_stack_level_source(int p_level) const {
	return String();
}

void CppScriptLanguage::debug_get_stack_level_locals(int p_level, List<String> *p_locals,
		List<Variant> *p_values, int p_max_subitems, int p_max_depth) {
}

void CppScriptLanguage::debug_get_stack_level_members(int p_level, List<String> *p_members,
		List<Variant> *p_values, int p_max_subitems, int p_max_depth) {
}

void CppScriptLanguage::debug_get_globals(List<String> *p_globals, List<Variant> *p_values,
		int p_max_subitems, int p_max_depth) {
}

String CppScriptLanguage::debug_parse_stack_level_expression(int p_level,
		const String &p_expression, int p_max_subitems, int p_max_depth) {
	return String();
}

// --- Reload ---

void CppScriptLanguage::reload_all_scripts() {
	MutexLock lock(scripts_mutex);
	for (CppScript *script : loaded_scripts) {
		if (script) {
			script->hot_reload();
		}
	}
}

void CppScriptLanguage::reload_scripts(const Array &p_scripts, bool p_soft_reload) {
	for (int i = 0; i < p_scripts.size(); i++) {
		Ref<CppScript> script = p_scripts[i];
		if (script.is_valid()) {
			script->reload(p_soft_reload);
		}
	}
}

void CppScriptLanguage::reload_tool_script(const Ref<Script> &p_script, bool p_soft_reload) {
	Ref<CppScript> script = p_script;
	if (script.is_valid()) {
		script->reload(p_soft_reload);
	}
}

// --- Loader ---

void CppScriptLanguage::get_recognized_extensions(List<String> *p_extensions) const {
	p_extensions->push_back("cpp");
}

void CppScriptLanguage::get_public_functions(List<MethodInfo> *p_functions) const {
}

void CppScriptLanguage::get_public_constants(List<Pair<String, Variant>> *p_constants) const {
}

void CppScriptLanguage::get_public_annotations(List<MethodInfo> *p_annotations) const {
}

// --- Profiling stubs ---

void CppScriptLanguage::profiling_start() {
}

void CppScriptLanguage::profiling_stop() {
}

void CppScriptLanguage::profiling_set_save_native_calls(bool p_enable) {
}

int CppScriptLanguage::profiling_get_accumulated_data(ProfilingInfo *p_info_arr, int p_info_max) {
	return 0;
}

int CppScriptLanguage::profiling_get_frame_data(ProfilingInfo *p_info_arr, int p_info_max) {
	return 0;
}

// --- Global class support ---

bool CppScriptLanguage::handles_global_class_type(const String &p_type) const {
	return p_type == "CppScript";
}

String CppScriptLanguage::get_global_class_name(const String &p_path, String *r_base_type,
		String *r_icon_path, bool *r_is_abstract, bool *r_is_tool) const {
	if (p_path.get_extension().to_lower() != "cpp") {
		return String();
	}

	// Try to read the script and extract class name from REGISTER_SCRIPT macro.
	Ref<FileAccess> fa = FileAccess::open(p_path, FileAccess::READ);
	if (fa.is_null()) {
		return String();
	}

	String source = fa->get_as_text();

	// Find REGISTER_SCRIPT(ClassName, BaseClass) or REGISTER_TOOL_SCRIPT(ClassName, BaseClass)
	int reg_pos = source.find("REGISTER_SCRIPT(");
	bool is_tool = false;
	if (reg_pos == -1) {
		reg_pos = source.find("REGISTER_TOOL_SCRIPT(");
		is_tool = true;
	}

	if (reg_pos == -1) {
		return String();
	}

	int paren_open = source.find("(", reg_pos);
	int paren_close = source.find(")", paren_open);
	if (paren_open == -1 || paren_close == -1) {
		return String();
	}

	String args_str = source.substr(paren_open + 1, paren_close - paren_open - 1);
	Vector<String> args = args_str.split(",");
	if (args.size() < 2) {
		return String();
	}

	String cls_name = args[0].strip_edges();
	String base_name = args[1].strip_edges();

	// Remove quotes if present.
	cls_name = cls_name.replace("\"", "");
	base_name = base_name.replace("\"", "");

	if (r_base_type) {
		*r_base_type = base_name;
	}
	if (r_icon_path) {
		*r_icon_path = String();
	}
	if (r_is_abstract) {
		*r_is_abstract = false;
	}
	if (r_is_tool) {
		*r_is_tool = is_tool;
	}

	return cls_name;
}
