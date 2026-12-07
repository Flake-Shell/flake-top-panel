"""Finds the system libraries and tools the panel builds against.

The `system_libs` repository rule asks pkg-config (and, for the few libraries
that ship no .pc file, a list of well-known paths) where Qt 6, KF6, Wayland and
friends live, then writes one cc_library per library. Include directories are
symlinked into the repository so that Bazel's header checks accept them, and
the Qt code generators (moc, rcc, ...) are exposed as files under `bin/`.

Point PKG_CONFIG_PATH at another prefix to build against a non-system Qt.
"""

# pkg-config modules, by target name. Each target links what pkg-config says.
_PKG_CONFIG = {
    "qt_core": ["Qt6Core"],
    "qt_gui": ["Qt6Gui"],
    "qt_widgets": ["Qt6Widgets"],
    "qt_dbus": ["Qt6DBus"],
    "qt_qml": ["Qt6Qml"],
    "qt_quick": ["Qt6Quick"],
    "qt_quick_controls2": ["Qt6QuickControls2"],
    "qt_wayland_client": ["Qt6WaylandClient"],
    "wayland_client": ["wayland-client"],
    "xcb": ["xcb"],
    "libpulse": ["libpulse"],
    "gio": ["gio-2.0"],
}

# Only needed by some build configurations: when one is missing, a stub is
# written that fails, with the reason, only in builds that use it.
_PKG_CONFIG_OPTIONAL = {
    "dbusmenu_lxqt": ["dbusmenu-lxqt"],  # unless --//:vendored_dbusmenu
    "xkbcommon": ["xkbcommon"],  # for --//:vendored_layershellqt
}

# Private headers the vendored layer-shell-qt needs: target name to the public
# target and the Qt modules whose private headers it adds. QtWaylandGlobal
# only exists since Qt 6.10, so modules after the first may be missing.
_QT_PRIVATE = {
    "qt_core_private": ("qt_core", ["QtCore"]),
    "qt_gui_private": ("qt_gui", ["QtGui"]),
    "qt_wayland_client_private": ("qt_wayland_client", ["QtWaylandClient", "QtWaylandGlobal"]),
}

# Qt tools: (file name under bin/, candidate names).
_QT_TOOLS = {
    "moc": ["moc", "moc-qt6", "moc6"],
    "rcc": ["rcc", "rcc-qt6", "rcc6"],
    "qdbusxml2cpp": ["qdbusxml2cpp", "qdbusxml2cpp-qt6", "qdbusxml2cpp6"],
    "qtwaylandscanner": ["qtwaylandscanner"],
}

# The compiler searches these anyway, so they are neither symlinked nor added.
_BUILTIN_INCLUDE_DIRS = ["/usr/include", "/usr/local/include"]

_CC_LIBRARY = """
cc_library(
    name = "{name}",
    hdrs = {hdrs},
    includes = {includes},
    defines = {defines},
    linkopts = {linkopts},
    deps = {deps},
)
"""

def _fail_stub(name, message):
    # Builds only fail if they use the library, and then with the reason.
    return """
genrule(
    name = "{name}_missing",
    outs = ["{name}_missing.cc"],
    cmd = {cmd},
)

cc_library(
    name = "{name}",
    srcs = [":{name}_missing"],
)
""".format(name = name, cmd = repr("echo 'ERROR: " + message + "' >&2; exit 1"))

def _execute(rctx, args):
    result = rctx.execute(args)
    if result.return_code != 0:
        return None
    return result.stdout.strip()

def _pkg_config(rctx, args):
    pkg_config = rctx.which("pkg-config") or rctx.which("pkgconf")
    if pkg_config == None:
        fail("pkg-config was not found on PATH. Install pkg-config (or pkgconf).")
    return _execute(rctx, [pkg_config] + args)

def _include_dir(rctx, path, state):
    """Symlinks @path into the repository; returns the repository path."""
    path = path.rstrip("/")
    if path in state["dirs"]:
        return state["dirs"][path]
    local = "include/" + path.lstrip("/").replace("/", "_")
    rctx.symlink(path, local)
    state["dirs"][path] = local
    return local

