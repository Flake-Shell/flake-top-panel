# layer-shell-qt (lib/3rdparty/layer-shell-qt), linked statically.
#
# Used instead of the system LayerShellQt with --@//:vendored_layershellqt, for
# systems that ship none or only the Qt 5 build. Needs Qt >= 6.9 with its
# private headers, and wayland-protocols.

load("@flake_top_panel//bazel:qt.bzl", "qt_moc", "qt_wayland_client_protocol")
load("@rules_cc//cc:cc_library.bzl", "cc_library")

_BUILD_MACRO = "QT_BUILD_LAYERSHELLQTINTERFACE_LIB"

_PROTOCOLS = [
    qt_wayland_client_protocol(
        name = name,
        build_macro = _BUILD_MACRO,
        out_dir = "src",
        protocol = protocol,
    )
    for name, protocol in [
        ("xdg_shell", "@system_libs//:wayland-protocols/stable/xdg-shell/xdg-shell.xml"),
        ("xdg_activation", "@system_libs//:wayland-protocols/staging/xdg-activation/xdg-activation-v1.xml"),
        ("wlr_layer_shell", "src/wlr-layer-shell-unstable-v1.xml"),
    ]
]

# What ecm_qt_declare_logging_category and ecm_generate_export_header write.
genrule(
    name = "logging",
    outs = [
        "src/layershellqt_logging.h",
        "src/layershellqt_logging.cpp",
    ],
    cmd = """
cat >$(RULEDIR)/src/layershellqt_logging.h <<'EOF2'
#pragma once
#include <QLoggingCategory>
Q_DECLARE_LOGGING_CATEGORY(LAYERSHELLQT)
EOF2
cat >$(RULEDIR)/src/layershellqt_logging.cpp <<'EOF2'
#include "layershellqt_logging.h"
Q_LOGGING_CATEGORY(LAYERSHELLQT, "layershellqt", QtInfoMsg)
EOF2
""",
)

genrule(
    name = "export_header",
    outs = ["src/interfaces/layershellqt_export.h"],
    cmd = """
cat >$@ <<'EOF2'
#pragma once
#define LAYERSHELLQT_EXPORT
#define LAYERSHELLQT_NO_EXPORT
#define LAYERSHELLQTINTERFACE_ENABLE_DEPRECATED_SINCE(major, minor) 1
#define LAYERSHELLQTINTERFACE_BUILD_DEPRECATED_SINCE(major, minor) 1
#define LAYERSHELLQTINTERFACE_DEPRECATED_VERSION(major, minor, text) [[deprecated(text)]]
EOF2
""",
)

# qwaylandxdgactivationv1.cpp includes its moc output; the others are compiled
# on their own.
_MOC_INCLUDED = qt_moc(
    name = "included",
    hdrs = ["src/qwaylandxdgactivationv1_p.h"],
)

_MOC_COMPILED = qt_moc(
    name = "compiled",
    hdrs = [
        "src/interfaces/window.h",
        "src/qwaylandlayersurface_p.h",
    ],
)

# The public headers, as <LayerShellQt/window.h> and <LayerShellQt/shell.h>.
cc_library(
    name = "headers",
    hdrs = [
        "src/interfaces/shell.h",
        "src/interfaces/window.h",
        ":src/interfaces/layershellqt_export.h",
    ],
    include_prefix = "LayerShellQt",
    strip_include_prefix = "src/interfaces",
    deps = ["@system_libs//:qt_gui"],
)

cc_library(
    name = "layer_shell_qt",
    srcs = [
        "src/interfaces/shell.cpp",
        "src/interfaces/window.cpp",
        "src/qwaylandlayershellintegration.cpp",
        "src/qwaylandlayershellintegration_p.h",
        "src/qwaylandlayersurface.cpp",
        "src/qwaylandlayersurface_p.h",
        "src/qwaylandxdgactivationv1.cpp",
        "src/qwaylandxdgactivationv1_p.h",
        ":src/layershellqt_logging.cpp",
        ":src/layershellqt_logging.h",
    ] + _MOC_COMPILED + [f for p in _PROTOCOLS for f in p.srcs + p.hdrs],
    includes = [
        "src",
        "src/interfaces",
    ],
    textual_hdrs = _MOC_INCLUDED,
    visibility = ["//visibility:public"],
    deps = [
        ":headers",
        "@system_libs//:qt_core_private",
        "@system_libs//:qt_gui_private",
        "@system_libs//:qt_wayland_client",
        "@system_libs//:qt_wayland_client_private",
        "@system_libs//:wayland_client",
        "@system_libs//:xkbcommon",
    ],
)
