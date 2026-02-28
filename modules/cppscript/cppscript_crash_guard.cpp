/**************************************************************************/
/*  cppscript_crash_guard.cpp                                            */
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

#include "cppscript_crash_guard.h"

#include <cstring>

thread_local sigjmp_buf CppScriptCrashGuard::jump_buffer;
thread_local bool CppScriptCrashGuard::guard_active = false;
thread_local int CppScriptCrashGuard::caught_signal = 0;
thread_local const char *CppScriptCrashGuard::guard_context = nullptr;

bool CppScriptCrashGuard::initialized = false;

// Store original signal handlers so we can chain to them if we're not in a guard.
static struct sigaction old_sigsegv;
static struct sigaction old_sigfpe;
static struct sigaction old_sigbus;
static struct sigaction old_sigabrt;

static void _crash_guard_signal_handler(int sig, siginfo_t *info, void *ucontext) {
	if (CppScriptCrashGuard::guard_active) {
		// We're inside a guarded script call. Record the signal and jump back.
		CppScriptCrashGuard::caught_signal = sig;
		CppScriptCrashGuard::guard_active = false;
		siglongjmp(CppScriptCrashGuard::jump_buffer, sig);
		// siglongjmp does not return.
	}

	// Not inside a guard - chain to the original handler.
	struct sigaction *old_action = nullptr;
	switch (sig) {
		case SIGSEGV:
			old_action = &old_sigsegv;
			break;
		case SIGFPE:
			old_action = &old_sigfpe;
			break;
		case SIGBUS:
			old_action = &old_sigbus;
			break;
		case SIGABRT:
			old_action = &old_sigabrt;
			break;
	}

	if (old_action && old_action->sa_handler != SIG_DFL && old_action->sa_handler != SIG_IGN) {
		if (old_action->sa_flags & SA_SIGINFO) {
			old_action->sa_sigaction(sig, info, ucontext);
		} else {
			old_action->sa_handler(sig);
		}
	} else {
		// Restore default and re-raise to get a proper crash.
		signal(sig, SIG_DFL);
		raise(sig);
	}
}

void CppScriptCrashGuard::install_signal_handlers() {
	if (initialized) {
		return;
	}

	struct sigaction sa;
	std::memset(&sa, 0, sizeof(sa));
	sa.sa_sigaction = _crash_guard_signal_handler;
	sa.sa_flags = SA_SIGINFO | SA_NODEFER; // SA_NODEFER allows re-entry for nested signals.
	sigemptyset(&sa.sa_mask);

	sigaction(SIGSEGV, &sa, &old_sigsegv);
	sigaction(SIGFPE, &sa, &old_sigfpe);
	sigaction(SIGBUS, &sa, &old_sigbus);
	sigaction(SIGABRT, &sa, &old_sigabrt);

	initialized = true;
}

void CppScriptCrashGuard::uninstall_signal_handlers() {
	if (!initialized) {
		return;
	}

	sigaction(SIGSEGV, &old_sigsegv, nullptr);
	sigaction(SIGFPE, &old_sigfpe, nullptr);
	sigaction(SIGBUS, &old_sigbus, nullptr);
	sigaction(SIGABRT, &old_sigabrt, nullptr);

	initialized = false;
}

const char *CppScriptCrashGuard::signal_name(int sig) {
	switch (sig) {
		case SIGSEGV:
			return "SIGSEGV (Segmentation Fault)";
		case SIGFPE:
			return "SIGFPE (Floating Point Exception)";
		case SIGBUS:
			return "SIGBUS (Bus Error)";
		case SIGABRT:
			return "SIGABRT (Abort)";
		default:
			return "Unknown Signal";
	}
}
