# Build for Raspberry Pi on Debian 12 ARM64

For a ready-made archive, follow the [installation guide](../docs/INSTALL.md). The native build targets a 64-bit ARM Bookworm system with OpenCPN 5.14.2 and plugin API 1.20.

Install the matching OpenCPN development header and runtime, a C++17 compiler, Python 3, pkg-config, libcurl development files, wxWidgets GTK3 development files with wx-config, binutils and ldd. Use the same architecture and compatible wxWidgets libraries as the host.

From the repository root, adjust the two paths to your system.

```bash
export OCPN_INCLUDE="$HOME/OpenCPN-5.14/include"
export OCPN_BINARY=/usr/local/bin/opencpn
mkdir -p build
bash linux/build.sh "$PWD/build"
```

The header directory must contain `ocpn_plugin.h`. The output directory must exist. Choose a clean one for each build. The package script checks ELF architecture, dependencies, host symbols, entry points, metadata and archive contents, then reports SHA-256.

The resulting `SendToZeus-0.1.5_debian-arm64-12-arm64.tar.gz` contains metadata and `lib/opencpn/libsendtozeus_pi.so` under one package folder. The build does not install it.

## Isolated dialog tests

With Xvfb, xauth, timeout and wxWidgets available, run `bash linux/test_conflict.sh`. This compiles the dialog code separately, exercises the conflict choices and folder warning, and does not connect to a plotter. For transfer tests, see [Testing](../docs/TESTING.md).
