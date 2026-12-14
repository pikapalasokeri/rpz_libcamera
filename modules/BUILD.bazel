alias(
    name="libcamera_dev",
    actual=select({
        "//platform:is_pi_zero": "@libcamera_dev_armhf//:libcamera_dev",
        "//conditions:default": "@libcamera_dev_amd64//:libcamera_dev",
    }),
    visibility = ["//visibility:public"]
)
