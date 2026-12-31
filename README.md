# SendToZeus for OpenCPN

**Send a route or a single waypoint from OpenCPN to your B&G Zeus³S over your boat’s local network.**

Suppose you’ve just plotted tomorrow’s passage on your laptop. With SendToZeus, you can leave the SD card in the plotter. Right-click a leg of your route in OpenCPN, choose **Send to Zeus**, then import the file at the helm. Just want to save a favourite anchorage? Right-click its waypoint instead.

[Download 0.1.5](https://github.com/drj-sym/send-to-zeus/releases/tag/v0.1.5) · [Install with screenshots](docs/INSTALL.md) · [Share feedback](https://github.com/drj-sym/send-to-zeus/issues/new?template=feedback.md)

## A thank you to the sailing community

This plugin grew out of a question many of us have asked. How do you get a route from OpenCPN onto a Zeus without carrying a card back and forth?

Thank you to **Kees (merrimac)**, **CyKlop**, **Steve (stevead)** and **Jay P** for sharing what worked, and what went wrong, in the [Cruisers Forum discussion on sending OpenCPN routes to a B&G Zeus](https://www.cruisersforum.com/forums/f134/opencpn-routes-to-b-and-g-zeus3-mfd-237668.html). Their examples showed how to reach the plotter over FTP, transfer GPX files and spot problems with storage folders.

Thanks also to the **OpenCPN contributors**, **Warren Holybee** for [GPX Export](https://github.com/wholybee/gpx_export_pi/releases/tag/v0.3.7) and **Zach Hoeken** for documenting [another way to exchange routes with Navico plotters](https://github.com/hoeken/signalk-navico-routes). **Claude (Anthropic)** and **Codex (OpenAI)** helped develop SendToZeus as AI coding assistants. [More about the people, projects and forum posts](docs/CREDITS.md)

## What happens when you choose Send to Zeus?

| What you want to send | Where to right-click | What the Zeus receives |
| --- | --- | --- |
| Tomorrow’s route | The line between two waypoints | One GPX route with the points in sailing order |
| A single anchorage or meeting point | The waypoint itself, then confirm **Send Waypoint Only** | One GPX waypoint, even if the point belongs to a route |

SendToZeus creates the GPX file for you, checks the marker on your selected data card and transfers the file using GoFree FTP. It then reads the file back and compares it with the original. If the filename already exists, you can **Keep Both**, **Replace** or **Cancel**. For example, keeping both versions of `Harbor_Run.gpx` gives the new file a name such as `Harbor_Run_01.gpx`.

**On the Zeus**, open **Home → Storage**, select the file on the card and choose **Import**. A verified transfer tells you the file arrived intact. You still decide when to import it and whether to navigate. Check the positions and every leg against your plan before use. SendToZeus never starts navigation or controls the autopilot.

![Three named waypoints in the B&G Zeus³S 9 route editor](docs/images/zeus.png)

*Here’s what our Raspberry Pi test looked like on the Zeus³S 9. Rows 0–2 show Pi Mole, Pi Sand and Pi Bake in the same order as in OpenCPN. [Image source](docs/IMAGE-RIGHTS.md)*

## Try it on your boat

1. [Download the plugin](https://github.com/drj-sym/send-to-zeus/releases/tag/v0.1.5) for **32-bit OpenCPN on Windows** or **Raspberry Pi running Debian 12 ARM64**. Leave the `.tar.gz` file compressed. In OpenCPN, choose **Options → Plugins → Import plugin…** and enable SendToZeus.
2. [Prepare a dedicated SD data card](docs/INSTALL.md#prepare-a-data-card) with `OpenCPN/OPENCPN.TAG`. **Never use a chart card.** Once prepared, the card can stay in the plotter.
3. Connect the computer and Zeus to a trusted local network. In **Preferences**, choose the card slot, select **Test Connection** and save the destination. GoFree FTP is unencrypted. You don’t need a separate server or a Signal K installation.
4. Try a short test route while stationary. [Follow the illustrated guide](docs/GUIDE.md) to send it, import it and check the result. You can also list and delete transferred files in **Preferences**. Deleting a GPX file leaves any previously imported route on the Zeus.

**Tested with OpenCPN 5.14.2 and a B&G Zeus³S 9** using Windows and Raspberry Pi. The original 0.1.5 builds were tested on the plotter. The downloadable rebuilds passed loader checks. A repeat test on the plotter is still outstanding. [Full test results and limitations](docs/TESTING.md)

## How did it work for you?

[Open an issue to share feedback or ask a question](https://github.com/drj-sym/send-to-zeus/issues/new?template=feedback.md) with your GitHub account. We’d love to hear which plotter you tried and what would make your next transfer easier. You can also [comment on existing issues](https://github.com/drj-sym/send-to-zeus/issues).

Comments are public. Please leave out personal details, coordinates, GPX files and network addresses.

## Documentation

| I want to… | Read |
| --- | --- |
| Choose a package, install it and configure storage | [Installation with screenshots](docs/INSTALL.md) |
| Send, import, replace or remove a GPX file | [User guide and troubleshooting](docs/GUIDE.md) |
| Check what was tested on real hardware | [Test results](docs/TESTING.md) |
| Build a plugin archive | [Windows x86](windows/README.md) · [Debian 12 ARM64](linux/README.md) |
| Understand the background and credits | [Prior work and acknowledgements](docs/CREDITS.md) |
| Check reuse terms and remaining work | [License](LICENSE) · [Screenshot sources](docs/IMAGE-RIGHTS.md) · [Release review](docs/REVIEW.md) |

## About this project

SendToZeus is an independent plugin maintained by **drj-sym**. Questions and suggestions are welcome. Maintenance stays with drj-sym, and pull requests are disabled. You may fork and redistribute the plugin under **GPL-2.0-or-later**. Independently reusable original components, including the transfer code and original documentation text, are dedicated under **CC0-1.0**. Screenshots are excluded. See the [license](LICENSE) and [dependency notes](docs/LICENSE-REVIEW.md).
