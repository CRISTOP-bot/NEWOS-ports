# zlib for NEWOS

Static zlib dependency for NEWOS ports (musl x86_64). Built from official
zlib release tarball by `scripts/build-zlib.sh`.

- Upstream: https://zlib.net/
- Version: 1.3.1
- License: zlib license
- Output: `ports/build/zlib-newos/prefix/{lib,include}` (static `libz.a`)

This is a build dependency for other ports; it is not installed as a `/bin`
command in the image.
