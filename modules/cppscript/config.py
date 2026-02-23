def can_build(env, platform):
    # C++ scripting is only supported on desktop platforms with a C++ compiler available
    return platform in ["linuxbsd", "windows", "macos"]


def configure(env):
    pass


def get_doc_classes():
    return [
        "CppScript",
    ]


def get_doc_path():
    return "doc_classes"
