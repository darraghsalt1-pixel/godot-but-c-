/**************************************************************************/
/*  cppscript_crash_guard.h                                              */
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

// Managed Safe Execution (MSE) system for CppScript.
// Inspired by Projekt Jenova's crash guard approach - wraps calls into
// user C++ scripts with signal handlers so that segfaults, FPEs, and
// other fatal signals inside script code disable the script instead of
// crashing the entire engine.

#pragma once

#include <setjmp.h>
#include <signal.h>

// Thread-local jump buffer and guard state.
// Only one guard can be active per thread at a time.
struct CppScriptCrashGuard {
	static thread_local sigjmp_buf jump_buffer;
	static thread_local bool guard_active;
	static thread_local int caught_signal;
	static thread_local const char *guard_context; // e.g. "notification", "call", "set"

	static bool initialized;

	static void install_signal_handlers();
	static void uninstall_signal_handlers();

	static const char *signal_name(int sig);
};

// RAII guard that activates MSE protection around a block of code.
// Usage:
//   {
//       CppScriptGuardScope guard("_process");
//       if (guard.enter()) {
//           // Call into user script code here.
//       } else {
//           // A crash was caught. The script should be disabled.
//           ERR_PRINT("Script crashed in _process");
//       }
//   }
class CppScriptGuardScope {
	bool was_active;

public:
	explicit CppScriptGuardScope(const char *context) {
		was_active = CppScriptCrashGuard::guard_active;
		CppScriptCrashGuard::guard_context = context;
		CppScriptCrashGuard::caught_signal = 0;

		if (!CppScriptCrashGuard::initialized) {
			CppScriptCrashGuard::install_signal_handlers();
		}
	}

	~CppScriptGuardScope() {
		CppScriptCrashGuard::guard_active = was_active;
		CppScriptCrashGuard::guard_context = nullptr;
	}

	// Call this in an if-statement. Returns true for normal execution,
	// false if a crash was caught (via siglongjmp from the signal handler).
	bool enter() {
		if (sigsetjmp(CppScriptCrashGuard::jump_buffer, 1) == 0) {
			CppScriptCrashGuard::guard_active = true;
			return true; // Normal path.
		} else {
			// We got here via siglongjmp from the signal handler.
			CppScriptCrashGuard::guard_active = was_active;
			return false; // Crash caught.
		}
	}
};
