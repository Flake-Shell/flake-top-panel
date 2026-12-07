# What is this? | 这是什么？
Bazel BUILD files for the third-party libraries in `lib/3rdparty` that ship none (abseil-cpp and googletest ship their own and are used as Bazel modules). `MODULE.bazel` maps each library to its BUILD file here, so `lib/3rdparty` stays exactly as upstream ships it.

`lib/3rdparty` 中部分第三方库没有 Bazel 构建文件（abseil-cpp 与 googletest 自带，直接作为 Bazel 模块使用），这里为它们编写了 BUILD 文件。`MODULE.bazel` 将各库与此处的 BUILD 文件对应起来，因此 `lib/3rdparty` 保持上游原样，不做修改。
