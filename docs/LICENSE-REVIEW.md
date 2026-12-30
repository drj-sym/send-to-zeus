# SendToZeus 0.1.5 licensing review

**Decision for the private draft — hold public distribution.** This review covers the two packages built from [4827698](https://github.com/drj-sym/send-to-zeus/commit/4827698e23ebcc517ad06cd6e95bec9f8c8c3fe7). It records a distribution recommendation. It does not change the license of any file.

## What may be reused

The proposed [CC0 dedication](CC0-1.0.txt) could cover independently authored code, scripts and original prose to the extent the project owner controls the rights. It has not been applied. [CC0](https://creativecommons.org/publicdomain/zero/1.0/) cannot waive another party's rights. Exclude third-party interfaces, graphics, trademarks and screenshots from any blanket dedication.

SendToZeus runs inside OpenCPN. It subclasses the plugin API, calls host functions and exchanges route and waypoint objects with the host. Both SDK headers carry a GPL-2.0-or-later notice from David S. Register (2010–2024). Neither header contains a plugin linking exception. The scope of copyright over an interface alone does not settle the status of the combined work.

**Recommended distribution approach.** Keep CC0 available for separately reusable original material if approved. For the integrated plugin, use GPL-2.0-or-later terms compatible with the API, subject to all applicable component terms. Preserve upstream notices and include the full license. Provide the exact corresponding source, build and installation scripts and required interface definitions alongside each binary. Check the precise dependencies and any redistribution conditions of the toolchain. Do not rely on a moving branch or a link to the host alone. See [GPL v2, sections 1–3](https://opensource.org/license/gpl-2-0) and [OpenCPN licensing](https://github.com/OpenCPN/OpenCPN/blob/Release_5.14.2/LICENSING).

## Build inputs and package contents

Each archive contains one metadata file and one plugin library. Neither includes the OpenCPN executable, SDK, wxWidgets, libcurl, system runtime libraries, charts or screenshots. The runtime dependencies are external. Header and inline code still need consideration.

| Input | Windows x86 | Debian 12 ARM64 |
| --- | --- | --- |
| API 1.20 header, exact byte match | [opencpn-libs, api-20](https://github.com/OpenCPN/opencpn-libs/blob/2432bd722b1a1fc5d3854ea63282f64503fe21b6/api-20/ocpn_plugin.h) | [OpenCPN 5.14.2](https://github.com/OpenCPN/OpenCPN/blob/Release_5.14.2/include/ocpn_plugin.h) |
| wxWidgets development files | wxMSW 3.2 | wxGTK 3.2.2 |
| libcurl development files | 7.58.0 | 7.88.1 |
| External runtime | Windows, MSVC and Universal CRT | glibc, libgcc and libstdc++ |
| Current open-source field | `no` | `false` |

- [wxWidgets](https://wxwidgets.org/about/licence/) provides a binary distribution exception. No modified wxWidgets distribution was identified.
- [curl](https://curl.se/docs/copyright.html) requires its copyright and permission notice in copies. Retain the applicable notices for any curl material distributed. Recheck if bundling libraries in future.
- The package flags describe the current private draft. They do not confer rights. Align both with the approved terms before building public packages.

## Provenance and images

The project history and [credits](CREDITS.md) document technical references. A limited comparison of the three project source files against 13 source files in [GPX Export](https://github.com/wholybee/gpx_export_pi/tree/2b66eec33473c099937fb8c40f6e5631ad1ee7de) and 34 in [signalk-navico-routes](https://github.com/hoeken/signalk-navico-routes/tree/53f3e6cd2e63311fe1779e0ba90870034fd95094) found no identical lines of at least 24 non-whitespace bytes after removing whitespace. This check cannot exclude adapted code. No forum attachments or third-party project sources are bundled.

The seven screenshots illustrate the software in use. They include third-party interface elements. Confirm the basis for using each image or replace it with original instructions before public distribution. Product names identify compatibility and imply no endorsement.

See the [remaining release checks](REVIEW.md). No public release is authorized by this review.
