# rpz_libcamera

rpz_libcamera is a small repo for me to
* experiment with libcamera on a raspberry pi zero, and
* practice bazel.

The repo currently only contains a way to build and link a libcamera application on host (amd64) and target (raspberry pi zero) platforms:
* `bazel build //:main`
* `bazel build //:main --platforms=//platform:pi_zero`
* `bazel build //:main -c opt`

## System provided packages

I'm so so sorry, but the system must provide:
* liblttng-ust-dev
* libcamera0.5.2 (if cross-compiling and deploying to raspberry pi, unless you also deploy libcamera)
