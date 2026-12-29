# 0.1.5 release review

**Private draft. No release or plugin download has been published.**

## Changes to review

Version 0.1.5 warns before creating an internal folder under **My Files**. The initial choice is **Cancel**. The recommended destination is a separate SD data card. The [user guide](GUIDE.md) covers single-waypoint confirmation, file conflicts and manual import.

The review copy uses neutral package metadata, an explicit Windows SDK path and a neutral GPX creator label. The original hardware-test archives are intentionally excluded. Their checksums must not be used for new builds.

## Licensing and provenance

The proposed terms for original project material are [CC0 1.0 Universal](CC0-1.0.txt). This text is included for review. It does not grant rights to third-party material. The upstream references are listed in [Credits](CREDITS.md). The screenshots show third-party software and are outside the proposed code dedication.

Before distribution, verify the provenance of the source and the obligations for each build, including the [OpenCPN API header](https://github.com/OpenCPN/OpenCPN/blob/Release_5.14.2/include/ocpn_plugin.h), [wxWidgets](https://www.wxwidgets.org/about/licence/) and [libcurl](https://curl.se/docs/copyright.html). The API header carries a GPL notice. Do not treat the proposed terms for original files as clearance for a linked binary. Finalize the license notice, required source and notices, and package metadata before release.

## Pre-release checklist

- [ ] Review all English documentation, credits and screenshots. Confirm distribution rights.
- [ ] Build fresh archives for [Windows](../windows/README.md) and [ARM64](../linux/README.md). Check each archive for identifying strings, paths and metadata.
- [ ] Repeat the [hardware checks](TESTING.md) on the final archives, including installation, version display, card selection, transfer and manual import.
- [ ] Generate a new SHA256SUMS file for the exact builds. Prepare the two plugin archives and the unchanged [card marker](../data-card/OPENCPN.TAG) as separate download assets.
- [ ] Update draft wording, verify private review is complete and obtain explicit approval before changing visibility or publishing anything.
