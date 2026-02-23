/**************************************************************************/
/*  cppscript_language.cpp                                                */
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

void CppScriptLanguage::_bind_methods() {
}

CppScriptLanguage::CppScriptLanguage() {
	ERR_FAIL_COND(singleton);
	singleton = this;
	compiler = memnew(CppScriptCompiler);
}

CppScriptLanguage::~CppScriptLanguage() {
	if (compiler) {
		memdelete(compiler);
		compiler = nullptr;
	}
	singleton = nullptr;
}

String CppScriptLanguage::get_name() const {
	return "C++";
}

void CppScriptLanguage::init() {
	if (compiler) {
		compiler->initialize();
	}
}

String CppScriptLanguage::get_type() const {
	return "CppScript";
}

String CppScriptLanguage::get_extension() const {
	return "cpp";
}

void CppScriptLanguage::finish() {
	if (compiler) {
		compiler->finalize();
	}
}

Vector<String> CppScriptLanguage::get_reserved_words() const {
	Vector<String> words;
	// C++ reserved words.
	static const char *_reserved_words[] = {
		"alignas", "alignof", "and", "and_eq", "asm", "auto",
		"bitand", "bitor", "bool", "break",
		"case", "catch", "char", "char8_t", "char16_t", "char32_t",
		"class", "compl", "concept", "const", "consteval", "constexpr",
		"constinit", "const_cast", "continue", "co_await", "co_return", "co_yield",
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
		// CppScript macros.
		"CPPSCRIPT_REGISTER", "CPPSCRIPT_PROPERTY", "CPPSCRIPT_REGISTER_SIMPLE",
		nullptr
	};

	const char **w = _reserved_words;
	while (*w) {
		words.push_back(String(*w));
		w++;
	}
	return words;
}

bool CppScriptLanguage::is_control_flow_keyword(const String &p_keyword) const {
	return p_keyword == "if" || p_keyword == "else" || p_keyword == "for" ||
			p_keyword == "while" || p_keyword == "do" || p_keyword == "switch" ||
			p_keyword == "case" || p_keyword == "break" || p_keyword == "continue" ||
			p_keyword == "return" || p_keyword == "goto" || p_keyword == "throw" ||
			p_keyword == "try" || p_keyword == "catch";
}

Vector<String> CppScriptLanguage::get_comment_delimiters() const {
	Vector<String> delimiters;
	delimiters.push_back("//");
	delimiters.push_back("/* */");
	return delimiters;
}

Vector<String> CppScriptLanguage::get_doc_comment_delimiters() const {
	Vector<String> delimiters;
	delimiters.push_back("///");
	delimiters.push_back("/** */");
	return delimiters;
}

Vector<String> CppScriptLanguage::get_string_delimiters() const {
	Vector<String> delimiters;
	delimiters.push_back("\" \"");
	delimiters.push_back("' '");
	return delimiters;
}

Ref<Script> CppScriptLanguage::make_template(const String &p_template, const String &p_class_name, const String &p_base_class_name) const {
	Ref<CppScript> script;
	script.instantiate();
	String processed_template = p_template;

	processed_template = processed_template.replace("_CLASS_", p_class_name);
	processed_template = processed_template.replace("_BASE_", p_base_class_name);

	script->set_source_code(processed_template);
	return script;
}

