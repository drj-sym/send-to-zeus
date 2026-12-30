# SendToZeus plugin for OpenCPN

**Send routes and waypoints from OpenCPN to a B&G Zeus³S.**

Plan a route in OpenCPN, right-click a leg and choose **Send to Zeus**. The plugin writes a GPX file to the chartplotter over the local network and reads it back to verify the transfer. Import the file on the Zeus when you are ready. You can also send a single waypoint.

**Tested with OpenCPN 5.14.2 and a B&G Zeus³S 9** on Windows and Raspberry Pi. [See the hardware tests and limits](docs/TESTING.md).

> **0.1.5 · Private review draft**
> This repository contains source code and documentation. No installable packages have been released here. [Choosing the right download and importing it into OpenCPN](docs/INSTALL.md)

![A three-point test route after manual import on the Zeus³S 9](docs/images/zeus.png)

*The Zeus route editor after importing the test route from the Raspberry Pi. All three waypoint names appeared in order.*

## First transfer

1. [Install the plugin](docs/INSTALL.md) and enable **SendToZeus** in **Options → Plugins**.
2. [Prepare a separate SD data card](docs/INSTALL.md#prepare-a-data-card). Never use a card containing navigation charts.
3. In **Preferences**, select the correct card slot, test the connection and save the destination.
4. [Send a route or one waypoint](docs/GUIDE.md). On the Zeus, open **Home → Storage**, select the GPX file and choose **Import**.
5. Check every waypoint and leg against your original plan before using the route.

The computer and plotter need a trusted local network and the plotter must offer GoFree FTP. No bridge, Signal K server, pairing PIN or Python installation is needed to run a built plugin. FTP is unencrypted. The plugin neither activates navigation nor controls an autopilot.

## Documentation

| I want to… | Read |
| --- | --- |
| Choose a package, install it and configure storage | [Installation with screenshots](docs/INSTALL.md) |
| Send, import, replace or remove a GPX file | [User guide and troubleshooting](docs/GUIDE.md) |
| Check what was tested on real hardware | [Test results](docs/TESTING.md) |
| Build a plugin archive | [Windows x86](windows/README.md) · [Debian 12 ARM64](linux/README.md) |
| Understand the background and credits | [Prior work and acknowledgements](docs/CREDITS.md) |
| Check the proposed license and remaining work | [Release review](docs/REVIEW.md) |

## About this project

SendToZeus is an independent plugin maintained by **drj-sym**. This repository is for publishing maintained versions. It does not accept pull requests or external patches. The intended terms for original project code allow independent forks and redistribution. See the [license review](docs/LICENSE-REVIEW.md) before redistribution.
