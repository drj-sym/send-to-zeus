# 0.1.5 release review

**Private draft. No release or plugin download has been published.**

## Changes to review

Version 0.1.5 warns before creating an internal folder under **My Files**. The initial choice is **Cancel**. The recommended destination is a separate SD data card. The [user guide](GUIDE.md) covers single-waypoint confirmation, file conflicts and manual import.

The review copy uses neutral package metadata, an explicit Windows SDK path and a neutral GPX creator label. The original hardware-test archives are intentionally excluded. Their checksums must not be used for new builds.

## Licensing and provenance

The [license review](LICENSE-REVIEW.md) records the verified SDK sources, the package dependencies and the recommended distribution terms. License approval remains open.

## Pre-release checklist

- [x] Check both build headers against upstream and review dependencies and provenance.
- [x] Rebuild for [Windows](../windows/README.md) and [ARM64](../linux/README.md). Check identifying strings, paths and metadata.
- [x] Attach the two private review packages, SHA256SUMS and the [card marker](../data-card/OPENCPN.TAG) to the unpublished draft.
- [ ] Approve the license scope, confirm screenshot rights and prepare notices, license text and corresponding source.
- [ ] Align both metadata files with the approved terms. Rebuild changed packages and replace their checksums and draft assets.
- [ ] Repeat the [hardware checks](TESTING.md) on the final archives, including graphical installation, version display, card selection, transfer and manual import.
- [ ] Review the English documentation and draft wording. Obtain explicit approval before changing visibility or publishing anything.
