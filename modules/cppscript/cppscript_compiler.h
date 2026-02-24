/**************************************************************************/
/*  cppscript_compiler.h                                                 */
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

#include "cppscript_defs.h"

#include "core/string/ustring.h"
#include "core/templates/hash_map.h"

#include <dlfcn.h>

class CppScriptCompiler {
public:
	struct CompileResult {
		bool success = false;
		String so_path;
		String error_output;
	};

	struct LoadedLibrary {
		void *handle = nullptr;
		String so_path;
		CppScriptCallbacks callbacks;
		CppScriptInfo info;
	};

private:
	String cache_dir;
	String include_dir;
	String compiler_path;
	bool initialized = false;

	HashMap<String, LoadedLibrary> loaded_libraries; // keyed by script path

	void _find_compiler();
	void _setup_cache_dirs();
	void _write_api_headers();

public:
	void initialize();
	void finalize();

	// Compile a .cpp source file to a .so shared library.
	CompileResult compile(const String &p_source_path, const String &p_source_code);

	// Load a compiled .so and resolve its exported symbols.
	bool load_library(const String &p_script_path, const String &p_so_path, LoadedLibrary &r_lib);

	// Unload a previously loaded library.
	void unload_library(const String &p_script_path);

	// Get cached library if already loaded.
	LoadedLibrary *get_loaded_library(const String &p_script_path);

	// Get the cache directory path.
	String get_cache_dir() const { return cache_dir; }

	// Check if a compiler is available.
	bool has_compiler() const { return !compiler_path.is_empty(); }

	// Get compiler path.
	String get_compiler() const { return compiler_path; }

	static CppScriptCompiler *get_singleton();

private:
	static CppScriptCompiler *singleton;
};
