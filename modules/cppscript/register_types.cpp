/**************************************************************************/
/*  register_types.cpp                                                    */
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

#include "register_types.h"

#include "cppscript.h"
#include "cppscript_compiler.h"
#include "cppscript_crash_guard.h"
#include "cppscript_language.h"

#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"

static CppScriptLanguage *script_language_cpp = nullptr;
static CppScriptCompiler *cppscript_compiler = nullptr;
static Ref<ResourceFormatLoaderCppScript> resource_loader_cpp;
static Ref<ResourceFormatSaverCppScript> resource_saver_cpp;

void initialize_cppscript_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_SERVERS) {
		GDREGISTER_CLASS(CppScript);

		// Create and initialize the compiler.
		cppscript_compiler = memnew(CppScriptCompiler);
		cppscript_compiler->initialize();

		// Create and register the script language.
		script_language_cpp = memnew(CppScriptLanguage);
		ScriptServer::register_language(script_language_cpp);

		// Register resource loader and saver.
		resource_loader_cpp.instantiate();
		ResourceLoader::add_resource_format_loader(resource_loader_cpp);

		resource_saver_cpp.instantiate();
		ResourceSaver::add_resource_format_saver(resource_saver_cpp);

		// Install MSE crash guard signal handlers.
		CppScriptCrashGuard::install_signal_handlers();

		print_verbose("CppScript: Module initialized with Managed Safe Execution.");
	}
}

void uninitialize_cppscript_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_SERVERS) {
		ScriptServer::unregister_language(script_language_cpp);

		if (script_language_cpp) {
			memdelete(script_language_cpp);
			script_language_cpp = nullptr;
		}

		if (cppscript_compiler) {
			cppscript_compiler->finalize();
			memdelete(cppscript_compiler);
			cppscript_compiler = nullptr;
		}

		ResourceLoader::remove_resource_format_loader(resource_loader_cpp);
		resource_loader_cpp.unref();

		ResourceSaver::remove_resource_format_saver(resource_saver_cpp);
		resource_saver_cpp.unref();

		// Uninstall MSE crash guard signal handlers.
		CppScriptCrashGuard::uninstall_signal_handlers();

		print_verbose("CppScript: Module finalized.");
	}
}
