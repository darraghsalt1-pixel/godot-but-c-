def can_build(env, platform):
    # CppScript is currently Linux-only (uses dlopen/dlsym).
    return platform == "linuxbsd"


def configure(env):
    pass


def get_doc_classes():
    return [
        "CppScript",
    ]


def get_doc_path():
    return "doc_classes"
