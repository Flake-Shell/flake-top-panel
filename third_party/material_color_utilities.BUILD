# Material Color Utilities (lib/3rdparty/material-color-utilities), C++ part.

load("@rules_cc//cc:cc_library.bzl", "cc_library")

cc_library(
    name = "material_color_utilities",
    srcs = glob(
        ["cpp/**/*.cc"],
        exclude = ["cpp/**/*_test.cc"],
    ),
    hdrs = glob(["cpp/**/*.h"]),
    copts = [
        # Upstream headers use std::optional without including <optional>.
        "-include",
        "optional",
    ],
    # The panel includes these as lib/3rdparty/material-color-utilities/cpp/...;
    # the library itself as cpp/....
    include_prefix = "lib/3rdparty/material-color-utilities",
    includes = ["."],
    visibility = ["//visibility:public"],
    deps = [
        "@abseil-cpp//absl/container:flat_hash_map",
        "@abseil-cpp//absl/strings",
    ],
)
