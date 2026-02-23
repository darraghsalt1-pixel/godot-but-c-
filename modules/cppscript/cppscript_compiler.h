/**************************************************************************/
/*  cppscript_compiler.h                                                  */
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

#include "core/string/ustring.h"
#include "core/templates/hash_map.h"

class CppScriptCompiler {
	String compiler_path;
	String godot_source_path;
	String cache_dir;
	bool compiler_found = false;

	HashMap<String, uint64_t> compilation_cache; // path -> last modified time

	String _find_compiler() const;
	String _get_cache_dir(const String &p_project_path) const;
	String _get_so_path(const String &p_cpp_path, const String &p_project_path) const;
	String _get_include_path() const;
	bool _needs_recompilation(const String &p_cpp_path, const String &p_so_path) const;

public:
	void initialize();
	void finalize();

	// Compile a .cpp file to a shared library.
	// Returns the path to the compiled .so file, or empty string on failure.
	String compile(const String &p_cpp_path, const String &p_project_path);

	// Check if a compiler is available.
	bool is_compiler_available() const { return compiler_found; }

	// Get the compiler path.
	String get_compiler_path() const { return compiler_path; }

	CppScriptCompiler();
	~CppScriptCompiler();
};