Vector<ScriptLanguage::ScriptTemplate> CppScriptLanguage::get_built_in_templates(const StringName &p_object) {
	Vector<ScriptTemplate> templates;

	ScriptTemplate default_template;
	default_template.inherit = String(p_object);
	default_template.name = "Default";
	default_template.description = "Basic C++ script template with _notification handler.";
	default_template.content =
			"#include <cppscript_api.h>\n"
			"\n"
			"// C++ Script for Godot Engine\n"
			"// Base type: _BASE_\n"
			"\n"
			"class _CLASS_ {\n"
			"public:\n"
			"\t// Called when the node receives a notification.\n"
			"\tvoid _notification(int p_what) {\n"
			"\t\tswitch (p_what) {\n"
			"\t\t\tcase CPPSCRIPT_NOTIFICATION_READY:\n"
			"\t\t\t\t// Called when the node is ready.\n"
			"\t\t\t\tbreak;\n"
			"\t\t\tcase CPPSCRIPT_NOTIFICATION_PROCESS:\n"
			"\t\t\t\t// Called every frame.\n"
			"\t\t\t\tbreak;\n"
			"\t\t}\n"
			"\t}\n"
			"};\n"
			"\n"
			"CPPSCRIPT_REGISTER_SIMPLE(_CLASS_, _BASE_, false)\n";
	default_template.origin = TemplateLocation::TEMPLATE_BUILT_IN;

	templates.push_back(default_template);

	ScriptTemplate tool_template;
	tool_template.inherit = String(p_object);
	tool_template.name = "Tool";
	tool_template.description = "C++ tool script that runs in the editor.";
	tool_template.content =
			"#include <cppscript_api.h>\n"
			"\n"
			"// C++ Tool Script for Godot Engine (runs in editor)\n"
			"// Base type: _BASE_\n"
			"\n"
			"class _CLASS_ {\n"
			"public:\n"
			"\tvoid _notification(int p_what) {\n"
			"\t\tswitch (p_what) {\n"
			"\t\t\tcase CPPSCRIPT_NOTIFICATION_READY:\n"
			"\t\t\t\tbreak;\n"
			"\t\t\tcase CPPSCRIPT_NOTIFICATION_PROCESS:\n"
			"\t\t\t\tbreak;\n"
			"\t\t}\n"
			"\t}\n"
			"};\n"
			"\n"
			"CPPSCRIPT_REGISTER_SIMPLE(_CLASS_, _BASE_, true)\n";
	tool_template.origin = TemplateLocation::TEMPLATE_BUILT_IN;

	templates.push_back(tool_template);

	ScriptTemplate properties_template;
	properties_template.inherit = String(p_object);
	properties_template.name = "With Properties";
	properties_template.description = "C++ script with exported properties.";
	properties_template.content =
			"#include <cppscript_api.h>\n"
			"\n"
			"// C++ Script with Properties for Godot Engine\n"
			"// Base type: _BASE_\n"
			"\n"
			"class _CLASS_ {\n"
			"public:\n"
			"\tfloat speed = 5.0f;\n"
			"\tint health = 100;\n"
			"\n"
			"\tvoid _notification(int p_what) {\n"
			"\t\tswitch (p_what) {\n"
			"\t\t\tcase CPPSCRIPT_NOTIFICATION_READY:\n"
			"\t\t\t\tbreak;\n"
			"\t\t\tcase CPPSCRIPT_NOTIFICATION_PROCESS:\n"
			"\t\t\t\tbreak;\n"
			"\t\t}\n"
			"\t}\n"
			"};\n"
			"\n"
			"CPPSCRIPT_PROPERTIES_BEGIN(_CLASS_)\n"
			"\tCPPSCRIPT_PROPERTY(_CLASS_, speed, CPPSCRIPT_TYPE_FLOAT, CPPSCRIPT_PROPERTY_HINT_RANGE, \"0,100,0.1\")\n"
			"\tCPPSCRIPT_PROPERTY(_CLASS_, health, CPPSCRIPT_TYPE_INT, CPPSCRIPT_PROPERTY_HINT_RANGE, \"0,1000,1\")\n"
			"CPPSCRIPT_PROPERTIES_END()\n"
			"\n"
			"CPPSCRIPT_REGISTER(_CLASS_, _BASE_) {\n"
			"\tCPPSCRIPT_SET_CLASS_INFO(_CLASS_, _BASE_, false, 2, 0, 0)\n"
			"}\n";
	properties_template.origin = TemplateLocation::TEMPLATE_BUILT_IN;

	templates.push_back(properties_template);

	return templates;
}