def _library(rctx, name, cflags, libs, state, deps = []):
    includes = []
    defines = []
    for flag in cflags:
        if flag.startswith("-I"):
            path = flag[2:]
            if path.rstrip("/") in _BUILTIN_INCLUDE_DIRS:
                continue
            if not rctx.path(path).exists:
                continue
            local = _include_dir(rctx, path, state)
            if local not in includes:
                includes.append(local)
        elif flag.startswith("-D"):
            defines.append(flag[2:])
    linkopts = [flag for flag in libs if flag.startswith(("-l", "-L", "-pthread", "-Wl,"))]
    return _CC_LIBRARY.format(
        name = name,
        hdrs = "glob({}, allow_empty = True)".format(repr([d + "/**" for d in includes])),
        includes = repr(includes),
        defines = repr(defines),
        linkopts = repr(linkopts),
        deps = repr(deps),
    )

def _pkg_config_library(rctx, name, modules, state, optional = False):
    cflags = _pkg_config(rctx, ["--cflags"] + modules)
    libs = _pkg_config(rctx, ["--libs"] + modules)
    if cflags == None or libs == None:
        message = "{} not found by pkg-config ({})".format(name, " ".join(modules))
        if optional:
            return _fail_stub(name, message)
        fail(message + ". Install its development package or set PKG_CONFIG_PATH.")
    return _library(rctx, name, cflags.split(" "), libs.split(" "), state)

def _include_roots(rctx):
    roots = list(_BUILTIN_INCLUDE_DIRS)
    multiarch = _execute(rctx, ["cc", "-print-multiarch"])
    if multiarch:
        roots.append("/usr/include/" + multiarch)
    return roots

def _find_header_dir(rctx, roots, relative):
    for root in roots:
        if rctx.path(root + "/" + relative).exists:
            return root + "/" + relative
    return None

def _kf6_service(rctx, state):
    roots = _include_roots(rctx)
    cflags = []
    for module in ["KService", "KCoreAddons"]:
        path = _find_header_dir(rctx, roots, "KF6/" + module)
        if path == None:
            fail("KF6 {} headers were not found (looked for KF6/{} in {}). ".format(module, module, roots) +
                 "Install the KF6 KService development package.")
        cflags.append("-I" + path)
    return _library(rctx, "kf6_service", cflags, ["-lKF6Service", "-lKF6CoreAddons"], state)

def _layer_shell_qt(rctx):
    roots = _include_roots(rctx)
    if _find_header_dir(rctx, roots, "LayerShellQt/window.h") == None:
        return _fail_stub("layer_shell_qt", "LayerShellQt headers not found; " +
                                            "install them or build with --//:vendored_layershellqt")

    # Plasma 5 builds of LayerShellQt link Qt 5 and crash next to Qt 6.
    for libdir in ["/usr/lib", "/usr/lib64", "/usr/local/lib"] + [r.replace("include", "lib") for r in roots[2:]]:
        version_file = rctx.path(libdir + "/cmake/LayerShellQt/LayerShellQtConfigVersion.cmake")
        if not version_file.exists:
            continue
        for line in rctx.read(version_file).splitlines():
            line = line.strip()
            if line.startswith("set(PACKAGE_VERSION \""):
                version = line.split("\"")[1]
                if int(version.split(".")[0]) < 6:
                    fail(("The system LayerShellQt is {}, a Qt 5 build. Install the Qt 6 build " +
                          "(>= 6) or build with --//:vendored_layershellqt.").format(version))
                break
        break
    return _CC_LIBRARY.format(
        name = "layer_shell_qt",
        hdrs = "[]",
        includes = "[]",
        defines = "[]",
        linkopts = repr(["-lLayerShellQtInterface"]),
        deps = "[]",
    )

def _qt_private(rctx, qt_version, state):
    qt_headers = _pkg_config(rctx, ["--variable=includedir", "Qt6Core"])
    out = []
    for name, (public, modules) in _QT_PRIVATE.items():
        cflags = []
        for module in modules:
            base = "{}/{}/{}".format(qt_headers, module, qt_version)
            if rctx.path(base).exists:
                cflags += ["-I" + base, "-I{}/{}".format(base, module)]
            elif not cflags:
                break
        if not cflags:
            out.append(_fail_stub(name, "Qt {} private headers not found under {}".format(modules[0], qt_headers)))
            continue
        out.append(_library(rctx, name, cflags, [], state, deps = [":" + public]))
    return out

