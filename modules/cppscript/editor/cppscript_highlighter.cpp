/**************************************************************************/
/*  cppscript_highlighter.cpp                                             */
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

#include "cppscript_highlighter.h"

#include "editor/themes/editor_scale.h"
#include "scene/gui/text_edit.h"

void CppScriptSyntaxHighlighter::_update_cache() {
	keywords.clear();
	types.clear();
	preprocessor_words.clear();

	font_color = Color(0.87, 0.87, 0.87);
	symbol_color = Color(0.67, 0.79, 1.0);
	function_color = Color(0.34, 0.70, 0.92);
	number_color = Color(0.63, 0.98, 0.63);
	member_color = Color(0.75, 0.63, 0.84);
	string_color = Color(1.0, 0.83, 0.53);
	comment_color = Color(0.5, 0.6, 0.5);
	preprocessor_color = Color(0.73, 0.55, 0.82);
	keyword_color = Color(1.0, 0.44, 0.52);
	type_color = Color(0.26, 0.88, 0.69);

	// C++ keywords.
	const char *kw[] = {
		"alignas", "alignof", "and", "and_eq", "asm", "auto",
		"bitand", "bitor", "break",
		"case", "catch", "class", "compl", "concept", "const", "consteval",
		"constexpr", "constinit", "const_cast", "continue", "co_await",
		"co_return", "co_yield",
		"decltype", "default", "delete", "do", "dynamic_cast",
		"else", "enum", "explicit", "export", "extern",
		"false", "for", "friend",
		"goto",
		"if", "inline",
		"mutable",
		"namespace", "new", "noexcept", "not", "not_eq", "nullptr",
		"operator", "or", "or_eq",
		"private", "protected", "public",
		"register", "reinterpret_cast", "requires", "return",
		"sizeof", "static", "static_assert", "static_cast", "struct", "switch",
		"template", "this", "thread_local", "throw", "true", "try",
		"typedef", "typeid", "typename",
		"union", "using",
		"virtual", "volatile",
		"while",
		"xor", "xor_eq",
		"override", "final",
		nullptr
	};

	for (const char **w = kw; *w; w++) {
		keywords[StringName(*w)] = keyword_color;
	}

	// Built-in types.
	const char *tp[] = {
		"void", "bool", "char", "char8_t", "char16_t", "char32_t",
		"int", "short", "long", "signed", "unsigned",
		"float", "double",
		"wchar_t", "size_t", "int8_t", "int16_t", "int32_t", "int64_t",
		"uint8_t", "uint16_t", "uint32_t", "uint64_t",
		"string", "vector", "map", "set", "array",
		// CppScript macros.
		"CPPSCRIPT_REGISTER", "CPPSCRIPT_REGISTER_SIMPLE",
		"CPPSCRIPT_PROPERTY", "CPPSCRIPT_PROPERTIES_BEGIN", "CPPSCRIPT_PROPERTIES_END",
		"CPPSCRIPT_METHODS_BEGIN", "CPPSCRIPT_METHODS_END",
		"CPPSCRIPT_SIGNALS_BEGIN", "CPPSCRIPT_SIGNALS_END",
		"CPPSCRIPT_SET_CLASS_INFO",
		// Notification constants.
		"CPPSCRIPT_NOTIFICATION_READY", "CPPSCRIPT_NOTIFICATION_PROCESS",
		"CPPSCRIPT_NOTIFICATION_PHYSICS_PROCESS", "CPPSCRIPT_NOTIFICATION_ENTER_TREE",
		"CPPSCRIPT_NOTIFICATION_EXIT_TREE", "CPPSCRIPT_NOTIFICATION_DRAW",
		nullptr
	};

	for (const char **t = tp; *t; t++) {
		types[StringName(*t)] = type_color;
	}

	// Preprocessor keywords.
	const char *pp[] = {
		"#include", "#define", "#undef", "#ifdef", "#ifndef", "#if", "#else",
		"#elif", "#endif", "#pragma",
		nullptr
	};

	for (const char **p = pp; *p; p++) {
		preprocessor_words[StringName(*p)] = preprocessor_color;
	}
}

