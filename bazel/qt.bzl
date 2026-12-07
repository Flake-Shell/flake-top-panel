"""Qt code generation for Bazel: moc, rcc, qdbusxml2cpp and qtwaylandscanner.

The tools come from the system Qt through @system_libs (see system_libs.bzl).
"""

load("@rules_cc//cc:cc_library.bzl", "cc_library")
load("@system_libs//:defs.bzl", "MOC_FLAGS")

_MOC = "@system_libs//:bin/moc"
_RCC = "@system_libs//:bin/rcc"
_QDBUSXML2CPP = "@system_libs//:bin/qdbusxml2cpp"
_QTWAYLANDSCANNER = "@system_libs//:bin/qtwaylandscanner"
_WAYLAND_SCANNER = "@system_libs//:bin/wayland-scanner"
_MOC_PREDEFS = Label("//bazel:moc_predefs.h")

def _dirname(path):
    return path.rpartition("/")[0]

def _stem(path):
    return path.rpartition("/")[2].rpartition(".")[0]

def _join(directory, name):
    return directory + "/" + name if directory else name

def _rule_name(path):
    return path.replace("/", "_").replace(".", "_").replace("-", "_")

def qt_moc(name, hdrs, out_dir = None):
    """Runs moc on each header and returns the generated files.

    For a header dir/foo.h the output is dir/moc_foo.cpp, or out_dir/moc_foo.cpp
    when out_dir is given. Headers without Q_OBJECT, Q_GADGET or Q_NAMESPACE
    produce an empty file.

    Args:
      name: prefix for the generated rule names.
      hdrs: headers to run moc on, as paths relative to the package.
      out_dir: directory, relative to the package, for every output.

    Returns:
      The output paths, relative to the package.
    """
    package = native.package_name()
    outs = []
    for hdr in hdrs:
        out = _join(out_dir if out_dir != None else _dirname(hdr), "moc_" + _stem(hdr) + ".cpp")
        native.genrule(
            name = name + "_moc_" + _rule_name(hdr),
            srcs = [hdr, _MOC_PREDEFS],
            outs = [out],
            tools = [_MOC],
            cmd = " ".join([
                "$(execpath {})".format(_MOC),
                "--include $(execpath {})".format(_MOC_PREDEFS),
                " ".join(["'{}'".format(flag) for flag in MOC_FLAGS]),
                # Include the header by its path from the repository root,
                # which compile actions have on their quote include path.
                "-f" + _join(package, hdr),
                "-nn",
                "-o $@",
                "$(execpath {})".format(hdr),
            ]),
        )
        outs.append(out)
    return outs

def qt_rcc(name, qrc, srcs, resource_name = None):
    """Compiles a .qrc file into a cc_library that registers it at startup.

    Args:
      name: name of the cc_library.
      qrc: the .qrc file.
      srcs: the files it lists.
      resource_name: the name given to rcc, by default the .qrc file's stem.
    """
    resource_name = resource_name or _stem(qrc)
    out = "qrc_" + resource_name + ".cpp"
    native.genrule(
        name = name + "_rcc",
        srcs = [qrc] + srcs,
        outs = [out],
        tools = [_RCC],
        cmd = "$(execpath {}) --name {} -o $@ $(execpath {})".format(_RCC, resource_name, qrc),
    )
    cc_library(
        name = name,
        srcs = [out],
        deps = ["@system_libs//:qt_core"],
        # Nothing refers to the resources by symbol; keep the initializer.
        alwayslink = True,
    )

