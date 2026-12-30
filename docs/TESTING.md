# SendToZeus 0.1.5 test results

**Tested with OpenCPN 5.14.2 and a real B&G Zeus³S 9 (Zeus 3S 9)** using a dedicated SD data card in Slot 1. The tests used synthetic routes. No autopilot operation was part of the test.

## Hardware checks

| Test | Windows 10, x86 plugin, release 1 | Raspberry Pi, Debian 12 ARM64, release 0 |
| --- | --- | --- |
| Import and enable the plugin | Passed | Passed |
| Reopen the manager and check 0.1.5 without an update arrow | Passed | Passed |
| Send a route to Slot 1 and verify the uploaded bytes | Passed | Passed |
| Keep Both creates the first numbered copy | Passed | Passed |
| Cancel a single waypoint, then confirm a separate transfer | Passed | Passed |
| Delete test files | Passed | Passed |
| Manually import a route and compare the three waypoint names in order | Passed | Passed |
| Detect an empty Slot 2 | Passed | Not verified |
| Cancel the warning before creating a folder in My Files | Passed | Not verified |

The route sent from the Raspberry Pi appeared as **Test Pi 2203**. The plotter showed **Pi Mole → Pi Sand → Pi Bake** in that order. The route points did not appear as separate standalone waypoints during this test.

![The imported test route in the Zeus route editor](images/zeus.png)

*B&G Zeus³S 9. Rows 0–2 show the three names above, with distances shown for two legs. [Source](IMAGE-RIGHTS.md)*

These observations refer to the original 0.1.5 test builds. The rebuild changes identifying metadata, the GPX creator label, some validation character sets and test fixtures. The hardware tests have not been repeated on the downloadable packages.

## Downloadable builds from c257a78

- Windows x86 passed the architecture, import and loader checks. The loader resolved both entry points and unloaded the DLL. It did not initialize the plugin.
- On Debian 12 ARM64, 48 host symbols, seven dialog cases and the loopback FTP test passed. The isolated command-line import produced a byte-identical library and version 0.1.5, but left the import XML empty. In the previous rebuild, the standalone loader failed because the command-line executable lacks `AddCanvasContextMenuItemExt`. OpenCPN 5.14.2 itself exports that symbol. Its log and process mappings confirmed that it loaded the library.
- Use the [graphical importer](INSTALL.md). Neither rebuilt archive has completed the graphical installation and chartplotter checks listed above.

## What remains unverified

- Actual writes to a card in Slot 2 and a complete standalone waypoint import into the plotter database.
- Recovery from every possible interruption during replacement on real hardware.
- Other plotters, firmware versions, operating systems and OpenCPN versions.

## Repeatable checks

From the repository root, run `python3 -B tests/test_ftp.py -v` with a C++17 compiler and libcurl development files. The test compiles a temporary driver and uses a loopback FTP server. It exercises GPX escaping, naming, path validation, card markers and slot changes, upload verification, collisions, replacement failures and deletion checks. It does not need a chartplotter.

On a compatible Debian desktop, run `bash linux/test_conflict.sh` for the isolated dialog tests. See [Linux build notes](../linux/README.md). These tests cannot establish successful import on a real Zeus.
