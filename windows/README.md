# Build for Windows x86

For an existing package, use the [installation guide](../docs/INSTALL.md). These instructions are for building the plugin from source.

The tested host was **OpenCPN 5.14.2**, a 32-bit process on Windows 10. Use Python 3, Visual Studio 2022 Build Tools with x86 C++ tools, a Windows SDK and compatible 32-bit OpenCPN, wxWidgets and libcurl development files. The SDK is not included. Supply its root with `--sdk`.

The build script expects this layout under that directory.

```text
opencpn-libs/api-20/ocpn_plugin.h
opencpn-libs/api-20/msvc-wx32/opencpn.lib
wx/include/
wx/lib/vc14x_dll/mswu/
wx/lib/vc14x_dll/               (release import libraries)
buildwin/include/curl/
buildwin/libcurl.lib
```

From the project root in PowerShell, substitute your SDK directory.

```powershell
python windows\build.py --sdk "C:\SDK\OpenCPN"
```

If OpenCPN is installed elsewhere, add `--host` followed by the folder containing `opencpn.exe`. Use `--out` to specify a new archive path.

The builder invokes the x86 MSVC toolchain in a temporary directory, checks the DLL architecture, entry points and imports, and performs a separate loader check. It validates metadata and reads the package back. The default output is `SendToZeus-0.1.5-msvc-wx32-10-x86.tar.gz` in the current directory. Record its SHA-256 digest. The archive contains metadata and `plugins/sendtozeus_pi.dll` under one package folder.

A successful loader check does not exercise plugin initialization or the chart menu. Import and test the exact archive before distribution.
