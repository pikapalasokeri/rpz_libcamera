load("//modules:deb_archive.bzl", "deb_archive")
load("@bazel_tools//tools/build_defs/repo:http.bzl", "http_archive")

def libcamera_dev_impl(ctx):
    ARCHS_AND_METADATA = [("amd64",
                           "bf0b6ef197b72f369b4b6d47a440d6980de35156389a04d17d0ad7b6973b888c",
                           "x86_64-linux-gnu"),
                          ("armhf",
                           "0bc6710016f5d51f1463506759da01c02b2a50f726974c5dda3f72bf16020a5f",
                           "arm-linux-gnueabihf")]

    for arch, hash, path in ARCHS_AND_METADATA:
        deb_archive(
            name = "libcamera_{}".format(arch),
            urls=["http://ftp.se.debian.org/debian/pool/main/libc/libcamera/libcamera0.5_0.5.2-3~bpo13+1_{}.deb".format(arch)],
            sha256=hash,
            build_file_content = """
load("@rules_cc//cc:defs.bzl", "cc_import")
load("@bazel_skylib//rules:copy_file.bzl", "copy_file")

# Expose the versioned .so files (adjust path for arm64 vs amd64 if needed)
cc_import(
    name = "so_libs",
    shared_library = ":so_libs_copy",
    deps = [":base_so_libs"],
    visibility = ["@libcamera_dev_{arch}//:__pkg__"],
)

cc_import(
    name = "base_so_libs",
    shared_library = ":base_so_libs_copy",
    visibility = ["@libcamera_dev_{arch}//:__pkg__"],
)

copy_file(
    name = "so_libs_copy",
    src = "usr/lib/{path}/libcamera.so.0.5.2",
    out = "usr/lib/{path}/libcamera.so.0.5",
)

copy_file(
    name = "base_so_libs_copy",
    src = "usr/lib/{path}/libcamera-base.so.0.5.2",
    out = "usr/lib/{path}/libcamera-base.so.0.5",
)
""".format(arch=arch, path=path),
        )

        http_archive(
            name = "libcamera_dev_{}".format(arch),
            urls = ["https://github.com/raspberrypi/libcamera/releases/download/v0.5.2%2Brpt20250903/libcamera-0.5.2+rpt20250903.tar.xz"],
            sha256 = "a3e3da6f8926313f0ed5eb86cf1b4ae209f4f640169a2be44a07d6233192150a",
            build_file_content = """
load("@rules_cc//cc:defs.bzl", "cc_library")

cc_library(
    name = "libcamera_dev",
    hdrs = glob(["libcamera-0.5.2/include/**/*.h"], allow_empty=False),  # or libcamera-v0.5.2
    includes = ["libcamera-0.5.2/include"],
    deps = [
        "@libcamera_{arch}//:so_libs",
        "@libcamera_{arch}//:base_so_libs",
    ],
    visibility = ["//visibility:public"],
)
""".format(arch=arch),
        )

libcamera_dev = module_extension(implementation = libcamera_dev_impl)
