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

#include "core/os/mutex.h"
#include "core/string/ustring.h"
#include "core/templates/hash_map.h"

#include <dlfcn.h>

class CppScriptCompiler {
public:
	struct CompileResult {
		bool success = false;
		String so_path;
		String error_output;
		bool was_cached = false; // True if the .so was already up-to-date.
	};

	struct LoadedLibrary {
		void *handle = nullptr;
		String so_path;
		CppScriptCallbacks callbacks;
		CppScriptInfo info;
		uint32_t version = 0; // Incremented on each reload.
	};

private:
	String cache_dir;
	String include_dir;
	String compiler_path;
	bool initialized = false;

	HashMap<String, LoadedLibrary> loaded_libraries; // keyed by script path
	HashMap<String, uint32_t> source_hashes; // keyed by script path -> CRC32 of source
	HashMap<String, uint32_t> library_versions; // keyed by script path -> monotonic version counter
	mutable Mutex libraries_mutex;

	void _find_compiler();
	void _setup_cache_dirs();
	void _write_api_headers();

	// Compute CRC32 hash of source code for cache validation.
	static uint32_t _hash_source(const String &p_source);

	// Read stored hash from the cache directory.
	uint32_t _read_cached_hash(const String &p_clean_name) const;

	// Write hash to the cache directory.
	void _write_cached_hash(const String &p_clean_name, uint32_t p_hash) const;

	// Generate a sanitized filename base from a script path.
	static String _clean_script_name(const String &p_source_path);

public:
	void initialize();
	void finalize();

	// Compile a .cpp source file to a .so shared library.
	// Uses source hash caching: skips recompilation if hash matches.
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

	// Get the current version for a script (for versioned .so naming).
	uint32_t get_library_version(const String &p_script_path) const;

	static CppScriptCompiler *get_singleton();

private:
	static CppScriptCompiler *singleton;
};
