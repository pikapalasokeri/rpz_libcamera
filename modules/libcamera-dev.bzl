load("//:deb_package.bzl", "deb_archive")


def libcamera_dev_impl(ctx):
    deb_archive(
        name = "libcamera_x86",
        urls=["http://ftp.se.debian.org/debian/pool/main/libc/libcamera/libcamera0.7_0.7.2-1_amd64.deb"],
        sha256="fb477385637c8afabdd3089a78333964144394872897aec3b31a0b65020eefdb",
        build_file_content = """
load("@rules_cc//cc:defs.bzl", "cc_import")

# Expose the versioned .so files (adjust path for arm64 vs amd64 if needed)
cc_import(
    name = "so_libs",
    shared_library = "usr/lib/x86_64-linux-gnu/libcamera.so.0.7",
    deps = [":base_so_libs"],
    visibility = ["@libcamera_dev_x86//:__pkg__"],
)

cc_import(
    name = "base_so_libs",
    shared_library = "usr/lib/x86_64-linux-gnu/libcamera-base.so.0.7",
    visibility = ["@libcamera_dev_x86//:__pkg__"],
)
""",
    )

    deb_archive(
        name = "libcamera_dev_x86",
        urls = ["http://ftp.se.debian.org/debian/pool/main/libc/libcamera/libcamera-dev_0.7.2-1_amd64.deb"],
        sha256 = "6db7b719a125adcdbb9c1228b884bf5daeee3157f049c784ad6189be11cbe137",
        build_file_content = """
load("@rules_cc//cc:defs.bzl", "cc_library")

cc_library(
    name = "libcamera_dev",
    hdrs = glob(["usr/include/libcamera/libcamera/**/*.h"]),
    includes = ["usr/include/libcamera"],
    deps = [
        "@libcamera_x86//:so_libs",
        "@libcamera_x86//:base_so_libs",
    ],
    visibility = ["//visibility:public"],
)
""",
    )

libcamera_dev = module_extension(implementation = libcamera_dev_impl)