bool CppScriptLanguage::is_using_templates() {
	return true;
}

bool CppScriptLanguage::validate(const String &p_script, const String &p_path, List<String> *r_functions, List<ScriptLanguage::ScriptError> *r_errors, List<ScriptLanguage::Warning> *r_warnings, HashSet<int> *r_safe_lines) const {
	// Basic validation: check for required elements.
	if (p_script.is_empty()) {
		if (r_errors) {
			ScriptError err;
			err.line = 0;
			err.column = 0;
			err.message = "Empty source file.";
			r_errors->push_back(err);
		}
		return false;
	}

	// Check for the API header include.
	if (!p_script.contains("cppscript_api.h")) {
		if (r_warnings) {
			Warning warn;
			warn.start_line = 0;
			warn.end_line = 0;
			warn.code = 1;
			warn.string_code = "missing_include";
			warn.message = "Script should include <cppscript_api.h>.";
			r_warnings->push_back(warn);
		}
	}

	// Check for registration macro.
	if (!p_script.contains("CPPSCRIPT_REGISTER") && !p_script.contains("cppscript_get_entry_point")) {
		if (r_errors) {
			ScriptError err;
			err.line = 0;
			err.column = 0;
			err.message = "Script must use CPPSCRIPT_REGISTER or CPPSCRIPT_REGISTER_SIMPLE macro.";
			r_errors->push_back(err);
		}
		return false;
	}

	return true;
}

bool CppScriptLanguage::supports_builtin_mode() const {
	return false; // C++ scripts must be external files.
}

bool CppScriptLanguage::supports_documentation() const {
	return false;
}

int CppScriptLanguage::find_function(const String &p_function, const String &p_code) const {
	// Try to find a function definition in C++ code.
	String search = p_function + "(";
	int idx = p_code.find(search);
	if (idx >= 0) {
		// Count lines up to this point.
		int line = 0;
		for (int i = 0; i < idx; i++) {
			if (p_code[i] == '\n') {
				line++;
			}
		}
		return line;
	}
	return -1;
}

String CppScriptLanguage::make_function(const String &p_class, const String &p_name, const PackedStringArray &p_args) const {
	String func = "\tvoid " + p_name + "(";
	for (int i = 0; i < p_args.size(); i++) {
		if (i > 0) {
			func += ", ";
		}
		// Default to Variant-like parameter.
		func += "/* " + p_args[i] + " */";
	}
	func += ") {\n\t\t// TODO: Implement.\n\t}\n";
	return func;
}

void CppScriptLanguage::auto_indent_code(String &p_code, int p_from_line, int p_to_line) const {
	// Basic C++ auto-indentation based on braces.
	Vector<String> lines = p_code.split("\n");
	int indent = 0;

	// Calculate initial indent level.
	for (int i = 0; i < p_from_line && i < lines.size(); i++) {
		String line = lines[i].strip_edges();
		for (int j = 0; j < line.length(); j++) {
			if (line[j] == '{') {
				indent++;
			} else if (line[j] == '}') {
				indent--;
			}
		}
	}

	for (int i = p_from_line; i <= p_to_line && i < lines.size(); i++) {
		String line = lines[i].strip_edges();

		if (line.begins_with("}")) {
			indent--;
		}

		String tabs;
		for (int j = 0; j < indent; j++) {
			tabs += "\t";
		}
		lines.write[i] = tabs + line;

		for (int j = 0; j < line.length(); j++) {
			if (line[j] == '{') {
				indent++;
			} else if (line[j] == '}' && j > 0) {
				indent--;
			}
		}
	}

	p_code = String("\n").join(lines);
}

void CppScriptLanguage::add_global_constant(const StringName &p_variable, const Variant &p_value) {
}

void CppScriptLanguage::add_named_global_constant(const StringName &p_name, const Variant &p_value) {
	named_globals[p_name] = p_value;
}

