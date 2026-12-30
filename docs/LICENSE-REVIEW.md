# SendToZeus 0.1.5 licensing review

The [license](../LICENSE) applies to the current source and rebuilt plugin packages. See [image rights](IMAGE-RIGHTS.md) for separate restrictions.

## Reuse and redistribution

The integrated plugin and its OpenCPN adapter are licensed under GPL-2.0-or-later. Original independent components identified in LICENSE are dedicated under [CC0](CC0-1.0.txt). This dedication covers only rights held by the project owner.

SendToZeus runs inside OpenCPN. It subclasses the plugin API, calls host functions and exchanges route and waypoint objects with the host. Both SDK headers carry a GPL-2.0-or-later notice from David S. Register (2010–2024). Neither header contains a plugin linking exception. The scope of copyright over an interface alone does not settle the status of the combined work.

When redistributing binaries, provide the GPL text and the matching source including the build scripts and interface definitions. The separate source ZIP contains the project source, both API headers and the license notices. Use the external development tools described in the platform build guides. See [GPL v2, sections 1–3](https://opensource.org/license/gpl-2-0) and [OpenCPN licensing](https://github.com/OpenCPN/OpenCPN/blob/Release_5.14.2/LICENSING).

## Build inputs and package contents

Each archive contains one metadata file and one plugin library. Neither includes the OpenCPN executable, SDK, wxWidgets, libcurl, system runtime libraries, charts or screenshots. The runtime dependencies are external. Header and inline code still need consideration.

| Input | Windows x86 | Debian 12 ARM64 |
| --- | --- | --- |
| API 1.20 header, exact byte match | [opencpn-libs, api-20](https://github.com/OpenCPN/opencpn-libs/blob/2432bd722b1a1fc5d3854ea63282f64503fe21b6/api-20/ocpn_plugin.h) | [OpenCPN 5.14.2](https://github.com/OpenCPN/OpenCPN/blob/Release_5.14.2/include/ocpn_plugin.h) |
| wxWidgets development files | wxMSW 3.2 | wxGTK 3.2.2 |
| libcurl development files | 7.58.0 | 7.88.1 |
| External runtime | Windows, MSVC and Universal CRT | glibc, libgcc and libstdc++ |
| Current open-source field | `true` | `true` |

- [wxWidgets](https://wxwidgets.org/about/licence/) provides a binary distribution exception. No modified wxWidgets distribution was identified.
- [curl](https://curl.se/docs/copyright.html) requires its copyright and permission notice in copies. Retain the applicable notices for any curl material distributed. Recheck if bundling libraries in future.
- The metadata flags indicate source availability. The license file defines the terms.

## Provenance and images

The project history and [credits](CREDITS.md) document technical references. A limited comparison of the three project source files against 13 source files in [GPX Export](https://github.com/wholybee/gpx_export_pi/tree/2b66eec33473c099937fb8c40f6e5631ad1ee7de) and 34 in [signalk-navico-routes](https://github.com/hoeken/signalk-navico-routes/tree/53f3e6cd2e63311fe1779e0ba90870034fd95094) found no identical lines of at least 24 non-whitespace bytes after removing whitespace. This check cannot exclude adapted code. No forum attachments or third-party project sources are bundled.

See [image rights](IMAGE-RIGHTS.md) for the seven retained screenshots and [release checks](REVIEW.md) for outstanding work.
