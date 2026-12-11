def deb_archive_impl(ctx):
    ctx.download_and_extract(
        url = ctx.attr.urls,
        sha256 = ctx.attr.sha256,
        type = "deb",
    )

    res = ctx.execute(["sh", "-c", "tar -xf data.tar.*"])
    if res.return_code != 0:
        fail("Failed to extract data.tar.*: " + res.stderr)

    ctx.file("BUILD.bazel", ctx.attr.build_file_content)

deb_archive = repository_rule(
    implementation = deb_archive_impl,
    attrs = {
        "urls": attr.string_list(mandatory = True),
        "sha256": attr.string(mandatory = True),
        "build_file_content": attr.string(mandatory = True),
    },
)
