# libdbusmenu-lxqt (lib/3rdparty/libdbusmenu), linked statically.
#
# Used instead of the system library with --@//:vendored_dbusmenu, which the
# Debian and Ubuntu packages turn on.

load("@flake_top_panel//bazel:qt.bzl", "qt_dbus_adaptor", "qt_moc")
load("@rules_cc//cc:cc_library.bzl", "cc_library")

genrule(
    name = "version_header",
    srcs = ["src/dbusmenu_version.h.in"],
    outs = ["src/dbusmenu_version.h"],
    # The version set in lib/3rdparty/libdbusmenu/CMakeLists.txt.
    cmd = " ".join([
        "sed",
        "-e s/@dbusmenu_lxqt_VERSION_MAJOR@/0/",
        "-e s/@dbusmenu_lxqt_VERSION_MINOR@/3/",
        "-e s/@dbusmenu_lxqt_VERSION_PATCH@/0/",
        "$< >$@",
    ]),
)

_ADAPTOR = qt_dbus_adaptor(
    name = "adaptor",
    basename = "dbusmenuadaptor",
    out_dir = "src",
    parent_class = "DBusMenuExporterDBus",
    parent_header = "dbusmenuexporterdbus_p.h",
    xml = "src/com.canonical.dbusmenu.xml",
)

# Every .cpp includes its own moc_*.cpp.
_MOC = qt_moc(
    name = "dbusmenu",
    hdrs = [
        "src/dbusmenu_p.h",
        "src/dbusmenuexporter.h",
        "src/dbusmenuexporterdbus_p.h",
        "src/dbusmenuimporter.h",
        _ADAPTOR.header,
    ],
    out_dir = "src",
)

cc_library(
    name = "dbusmenu",
    srcs = glob(["src/*.cpp"]) + glob(["src/*_p.h"]) + [
        _ADAPTOR.header,
        _ADAPTOR.source,
    ],
    hdrs = [
        "src/dbusmenu_export.h",
        "src/dbusmenuexporter.h",
        "src/dbusmenuimporter.h",
        ":src/dbusmenu_version.h",
    ],
    # Built into this library rather than imported from a shared one.
    local_defines = ["dbusmenu_lxqt_EXPORTS"],
    includes = ["src"],
    textual_hdrs = _MOC,
    visibility = ["//visibility:public"],
    deps = [
        "@system_libs//:qt_core",
        "@system_libs//:qt_dbus",
        "@system_libs//:qt_gui",
        "@system_libs//:qt_widgets",
    ],
)