def qt_dbus_adaptor(name, xml, parent_header, parent_class, basename, out_dir = ""):
    """Generates a D-Bus adaptor the way qt6_add_dbus_adaptor does.

    Args:
      name: name of the generating rule.
      xml: the D-Bus interface description.
      parent_header: header of parent_class, as the adaptor should include it.
      parent_class: the class the adaptor forwards to.
      basename: base name of the generated .h and .cpp files.
      out_dir: directory, relative to the package, for the outputs.

    Returns:
      A struct with the generated header and source paths.
    """
    header = _join(out_dir, basename + ".h")
    source = _join(out_dir, basename + ".cpp")
    native.genrule(
        name = name,
        srcs = [xml],
        outs = [header, source],
        tools = [_QDBUSXML2CPP],
        # Run in the output directory: the .cpp includes the header by the
        # name given to -a.
        cmd = " && ".join([
            "root=$$PWD",
            "cd $(RULEDIR)/{}".format(out_dir or "."),
            " ".join([
                "$$root/$(execpath {})".format(_QDBUSXML2CPP),
                "-m",
                "-a " + basename,
                "-i " + parent_header,
                "-l " + parent_class,
                "$$root/$(execpath {})".format(xml),
            ]),
        ]),
    )
    return struct(header = header, source = source)

def qt_wayland_client_protocol(name, protocol, build_macro, out_dir = "", header_path = "", add_include = ""):
    """Generates client code for a Wayland protocol like
    qt6_generate_wayland_protocol_client_sources(... PRIVATE_CODE ...).

    Args:
      name: name prefix of the generating rules.
      protocol: the protocol XML file.
      build_macro: the --build-macro passed to qtwaylandscanner.
      out_dir: directory, relative to the package, for the outputs.
      header_path: the --header-path passed to qtwaylandscanner.
      add_include: the --add-include passed to qtwaylandscanner.

    Returns:
      A struct with the generated headers (hdrs) and sources (srcs).
    """
    stem = _stem(protocol)
    c_header = _join(out_dir, "wayland-{}-client-protocol.h".format(stem))
    c_source = _join(out_dir, "wayland-{}-protocol.c".format(stem))
    qt_header = _join(out_dir, "qwayland-{}.h".format(stem))
    qt_source = _join(out_dir, "qwayland-{}.cpp".format(stem))
    scanner = "$(execpath {})".format(_WAYLAND_SCANNER)
    qt_scanner = "$(execpath {}) {{}} $(execpath {}) --build-macro={} --header-path='{}'{}".format(
        _QTWAYLANDSCANNER,
        protocol,
        build_macro,
        header_path,
        " --add-include='{}'".format(add_include) if add_include else "",
    )

    native.genrule(
        name = name + "_client_header",
        srcs = [protocol],
        outs = [c_header],
        tools = [_WAYLAND_SCANNER],
        cmd = "{} --include-core-only client-header <$< >$@".format(scanner),
    )
    native.genrule(
        name = name + "_private_code",
        srcs = [protocol],
        outs = [c_source],
        tools = [_WAYLAND_SCANNER],
        cmd = "{} --include-core-only private-code <$< >$@".format(scanner),
    )
    native.genrule(
        name = name + "_qt_header",
        srcs = [protocol],
        outs = [qt_header],
        tools = [_QTWAYLANDSCANNER],
        cmd = qt_scanner.format("client-header") + " >$@",
    )
    native.genrule(
        name = name + "_qt_code",
        srcs = [protocol],
        outs = [qt_source],
        tools = [_QTWAYLANDSCANNER],
        cmd = qt_scanner.format("client-code") + " >$@",
    )
    return struct(hdrs = [c_header, qt_header], srcs = [c_source, qt_source])

def qt_cc_library(name, hdrs = [], srcs = [], moc_hdrs = None, **kwargs):
    """A cc_library whose headers go through moc.

    Args:
      name: name of the library.
      hdrs: public headers.
      srcs: sources and private headers.
      moc_hdrs: headers to run moc on; all of hdrs by default.
      **kwargs: passed to cc_library.
    """
    moc_srcs = qt_moc(name, hdrs if moc_hdrs == None else moc_hdrs)
    cc_library(
        name = name,
        hdrs = hdrs,
        srcs = srcs + moc_srcs,
        **kwargs
    )
