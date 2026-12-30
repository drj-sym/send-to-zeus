# 0.1.5 release review

[Download 0.1.5](https://github.com/drj-sym/send-to-zeus/releases/tag/v0.1.5) · [Test coverage](TESTING.md)

## Changes in 0.1.5

Version 0.1.5 warns before creating an internal folder under **My Files**. The initial choice is **Cancel**. The recommended destination is a separate SD data card. The [user guide](GUIDE.md) covers single-waypoint confirmation, file conflicts and manual import.

The release uses neutral package metadata, an explicit Windows SDK path and a neutral GPX creator label. The original hardware-test archives are intentionally excluded. Their checksums must not be used for new builds.

## Licensing and provenance

The [license review](LICENSE-REVIEW.md) records the verified SDK sources, the package dependencies and the adopted distribution terms. License approval remains open.

## Verification and limitations

- [x] Check both build headers against upstream and review dependencies and provenance.
- [x] Rebuild for [Windows](../windows/README.md) and [ARM64](../linux/README.md). Check identifying strings, paths and metadata.
- [x] Attach both packages, the matching source ZIP, COPYING.txt, SHA256SUMS and the [card marker](../data-card/OPENCPN.TAG).
- [x] Apply the license scope and prepare notices, license text and matching source.
- Screenshots are excluded from the software licenses. See [sources and limits](IMAGE-RIGHTS.md).
- [x] Align both metadata files with the approved terms and rebuild the packages.
- [ ] Repeat the [hardware checks](TESTING.md) on the final archives, including graphical installation, version display, card selection, transfer and manual import.
