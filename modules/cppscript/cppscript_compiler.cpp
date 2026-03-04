/**************************************************************************/
/*  cppscript_compiler.cpp                                               */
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
#include "core/version.h"

#include <cstring>

CppScriptCompiler *CppScriptCompiler::singleton = nullptr;

CppScriptCompiler *CppScriptCompiler::get_singleton() {
	return singleton;
}

uint32_t CppScriptCompiler::_hash_source(const String &p_source) {
	// CRC32 hash for source cache validation.
	CharString cs = p_source.utf8();
	uint32_t hash = 0xFFFFFFFF;
	const char *data = cs.get_data();
	int len = cs.length();
	for (int i = 0; i < len; i++) {
		hash ^= (uint8_t)data[i];
		for (int j = 0; j < 8; j++) {
			hash = (hash >> 1) ^ (0xEDB88320 & -(hash & 1));
		}
	}
	return ~hash;
}

String CppScriptCompiler::_clean_script_name(const String &p_source_path) {
	String safe_name = p_source_path.get_file().get_basename();
	String clean_name;
	for (int i = 0; i < safe_name.length(); i++) {
		char32_t c = safe_name[i];
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') {
			clean_name += String::chr(c);
		}
	}
	if (clean_name.is_empty()) {
		clean_name = "script";
	}
	return clean_name;
}

uint32_t CppScriptCompiler::_read_cached_hash(const String &p_clean_name) const {
	String hash_path = cache_dir.path_join(p_clean_name + ".hash");
	Ref<FileAccess> fa = FileAccess::open(hash_path, FileAccess::READ);
	if (fa.is_null()) {
		return 0;
	}
	return fa->get_32();
}

void CppScriptCompiler::_write_cached_hash(const String &p_clean_name, uint32_t p_hash) const {
	String hash_path = cache_dir.path_join(p_clean_name + ".hash");
	Ref<FileAccess> fa = FileAccess::open(hash_path, FileAccess::WRITE);
	if (fa.is_valid()) {
		fa->store_32(p_hash);
	}
}

void CppScriptCompiler::_find_compiler() {
	// Try g++ first, then clang++.
	List<String> compilers;
	compilers.push_back("g++");
	compilers.push_back("clang++");

	for (const String &cc : compilers) {
		List<String> args;
		args.push_back("--version");
		String pipe;
		int exit_code = -1;
		Error err = OS::get_singleton()->execute(cc, args, &pipe, &exit_code);
		if (err == OK && exit_code == 0) {
			compiler_path = cc;
			print_verbose("CppScript: Found compiler: " + cc);
			return;
		}
	}

	WARN_PRINT("CppScript: No C++ compiler found (tried g++, clang++). C++ scripts will not be compilable.");
}

void CppScriptCompiler::_setup_cache_dirs() {
	String project_dir = ProjectSettings::get_singleton()->get_resource_path();
	cache_dir = project_dir.path_join(".godot").path_join("cppscript");
	include_dir = cache_dir.path_join("include");

	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
	if (da.is_valid()) {
		da->make_dir_recursive(cache_dir);
		da->make_dir_recursive(include_dir);
	}
}

// Try multiple candidate paths to find a source header file.
static String _find_module_header(const String &p_header_name) {
	// Build a list of candidate directories where the module headers might live.
	Vector<String> candidates;

	// 1. Relative to the engine executable (installed build).
	String exe_dir = OS::get_singleton()->get_executable_path().get_base_dir();
	candidates.push_back(exe_dir.path_join("modules/cppscript"));
	candidates.push_back(exe_dir.path_join("../modules/cppscript"));

	// 2. Common source-build layout: executable is in bin/, source is at root.
	candidates.push_back(exe_dir.path_join("../modules/cppscript"));

	// 3. Project-local override (user copies headers into project).
	String project_dir = ProjectSettings::get_singleton()->get_resource_path();
	candidates.push_back(project_dir.path_join("modules/cppscript"));
	candidates.push_back(project_dir.path_join("addons/cppscript"));

	// 4. The res:// path (works when running from the source tree).
	candidates.push_back("res://modules/cppscript");

	for (const String &dir : candidates) {
		String path = dir.path_join(p_header_name);
		if (FileAccess::exists(path)) {
			return path;
		}
		// Also try globalized path for res:// entries.
		if (path.begins_with("res://")) {
			String glob_path = ProjectSettings::get_singleton()->globalize_path(path);
			if (FileAccess::exists(glob_path)) {
				return glob_path;
			}
		}
	}

	return String();
}

