/**************************************************************************/
/*  cppscript_compiler.cpp                                                */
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

#include "cppscript_compiler.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/os/os.h"

CppScriptCompiler::CppScriptCompiler() {
}

CppScriptCompiler::~CppScriptCompiler() {
}

void CppScriptCompiler::initialize() {
	compiler_path = _find_compiler();
	compiler_found = !compiler_path.is_empty();

	if (compiler_found) {
		print_line("CppScript: Found C++ compiler: " + compiler_path);
	} else {
		WARN_PRINT("CppScript: No C++ compiler found. C++ scripts will not be compiled. Install g++ or clang++.");
	}
}

void CppScriptCompiler::finalize() {
	compilation_cache.clear();
}

String CppScriptCompiler::_find_compiler() const {
	// Try to find g++ or clang++ on the system.
	// Priority: g++ > clang++
	List<String> compilers;
	compilers.push_back("g++");
	compilers.push_back("clang++");

	for (const String &comp : compilers) {
		List<String> args;
		args.push_back("--version");
		String output;
		int exitcode = -1;
		Error err = OS::get_singleton()->execute(comp, args, &output, &exitcode);
		if (err == OK && exitcode == 0) {
			return comp;
		}
	}

	return String();
}

String CppScriptCompiler::_get_cache_dir(const String &p_project_path) const {
	String dir = p_project_path.path_join(".godot").path_join("cppscript_cache");
	return dir;
}

String CppScriptCompiler::_get_so_path(const String &p_cpp_path, const String &p_project_path) const {
	// Generate a unique .so path from the .cpp path.
	String p_cache_dir = _get_cache_dir(p_project_path);
	String basename = p_cpp_path.get_file().get_basename();

	// Use a hash of the full path to avoid collisions.
	uint32_t hash = p_cpp_path.hash();
	String so_name = basename + "_" + String::num_uint64(hash) + ".so";

	return p_cache_dir.path_join(so_name);
}

String CppScriptCompiler::_get_include_path() const {
	// The include path for the cppscript API header.
	// It's shipped alongside the engine binary or in the source tree.
	String exe_path = OS::get_singleton()->get_executable_path().get_base_dir();

	// Check several locations for the API header.
	Vector<String> candidates;

	// Relative to executable (installed engine).
	candidates.push_back(exe_path.path_join("modules").path_join("cppscript").path_join("include"));

	// Source tree layout.
	candidates.push_back(exe_path.path_join("..").path_join("modules").path_join("cppscript").path_join("include"));

	// Try the build directory structure.
	String source_path = exe_path;
	// Walk up to find the project root with modules/ dir.
	for (int i = 0; i < 5; i++) {
		String test_path = source_path.path_join("modules").path_join("cppscript").path_join("include");
		if (DirAccess::exists(test_path)) {
			return test_path;
		}
		source_path = source_path.get_base_dir();
	}

	for (const String &candidate : candidates) {
		if (DirAccess::exists(candidate)) {
			return candidate;
		}
	}

	return String();
}

bool CppScriptCompiler::_needs_recompilation(const String &p_cpp_path, const String &p_so_path) const {
	if (!FileAccess::exists(p_so_path)) {
		return true;
	}

	uint64_t cpp_time = FileAccess::get_modified_time(p_cpp_path);
	uint64_t so_time = FileAccess::get_modified_time(p_so_path);

	return cpp_time > so_time;
}

String CppScriptCompiler::compile(const String &p_cpp_path, const String &p_project_path) {
	if (!compiler_found) {
		ERR_PRINT("CppScript: No C++ compiler available.");
		return String();
	}

	if (!FileAccess::exists(p_cpp_path)) {
		ERR_PRINT("CppScript: Source file not found: " + p_cpp_path);
		return String();
	}

	String so_path = _get_so_path(p_cpp_path, p_project_path);

	// Check if recompilation is needed.
	if (!_needs_recompilation(p_cpp_path, so_path)) {
		return so_path;
	}

	// Ensure cache directory exists.
	String comp_cache_dir = _get_cache_dir(p_project_path);
	{
		Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
		if (!da->dir_exists(comp_cache_dir)) {
			Error err = da->make_dir_recursive(comp_cache_dir);
			if (err != OK) {
				ERR_PRINT("CppScript: Failed to create cache directory: " + comp_cache_dir);
				return String();
			}
		}
	}

	// Build the compile command.
	String include_path = _get_include_path();

	List<String> args;
	args.push_back("-shared");
	args.push_back("-fPIC");
	args.push_back("-std=c++17");
	args.push_back("-O2");
	args.push_back("-fvisibility=hidden");

	// Add include path for the API header.
	if (!include_path.is_empty()) {
		args.push_back("-I" + include_path);
	}

	// Add the project directory as an include path (for user headers).
	args.push_back("-I" + p_project_path);

	// Output path.
	args.push_back("-o");
	args.push_back(so_path);

	// Source file.
	args.push_back(p_cpp_path);

	// Execute the compiler.
	String output;
	int exitcode = -1;

	print_line("CppScript: Compiling " + p_cpp_path + " ...");

	Error err = OS::get_singleton()->execute(compiler_path, args, &output, &exitcode, true);
	if (err != OK) {
		ERR_PRINT("CppScript: Failed to execute compiler: " + compiler_path);
		return String();
	}

	if (exitcode != 0) {
		ERR_PRINT("CppScript: Compilation failed for " + p_cpp_path + ":\n" + output);
		return String();
	}

	print_line("CppScript: Successfully compiled " + p_cpp_path + " -> " + so_path);

	// Update cache.
	compilation_cache[p_cpp_path] = FileAccess::get_modified_time(p_cpp_path);

	return so_path;
}