Dictionary CppScriptSyntaxHighlighter::_get_line_syntax_highlighting_impl(int p_line) {
	Dictionary color_map;

	TextEdit *te = get_text_edit();
	if (!te) {
		return color_map;
	}

	String str = te->get_line(p_line);
	int len = str.length();

	if (len == 0) {
		return color_map;
	}

	// Check for preprocessor lines.
	String stripped = str.strip_edges();
	if (stripped.begins_with("#")) {
		Dictionary col;
		col["color"] = preprocessor_color;
		color_map[0] = col;
		return color_map;
	}

	bool in_string = false;
	bool in_char = false;
	bool in_line_comment = false;
	int word_start = -1;

	for (int i = 0; i < len; i++) {
		char32_t c = str[i];

		// Handle block comments.
		if (in_block_comment) {
			Dictionary col;
			col["color"] = comment_color;
			color_map[i] = col;
			if (i + 1 < len && c == '*' && str[i + 1] == '/') {
				in_block_comment = false;
				i++; // Skip the '/'.
			}
			continue;
		}

		// Line comments.
		if (!in_string && !in_char && i + 1 < len && c == '/' && str[i + 1] == '/') {
			Dictionary col;
			col["color"] = comment_color;
			color_map[i] = col;
			in_line_comment = true;
			break;
		}

		// Block comment start.
		if (!in_string && !in_char && i + 1 < len && c == '/' && str[i + 1] == '*') {
			in_block_comment = true;
			Dictionary col;
			col["color"] = comment_color;
			color_map[i] = col;
			continue;
		}

		// Strings.
		if (!in_line_comment && !in_char && c == '"' && (i == 0 || str[i - 1] != '\\')) {
			if (in_string) {
				in_string = false;
			} else {
				in_string = true;
				Dictionary col;
				col["color"] = string_color;
				color_map[i] = col;
			}
			continue;
		}

		// Character literals.
		if (!in_line_comment && !in_string && c == '\'' && (i == 0 || str[i - 1] != '\\')) {
			if (in_char) {
				in_char = false;
			} else {
				in_char = true;
				Dictionary col;
				col["color"] = string_color;
				color_map[i] = col;
			}
			continue;
		}

		if (in_string || in_char) {
			continue;
		}

		// Numbers.
		if ((c >= '0' && c <= '9') || (c == '.' && i + 1 < len && str[i + 1] >= '0' && str[i + 1] <= '9')) {
			if (word_start == -1) {
				bool is_prev_alpha = (i > 0) && (str[i - 1] == '_' || (str[i - 1] >= 'a' && str[i - 1] <= 'z') || (str[i - 1] >= 'A' && str[i - 1] <= 'Z'));
				if (!is_prev_alpha) {
					Dictionary col;
					col["color"] = number_color;
					color_map[i] = col;

					// Skip the whole number.
					while (i + 1 < len && ((str[i + 1] >= '0' && str[i + 1] <= '9') || str[i + 1] == '.' || str[i + 1] == 'f' || str[i + 1] == 'x' || str[i + 1] == 'X' ||
												   (str[i + 1] >= 'a' && str[i + 1] <= 'f') || (str[i + 1] >= 'A' && str[i + 1] <= 'F') || str[i + 1] == 'l' || str[i + 1] == 'L' || str[i + 1] == 'u' || str[i + 1] == 'U')) {
						i++;
					}
					Dictionary col2;
					col2["color"] = font_color;
					color_map[i + 1] = col2;
					continue;
				}
			}
		}

		// Words (identifiers, keywords, types).
		bool is_word_char = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (c >= '0' && c <= '9');
		if (is_word_char) {
			if (word_start == -1) {
				word_start = i;
			}
		} else {
			if (word_start != -1) {
				String word = str.substr(word_start, i - word_start);
				StringName word_sn = StringName(word);

				Color col = font_color;
				if (keywords.has(word_sn)) {
					col = keywords[word_sn];
				} else if (types.has(word_sn)) {
					col = types[word_sn];
				} else if (c == '(') {
					col = function_color;
				}

				Dictionary d;
				d["color"] = col;
				color_map[word_start] = d;

				Dictionary d2;
				d2["color"] = font_color;
				color_map[i] = d2;

				word_start = -1;
			}

			// Symbols.
			if (c == '{' || c == '}' || c == '(' || c == ')' || c == '[' || c == ']' ||
					c == ';' || c == ',' || c == '.' || c == ':' || c == '?' ||
					c == '+' || c == '-' || c == '*' || c == '/' || c == '%' ||
					c == '=' || c == '<' || c == '>' || c == '!' || c == '&' || c == '|' || c == '^' || c == '~') {
				Dictionary d;
				d["color"] = symbol_color;
				color_map[i] = d;

				Dictionary d2;
				d2["color"] = font_color;
				color_map[i + 1] = d2;
			}
		}
	}

	// Handle trailing word.
	if (word_start != -1) {
		String word = str.substr(word_start, len - word_start);
		StringName word_sn = StringName(word);

		Color col = font_color;
		if (keywords.has(word_sn)) {
			col = keywords[word_sn];
		} else if (types.has(word_sn)) {
			col = types[word_sn];
		}

		Dictionary d;
		d["color"] = col;
		color_map[word_start] = d;
	}

	return color_map;
}

String CppScriptSyntaxHighlighter::_get_name() const {
	return "C++";
}

PackedStringArray CppScriptSyntaxHighlighter::_get_supported_languages() const {
	PackedStringArray languages;
	languages.push_back("C++");
	return languages;
}

Ref<EditorSyntaxHighlighter> CppScriptSyntaxHighlighter::_create() const {
	Ref<CppScriptSyntaxHighlighter> highlighter;
	highlighter.instantiate();
	return highlighter;
}