void CppScriptCompiler::_write_api_headers() {
	// Write the API headers to the include directory so user scripts can find them.
	const char *headers[] = { "cppscript_defs.h", "cppscript_api.h", nullptr };

	for (int i = 0; headers[i]; i++) {
		String dest_path = include_dir.path_join(String(headers[i]));
		String src_path = _find_module_header(String(headers[i]));

		if (src_path.is_empty()) {
			WARN_PRINT(String("CppScript: Could not find ") + headers[i] +
					" in any known location. Script compilation will likely fail.");
			continue;
		}

		Ref<FileAccess> src = FileAccess::open(src_path, FileAccess::READ);
		if (src.is_null()) {
			WARN_PRINT(String("CppScript: Could not open ") + src_path);
			continue;
		}

		Ref<FileAccess> fa = FileAccess::open(dest_path, FileAccess::WRITE);
		if (fa.is_null()) {
			WARN_PRINT(String("CppScript: Could not write to ") + dest_path);
			continue;
		}

		fa->store_string(src->get_as_text());
	}
}

void CppScriptCompiler::initialize() {
	singleton = this;
	_find_compiler();
	_setup_cache_dirs();
	initialized = true;
}

void CppScriptCompiler::finalize() {
	MutexLock lock(libraries_mutex);

	// Unload all libraries.
	for (KeyValue<String, LoadedLibrary> &kv : loaded_libraries) {
		if (kv.value.handle) {
			dlclose(kv.value.handle);
			kv.value.handle = nullptr;
		}
	}
	loaded_libraries.clear();
	source_hashes.clear();
	library_versions.clear();
	singleton = nullptr;
}

CppScriptCompiler::CompileResult CppScriptCompiler::compile(const String &p_source_path, const String &p_source_code) {
	CompileResult result;

	if (compiler_path.is_empty()) {
		result.success = false;
		result.error_output = "No C++ compiler found. Install g++ or clang++.";
		return result;
	}

	// Ensure API headers are available.
	_write_api_headers();

	String clean_name = _clean_script_name(p_source_path);

	// --- Source hash caching: skip recompilation if source unchanged ---
	uint32_t current_hash = _hash_source(p_source_code);
	uint32_t cached_hash = _read_cached_hash(clean_name);

	// Get or create a version number for this script.
	uint32_t version = 0;
	{
		MutexLock lock(libraries_mutex);
		if (library_versions.has(p_source_path)) {
			version = library_versions[p_source_path];
		}
	}

	// Use versioned .so names to avoid dlopen caching stale libraries.
	// This is critical for hot-reload: Linux's dlopen may return the same
	// handle if the same path is opened again, even after the file changes.
	String so_path = cache_dir.path_join(clean_name + "_v" + itos(version) + ".so");

	// Check if we can skip compilation.
	if (current_hash == cached_hash && cached_hash != 0 && FileAccess::exists(so_path)) {
		result.success = true;
		result.so_path = so_path;
		result.was_cached = true;
		print_verbose("CppScript: Source unchanged, using cached " + so_path);
		return result;
	}

	// Source changed - bump version for a fresh .so path.
	version++;
	so_path = cache_dir.path_join(clean_name + "_v" + itos(version) + ".so");

	// Resolve source file path.
	String source_file = p_source_path;

	if (source_file.begins_with("res://")) {
		source_file = ProjectSettings::get_singleton()->globalize_path(source_file);
	}

	if (source_file.is_empty() || !FileAccess::exists(source_file)) {
		// Write source to temp file.
		source_file = cache_dir.path_join(clean_name + "_src.cpp");
		Ref<FileAccess> fa = FileAccess::open(source_file, FileAccess::WRITE);
		if (fa.is_valid()) {
			fa->store_string(p_source_code);
		} else {
			result.error_output = "Failed to write temporary source file.";
			return result;
		}
	}

	// Globalize paths.
	String abs_so_path = so_path;
	if (abs_so_path.begins_with("res://")) {
		abs_so_path = ProjectSettings::get_singleton()->globalize_path(abs_so_path);
	}

	String abs_include_dir = include_dir;
	if (abs_include_dir.begins_with("res://")) {
		abs_include_dir = ProjectSettings::get_singleton()->globalize_path(abs_include_dir);
	}

	// Build compiler command.
	List<String> args;
	args.push_back("-shared");
	args.push_back("-fPIC");
	args.push_back("-O2");
	args.push_back("-std=c++17");
	args.push_back("-fno-strict-aliasing"); // Safety: prevent aliasing-related UB.
	args.push_back("-fno-omit-frame-pointer"); // Better crash diagnostics.
	args.push_back("-I" + abs_include_dir);
	args.push_back("-o");
	args.push_back(abs_so_path);
	args.push_back(source_file);

	String pipe;
	int exit_code = -1;

	print_verbose("CppScript: Compiling " + p_source_path + " with " + compiler_path);

	// Use a shell wrapper to capture both stdout and stderr from the compiler.
	// OS::execute with pipe only captures stdout; g++/clang++ errors go to stderr.
	List<String> shell_args;
	String cmd = compiler_path;
	for (const String &a : args) {
		cmd += " " + a;
	}
	cmd += " 2>&1"; // Redirect stderr to stdout so we capture compiler errors.
	shell_args.push_back("-c");
	shell_args.push_back(cmd);

	Error err = OS::get_singleton()->execute("sh", shell_args, &pipe, &exit_code);

	if (err != OK) {
		result.error_output = "Failed to execute compiler: " + compiler_path;
		return result;
	}

	if (exit_code != 0) {
		result.error_output = pipe;
		ERR_PRINT("CppScript: Compilation failed for " + p_source_path + ":\n" + pipe);
		return result;
	}

	// Update cached hash and version.
	_write_cached_hash(clean_name, current_hash);
	{
		MutexLock lock(libraries_mutex);
		source_hashes[p_source_path] = current_hash;
		library_versions[p_source_path] = version;
	}

	result.success = true;
	result.so_path = abs_so_path;
	result.was_cached = false;

	print_verbose("CppScript: Successfully compiled " + p_source_path + " -> " + abs_so_path);

	return result;
}