def _find_tool(rctx, names, dirs):
    for directory in dirs:
        if not directory:
            continue
        for tool in names:
            path = rctx.path(directory + "/" + tool)
            if path.exists:
                return path
    for tool in names:
        path = rctx.which(tool)
        if path != None:
            return path
    return None

def _system_libs_impl(rctx):
    state = {"dirs": {}}
    build = ['package(default_visibility = ["//visibility:public"])', ""]

    for name, modules in _PKG_CONFIG.items():
        build.append(_pkg_config_library(rctx, name, modules, state))
    for name, modules in _PKG_CONFIG_OPTIONAL.items():
        build.append(_pkg_config_library(rctx, name, modules, state, optional = True))
    build.append(_kf6_service(rctx, state))
    build.append(_layer_shell_qt(rctx))

    qt_version = _pkg_config(rctx, ["--modversion", "Qt6Core"])
    build.extend(_qt_private(rctx, qt_version, state))

    # Qt code generators.
    tool_dirs = [
        _pkg_config(rctx, ["--variable=libexecdir", "Qt6Core"]),
        _pkg_config(rctx, ["--variable=bindir", "Qt6Core"]),
    ]
    for base in [
        _pkg_config(rctx, ["--variable=libdir", "Qt6Core"]),
        _pkg_config(rctx, ["--variable=prefix", "Qt6Core"]) + "/lib",
    ]:
        tool_dirs += [base + "/qt6/libexec", base + "/qt6/bin"]
    for tool, names in _QT_TOOLS.items():
        path = _find_tool(rctx, names, tool_dirs)
        if path == None:
            fail("Qt tool {} was not found in {} or on PATH.".format(tool, tool_dirs))
        rctx.symlink(path, "bin/" + tool)

    scanner = _pkg_config(rctx, ["--variable=wayland_scanner", "wayland-scanner"])
    scanner = rctx.path(scanner) if scanner else rctx.which("wayland-scanner")
    if scanner == None:
        fail("wayland-scanner was not found. Install the Wayland development package.")
    rctx.symlink(scanner, "bin/wayland-scanner")
    build.append('exports_files(glob(["bin/*"]))')

    # Protocol XML files, for the vendored layer-shell-qt only.
    protocols = _pkg_config(rctx, ["--variable=pkgdatadir", "wayland-protocols"])
    if protocols and rctx.path(protocols).exists:
        rctx.symlink(protocols, "wayland-protocols")
    else:
        rctx.file("wayland-protocols/MISSING", "Install wayland-protocols.\n")
    build.append('exports_files(glob(["wayland-protocols/**/*.xml"], allow_empty = True))')

    # Flags for moc, so that it sees the macros the compiler sees.
    moc_flags = []
    for flag in _pkg_config(rctx, ["--cflags"] + _PKG_CONFIG["qt_quick"] + _PKG_CONFIG["qt_dbus"] +
                                  _PKG_CONFIG["qt_widgets"] + _PKG_CONFIG["qt_wayland_client"]).split(" "):
        if flag.startswith(("-I", "-D")) and flag not in moc_flags:
            moc_flags.append(flag)
    rctx.file("defs.bzl", "\n".join([
        '"""Generated by //bazel:system_libs.bzl."""',
        "",
        "QT_VERSION = {}".format(repr(qt_version)),
        "MOC_FLAGS = {}".format(repr(moc_flags)),
        "",
    ]))

    build.insert(0, 'load("@rules_cc//cc:cc_library.bzl", "cc_library")\n')
    rctx.file("BUILD.bazel", "\n".join(build))

system_libs = repository_rule(
    implementation = _system_libs_impl,
    local = True,
    configure = True,
    environ = ["PATH", "PKG_CONFIG", "PKG_CONFIG_PATH", "PKG_CONFIG_LIBDIR", "PKG_CONFIG_SYSROOT_DIR"],
    doc = "Wraps the system's Qt 6, KF6, Wayland, PulseAudio, GIO and XCB.",
)
