load("//modules:deb_archive.bzl", "deb_archive")


def libcamera_dev_impl(ctx):
    ARCHS_AND_METADATA = [("amd64",
                           "a086a8ba6efb579994bf2c910ecf9cf771758d63210e28700c0d3d154a22f4a6",
                           "891c5ffa2144b8592fa60d0c71dacb151e65c59a78e22cb0bcd0cad5a7e9de9c",
                           "x86_64-linux-gnu"),
                          ("armhf",
                           "35a9709d4114b4cb32cd03bb9243ed7ec2c7171c841f4fe229933d4ba63e2ac3",
                           "87101d2d57e89aba41c39bfd76c6a78e01c0fc300af39ac176a58ab68aa2ac13",
                           "arm-linux-gnueabihf")]

    for arch, hash, hash_dev, path in ARCHS_AND_METADATA:
        deb_archive(
            name = "libcamera_{}".format(arch),
            urls=["http://ftp.se.debian.org/debian/pool/main/libc/libcamera/libcamera0.0.3_0.0.3-6_{}.deb".format(arch)],
            sha256=hash,
            build_file_content = """
load("@rules_cc//cc:defs.bzl", "cc_import")

# Expose the versioned .so files (adjust path for arm64 vs amd64 if needed)
cc_import(
    name = "so_libs",
    shared_library = "usr/lib/{path}/libcamera.so.0.0.3",
    deps = [":base_so_libs"],
    visibility = ["@libcamera_dev_{arch}//:__pkg__"],
)

cc_import(
    name = "base_so_libs",
    shared_library = "usr/lib/{path}/libcamera-base.so.0.0.3",
    visibility = ["@libcamera_dev_{arch}//:__pkg__"],
)
""".format(arch=arch, path=path),
        )

        deb_archive(
            name = "libcamera_dev_{}".format(arch),
            urls = ["http://ftp.se.debian.org/debian/pool/main/libc/libcamera/libcamera-dev_0.0.3-6_{}.deb".format(arch)],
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