void CppScriptLanguage::remove_named_global_constant(const StringName &p_name) {
	named_globals.erase(p_name);
}

/* DEBUGGER FUNCTIONS */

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

void CppScriptLanguage::debug_get_stack_level_locals(int p_level, List<String> *p_locals, List<Variant> *p_values, int p_max_subitems, int p_max_depth) {
}

void CppScriptLanguage::debug_get_stack_level_members(int p_level, List<String> *p_members, List<Variant> *p_values, int p_max_subitems, int p_max_depth) {
}

void CppScriptLanguage::debug_get_globals(List<String> *p_globals, List<Variant> *p_values, int p_max_subitems, int p_max_depth) {
}

String CppScriptLanguage::debug_parse_stack_level_expression(int p_level, const String &p_expression, int p_max_subitems, int p_max_depth) {
	return String();
}

void CppScriptLanguage::reload_all_scripts() {
}

void CppScriptLanguage::reload_scripts(const Array &p_scripts, bool p_soft_reload) {
}

void CppScriptLanguage::reload_tool_script(const Ref<Script> &p_script, bool p_soft_reload) {
	Ref<CppScript> cpp_script = p_script;
	if (cpp_script.is_valid()) {
		cpp_script->reload(false);
	}
}

void CppScriptLanguage::get_recognized_extensions(List<String> *p_extensions) const {
	p_extensions->push_back("cpp");
}

void CppScriptLanguage::get_public_functions(List<MethodInfo> *p_functions) const {
}

void CppScriptLanguage::get_public_constants(List<Pair<String, Variant>> *p_constants) const {
}

void CppScriptLanguage::get_public_annotations(List<MethodInfo> *p_annotations) const {
}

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

bool CppScriptLanguage::handles_global_class_type(const String &p_type) const {
	return p_type == "CppScript";
}

String CppScriptLanguage::get_global_class_name(const String &p_path, String *r_base_type, String *r_icon_path, bool *r_is_abstract, bool *r_is_tool) const {
	if (p_path.get_extension().to_lower() != "cpp") {
		return String();
	}

	// Try to extract class name from source.
	Error err;
	Ref<FileAccess> f = FileAccess::open(p_path, FileAccess::READ, &err);
	if (err != OK) {
		return String();
	}

	String source = f->get_as_utf8_string();

	// Look for CPPSCRIPT_REGISTER_SIMPLE(ClassName, BaseType, ...)
	int idx = source.find("CPPSCRIPT_REGISTER_SIMPLE(");
	if (idx >= 0) {
		int paren_start = idx + String("CPPSCRIPT_REGISTER_SIMPLE(").length();
		int comma = source.find(",", paren_start);
		if (comma >= 0) {
			String class_name = source.substr(paren_start, comma - paren_start).strip_edges();
			if (r_base_type) {
				int comma2 = source.find(",", comma + 1);
				if (comma2 >= 0) {
					*r_base_type = source.substr(comma + 1, comma2 - comma - 1).strip_edges();
				}
			}
			if (r_is_abstract) {
				*r_is_abstract = false;
			}
			if (r_is_tool) {
				*r_is_tool = source.contains("true");
			}
			return class_name;
		}
	}

	// Look for CPPSCRIPT_REGISTER(ClassName, BaseType)
	idx = source.find("CPPSCRIPT_REGISTER(");
	if (idx >= 0) {
		int paren_start = idx + String("CPPSCRIPT_REGISTER(").length();
		int comma = source.find(",", paren_start);
		if (comma >= 0) {
			String class_name = source.substr(paren_start, comma - paren_start).strip_edges();
			int paren_end = source.find(")", comma);
			if (paren_end >= 0 && r_base_type) {
				*r_base_type = source.substr(comma + 1, paren_end - comma - 1).strip_edges();
			}
			if (r_is_abstract) {
				*r_is_abstract = false;
			}
			return class_name;
		}
	}

	return String();
}
