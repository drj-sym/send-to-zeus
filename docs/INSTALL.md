# Install SendToZeus in OpenCPN

[Overview](../README.md) · [Send your first route](GUIDE.md) · [Tested systems](TESTING.md)

## Choose the plugin archive

**Review status:** No release has been published. The following steps apply once the packages are available, or if you have built a matching package yourself.

Open [GitHub Releases](https://github.com/drj-sym/send-to-zeus/releases), select a version and expand **Assets**. Download **one** plugin archive for your OpenCPN installation. These are the expected filenames for 0.1.5.

| OpenCPN installation | Plugin archive |
| --- | --- |
| Windows, 32-bit OpenCPN with wxWidgets 3.2 | `SendToZeus-0.1.5-msvc-wx32-10-x86.tar.gz` |
| Raspberry Pi, Debian 12 Bookworm, 64-bit ARM | `SendToZeus-0.1.5_debian-arm64-12-arm64.tar.gz` |

On Windows the architecture of **OpenCPN** matters. The x86 plugin is for a 32-bit host, even on 64-bit Windows. Neither package is intended for macOS, a 64-bit Windows host or a 32-bit Raspberry Pi system.

**Keep the file compressed.** GitHub also offers **Source code (zip)** and **Source code (tar.gz)**. Those contain the repository files and cannot be imported as plugins. If your browser unpacked the archive, download it again with automatic extraction disabled.

## Import and enable

1. Start OpenCPN. Click the **gear icon** on the main toolbar to open **Options**.
2. Select **Plugins**. At the bottom of the list click **Import plugin…**. You do not need to update the catalog to import a local file.

   <img src="images/import.png" alt="Import plugin between Update Plugin Catalog and Settings" width="650">

   *OpenCPN 5.14.2 on Windows. The middle button imports a local package. The left button updates the catalog. [Source](IMAGE-RIGHTS.md)*

3. In the file picker, open your download folder. Select the complete `SendToZeus-…tar.gz` archive and choose **Open**. Follow the prompts. Restart OpenCPN if requested.
4. Reopen **Options → Plugins**, find **SendToZeus** and tick **Enabled**. Click the row to expand it. Confirm the expected version and the **[Imported]** label. For the tested build, the version is **0.1.5**.
5. Choose **Preferences** to configure your plotter. If the plugin is missing or disabled after a restart, check the package architecture and OpenCPN log before continuing.

![SendToZeus 0.1.5 imported and enabled in the Windows plugin manager](images/manager.png)

*OpenCPN 5.14.2. The imported label identifies the installation method. Check Enabled separately on the right. [Source](IMAGE-RIGHTS.md)*

## Prepare a data card

> **Use a dedicated writable SD data card. Never use a chart card.** The marker below is your permission to write to the card. It cannot detect what else is on it.

1. Insert the data card into your computer. Create a folder called `OpenCPN` at the root of the card.
2. Open [OPENCPN.TAG](../data-card/OPENCPN.TAG) and choose **Download raw file**. Place the unchanged file inside that folder. Avoid an extra `.txt` extension. This file is separate from the plugin archive.
3. Check that the card contains `OpenCPN/OPENCPN.TAG`. The content must be exactly `OpenCPN data card v1` followed by one LF line ending. Do not edit it in a word processor.
4. Eject the card safely and insert it into the plotter. The hardware test used **Slot 1**, shown as **Memory card - Top** on the test unit. Check your own slot labels.

Keep the marker there even if you later change the upload folder. A missing or incorrect marker blocks SD operations. There is no automatic fallback to internal storage. Do not change cards while the plugin is accessing the plotter.

## Set the destination

<img src="images/preferences.png" width="510" alt="Preferences with device ZEUS, SD Card - Slot 1 and destination folder OpenCPN">

*SendToZeus 0.1.5 on Windows. The slot belongs in Storage. Only the folder name goes in the next field. [Source](IMAGE-RIGHTS.md)*

| Field | What to enter |
| --- | --- |
| **Device name or IP** | The plotter hostname, initially `ZEUS`, or its current IPv4 address. Omit the protocol, port and path. |
| **Storage** | Select the slot holding the prepared data card. Check this explicitly after an upgrade. |
| **Destination folder** | Enter `OpenCPN`. The storage selection supplies the path prefix. |

Click **Test Connection**, then **Save Destination**. Close the OpenCPN options with **OK**. The destination is saved in the current OpenCPN profile. A previous **My Files** destination can survive an upgrade.

**Why use an SD card?** On the tested Zeus³S 9, an empty folder created by FTP under **My Files** could not be removed, even after a factory reset. Version 0.1.5 warns before creating an internal folder. Choose **Cancel** and use the data card instead.

Continue with [sending and importing a route or waypoint](GUIDE.md).