bool CppScriptCompiler::load_library(const String &p_script_path, const String &p_so_path, LoadedLibrary &r_lib) {
	MutexLock lock(libraries_mutex);

	// Save old handle for deferred close (hot-reload safety).
	void *old_handle = nullptr;
	if (loaded_libraries.has(p_script_path)) {
		LoadedLibrary &existing = loaded_libraries[p_script_path];
		if (existing.handle) {
			old_handle = existing.handle;
			existing.handle = nullptr;
		}
		loaded_libraries.erase(p_script_path);
	}

	String abs_so = p_so_path;
	if (abs_so.begins_with("res://")) {
		abs_so = ProjectSettings::get_singleton()->globalize_path(abs_so);
	}

	void *handle = dlopen(abs_so.utf8().get_data(), RTLD_NOW | RTLD_LOCAL);
	if (!handle) {
		ERR_PRINT("CppScript: Failed to load " + abs_so + ": " + String(dlerror()));
		// Restore old handle if load failed.
		if (old_handle) {
			LoadedLibrary fallback;
			fallback.handle = old_handle;
			loaded_libraries[p_script_path] = fallback;
		}
		return false;
	}

	// Now safe to close old handle.
	if (old_handle) {
		dlclose(old_handle);
	}

	r_lib.handle = handle;
	r_lib.so_path = abs_so;

	r_lib.callbacks.register_func = (cppscript_register_fn)dlsym(handle, "cppscript_register");
	r_lib.callbacks.create_func = (cppscript_create_fn)dlsym(handle, "cppscript_create");
	r_lib.callbacks.destroy_func = (cppscript_destroy_fn)dlsym(handle, "cppscript_destroy");
	r_lib.callbacks.notification_func = (cppscript_notification_fn)dlsym(handle, "cppscript_notification");
	r_lib.callbacks.set_func = (cppscript_set_fn)dlsym(handle, "cppscript_set");
	r_lib.callbacks.get_func = (cppscript_get_fn)dlsym(handle, "cppscript_get");
	r_lib.callbacks.call_func = (cppscript_call_fn)dlsym(handle, "cppscript_call");

	if (!r_lib.callbacks.register_func || !r_lib.callbacks.create_func || !r_lib.callbacks.destroy_func) {
		ERR_PRINT("CppScript: Missing required exports in " + abs_so +
				". Ensure your script uses REGISTER_SCRIPT() macro.");
		dlclose(handle);
		r_lib.handle = nullptr;
		return false;
	}

	// Get library version.
	uint32_t version = 0;
	if (library_versions.has(p_script_path)) {
		version = library_versions[p_script_path];
	}
	r_lib.version = version;

	std::memset(&r_lib.info, 0, sizeof(r_lib.info));
	r_lib.callbacks.register_func(&r_lib.info);

	loaded_libraries[p_script_path] = r_lib;

	print_verbose("CppScript: Loaded library v" + itos(version) + " for " + p_script_path +
			" (class: " + String(r_lib.info.class_name) +
			", base: " + String(r_lib.info.base_class) + ")");

	return true;
}

void CppScriptCompiler::unload_library(const String &p_script_path) {
	MutexLock lock(libraries_mutex);

	if (!loaded_libraries.has(p_script_path)) {
		return;
	}

	LoadedLibrary &lib = loaded_libraries[p_script_path];
	if (lib.handle) {
		dlclose(lib.handle);
		lib.handle = nullptr;
	}
	loaded_libraries.erase(p_script_path);
}

CppScriptCompiler::LoadedLibrary *CppScriptCompiler::get_loaded_library(const String &p_script_path) {
	if (!loaded_libraries.has(p_script_path)) {
		return nullptr;
	}
	return &loaded_libraries[p_script_path];
}

uint32_t CppScriptCompiler::get_library_version(const String &p_script_path) const {
	MutexLock lock(libraries_mutex);
	if (library_versions.has(p_script_path)) {
		return library_versions[p_script_path];
	}
	return 0;
}
