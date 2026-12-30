# Send a route or waypoint to the Zeus

[Overview](../README.md) · [Install and set up](INSTALL.md) · [Hardware tests](TESTING.md)

Start with a short test route while stationary. Confirm the selected device and storage in **Preferences** before sending. Back up important plotter data first.

## Choose the right object in OpenCPN

| Entire route | Single waypoint |
| --- | --- |
| Right-click the **line between two points**. Choose **Send to Zeus** near the bottom of the route menu. | Right-click the **point itself**. Choose **Send to Zeus** in the waypoint menu. |
| ![Lower section of the route context menu](images/route.png) | ![Waypoint menu with Send to Zeus below Send to Peer](images/waypoint.png) |

*OpenCPN 5.14.2. The same command appears in both menus. The Waypoint heading on the right identifies a single point. [Sources](IMAGE-RIGHTS.md)*

**Route.** Give the route a name and at least two points. The plugin exports a GPX route with the coordinates and names in their original order. Empty or duplicate point names receive unique replacements. If there is no name conflict, choosing the route command starts the transfer immediately.

**Waypoint.** Check the name in the confirmation dialog. **Send Waypoint Only** writes a single GPX waypoint. **Cancel** is selected by default and stops before connecting. If you wanted the whole route, cancel and right-click a leg instead.

![Confirmation for the single test waypoint, with Cancel selected](images/confirm.png)

*SendToZeus 0.1.5 on Windows. The outlined Cancel button is the default. Check the point name before choosing the other button. [Source](IMAGE-RIGHTS.md)*

## If the file already exists

A route named `Harbor Run` normally produces `Harbor_Run.gpx`. A standalone waypoint named `Pier` produces `WP_Pier.gpx`. The plugin shortens and cleans filenames, so different names can lead to the same file. Check the plotter, folder and filename in the dialog.

| Button | Result |
| --- | --- |
| **Keep Both** | Keeps the original and writes the next numbered copy, such as `Harbor_Run_01.gpx`. Numbering continues after the highest existing suffix. |
| **Replace** | Replaces the base file only. Numbered copies stay in place. If the contents match, the existing file is kept. |
| **Cancel** | Leaves the files unchanged. This is the default choice. |

For a first test, use **Keep Both** if you are unsure. Numbering changes only the filename. A previous import may still have the same route name on the plotter.

## Import on the B&G Zeus³S 9

1. Wait for the transfer confirmation. Note the filename, especially if you chose **Keep Both**. The plugin downloads the file again and compares the bytes.
2. On the Zeus, open **Home → Storage → Memory card → OpenCPN**. Select the actual slot and folder you configured. If the folder was already open, leave it and reopen it to refresh the list.
3. Select the exact GPX file and choose **Import**. If the plotter asks to overwrite existing data unexpectedly, cancel and check your backup and route names first.
4. For a route, open **Home → Waypoints → Routes** and inspect the imported route. Compare its name, number of points, point names, sequence, positions and legs with your original. Route points may be visible only inside the route. For a single waypoint, check the waypoint list separately.

![Imported route on the Zeus showing three named points in order](images/zeus.png)

*B&G Zeus³S 9. Read the Waypoint column from row 0 through row 2 to verify the route order. [Source](IMAGE-RIGHTS.md)*

**Transfer verified** means that the file was read back successfully. Import, route checks and any later decision to navigate remain separate steps. Never treat a successful file transfer as a navigation safety check.

## Manage files

Open **Options → Plugins → SendToZeus → Preferences**. File actions apply immediately to the destination shown, even if you later close Preferences with **Cancel**.

- **List Files** shows regular files, with GPX files first. Refresh after changing the destination. The card marker is hidden.
- **Create Folder** creates one folder under an existing parent. Avoid creating internal folders under **My Files**.
- **Delete Selected File…** asks you to verify the device, path and filename. **Delete File** removes that file immediately. Deleting a GPX file does not remove a route already imported into the plotter database.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| No menu command | Reopen the plugin manager and verify the imported version and Enabled checkbox. Right-click a line or point rather than open chart space. |
| Connection fails | Check that both devices are on the trusted local network. Try the plotter’s current IPv4 address if the hostname does not resolve. The server must identify itself as GoFree FTP. |
| Card refused | Check the selected slot, card presence, exact marker path and unchanged file contents. Never mark a chart card to bypass a warning. |
| Upload failed or a file is missing | Refresh the folder. Check available space and write access. Verify any existing file before retrying. Do not write to the same file from two clients. |
| Replacement interrupted | Look for a leftover `.part` file. The plugin attempts to restore the previous contents, but recovery can fail if the connection drops. Verify the file before importing it. |
| GPX too large | Split the route into smaller named routes. The transfer limit is 2 MB. |

FTP traffic, including coordinates, is unencrypted. The greeting and path checks help detect mistakes but cannot prove the identity of the device. Use only a trusted network.
