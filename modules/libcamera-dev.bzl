load("//:deb_package.bzl", "deb_archive")


def libcamera_dev_impl(ctx):
    ARCHS_AND_METADATA = [("amd64",
                           "fb477385637c8afabdd3089a78333964144394872897aec3b31a0b65020eefdb",
                           "6db7b719a125adcdbb9c1228b884bf5daeee3157f049c784ad6189be11cbe137",
                           "x86_64-linux-gnu"),
                          ("armhf",
                           "3171e4f51bdf873c052b2fc98e678fb5a0dd61ab76040a4d4be384c983e94cf6",
                           "98d4d369e5e4e7fd3e7d5017b658d14be56faa5ccac410a4202fb0f09851a920",
                           "arm-linux-gnueabihf")]

    for arch, hash, hash_dev, path in ARCHS_AND_METADATA:
        deb_archive(
            name = "libcamera_{}".format(arch),
            urls=["http://ftp.se.debian.org/debian/pool/main/libc/libcamera/libcamera0.7_0.7.2-1_{}.deb".format(arch)],
            sha256=hash,
            build_file_content = """
load("@rules_cc//cc:defs.bzl", "cc_import")

# Expose the versioned .so files (adjust path for arm64 vs amd64 if needed)
cc_import(
    name = "so_libs",
    shared_library = "usr/lib/{path}/libcamera.so.0.7",
    deps = [":base_so_libs"],
    visibility = ["@libcamera_dev_{arch}//:__pkg__"],
)

cc_import(
    name = "base_so_libs",
    shared_library = "usr/lib/{path}/libcamera-base.so.0.7",
    visibility = ["@libcamera_dev_{arch}//:__pkg__"],
)
""".format(arch=arch, path=path),
        )

        deb_archive(
            name = "libcamera_dev_{}".format(arch),
            urls = ["http://ftp.se.debian.org/debian/pool/main/libc/libcamera/libcamera-dev_0.7.2-1_{}.deb".format(arch)],
            sha256 = hash_dev,
            build_file_content = """
load("@rules_cc//cc:defs.bzl", "cc_library")

cc_library(
    name = "libcamera_dev",
    hdrs = glob(["usr/include/libcamera/libcamera/**/*.h"]),
    includes = ["usr/include/libcamera"],
    deps = [
        "@libcamera_{arch}//:so_libs",
        "@libcamera_{arch}//:base_so_libs",
    ],
    visibility = ["//visibility:public"],
)
""".format(arch=arch),
        )

libcamera_dev = module_extension(implementation = libcamera_dev_impl)
