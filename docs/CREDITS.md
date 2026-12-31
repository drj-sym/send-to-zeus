# Background and acknowledgements

The starting point was a practical question. Could someone plan a route on a computer and send it straight to the plotter without moving a card back and forth? The community had already documented the FTP connection. SendToZeus brings that workflow into the OpenCPN route and waypoint menus and adds destination checks, file handling and read-back verification.

## Cruisers Forum

Thanks to the contributors to [OpenCPN routes to B&G Zeus3 MFD](https://www.cruisersforum.com/forums/f134/opencpn-routes-to-b-and-g-zeus3-mfd-237668.html). The post numbers below refer to that discussion.

| Contributor | Prior work |
| --- | --- |
| **Kees (merrimac)** · posts 4, 7, 9 and 10 | Explained anonymous FTP access on the Zeus and published the [NOS FTP walkthrough](https://merrimac.nl/2022/06/19/nos-ftp/). |
| **CyKlop** · post 13 | Demonstrated a direct command-line GPX upload with curl. |
| **Steve (stevead)** · post 14 | Described Zeus and Vulcan network integration and attached a reference sheet named `zeus.pdf`. |
| **Jay P** · post 15 | Documented a practical OpenCPN-to-Zeus³S GPX workflow and reported a folder write problem after reboot. |

## GitHub projects and technical references

- **Warren Holybee (wholybee)** — [GPX Export for OpenCPN, v0.3.7](https://github.com/wholybee/gpx_export_pi/releases/tag/v0.3.7). Its chartplotter export and FTP workflow provided an earlier OpenCPN reference.
- **Zach Hoeken (hoeken)** — [signalk-navico-routes](https://github.com/hoeken/signalk-navico-routes) and its [development notes](https://github.com/hoeken/signalk-navico-routes/blob/main/docs/DEVELOPMENT.md). This separate approach uses the GoFree HTTP service and USR data. SendToZeus uses GPX over FTP and does not require Signal K.
- **The OpenCPN contributors** — the 5.14.2 sources show how [the context menu passes the selected object](https://github.com/OpenCPN/OpenCPN/blob/Release_5.14.2/gui/src/canvas_menu.cpp#L2001-L2029) and how [plugins retrieve route data](https://github.com/OpenCPN/OpenCPN/blob/Release_5.14.2/gui/src/ocpn_plugin_gui.cpp#L1549-L1571).

These acknowledgements describe research and prior work. They do not imply endorsement or responsibility for SendToZeus. The linked publications and projects retain their own terms.

## Development assistance

Thank you to **Claude** (Anthropic) and **Codex** (OpenAI) for assisting with development. Both are AI coding assistants. **drj-sym** maintains the plugin and decides what goes into each release.
