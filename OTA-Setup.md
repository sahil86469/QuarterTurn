# QuarterTurn • GitHub updates

For the Waveshare ESP32-S3-Touch-LCD-4.3 (original 800 × 480, 16 MB flash, 8 MB OPI PSRAM). Do not install on other models. This is a new sketch folder. Keep your working sketch as a USB recovery copy.

## First installation on Windows

1. Extract the whole ZIP into a private local folder outside Git and cloud sync, for example C:\QuarterTurnOTA. Leave the QuarterTurn subfolder intact. Do not merge files with the old project.
2. Open Setup.html locally in Chrome or Edge. Click Generate keys locally once. Back up the private signing key securely and keep this tab open. No network code runs on this page.
3. Open https://github.com/sahil86469/QuarterTurn/settings/secrets/actions/new in your browser. Set Name to QT_SIGNING_KEY. Copy the key from Setup.html into Secret and click Add secret. Do not put it in a variable, repository file, issue or chat. Only trusted maintainers should have write access. Review any workflow changes before running a release.
4. Back in Setup.html, confirm the key is saved, type your 2.4 GHz Wi-Fi details and download Provision.h. Place it in QuarterTurn next to QuarterTurn.ino. Verify the file name is exactly Provision.h (no .txt or (1)). This file contains recoverable Wi-Fi details and the public key. Keep it private along with any local compiled binaries. Clear the clipboard after saving your secret.
5. In Arduino IDE use Boards Manager to install esp32 by Espressif Systems 3.0.7. In Library Manager use lvgl 8.3.11, ESP32_Display_Panel 1.0.3, ESP32_IO_Expander 1.0.1 and esp-lib-utils 0.1.2. Avoid duplicate library versions. The port files, build_opt.h and supported board configuration are included.
6. Open QuarterTurn/QuarterTurn.ino. Select ESP32S3 Dev Module, 16MB Flash, QIO 80MHz, OPI PSRAM, USB CDC On Boot disabled, Erase All Flash Before Sketch Upload disabled. Choose Huge APP (3MB) as the Arduino build preset only. The included partitions.csv overrides the preset with two 6 MiB OTA slots. Do not remove it. Use a regular USB Upload via the UART socket and its current COM port. Verify alone does not write the partition table.
7. A partition change can overwrite an existing filesystem. Back up local files first. NVS has the usual 0x9000 offset but pairing may need repeating. Use clean stable power. If firmware starts with no time, check Wi-Fi and Serial Monitor at 115200. No public release exists until you publish one.
8. For the first test, on GitHub go to https://github.com/sahil86469/QuarterTurn/actions/workflows/quarterturn.yml then Run workflow, choose main, check Sign and publish, and Run workflow. Wait for both build and release to succeed. This creates a new numbered GitHub Release. A normal source push only compiles and checks the build.
9. On the screen, Home > Updates > Check for updates. Confirm the new build number then tap Install signed update. Leave power connected through the restart. Open Updates again and check the build number changed. If a step fails, note the exact message and Serial Monitor HTTP status. GitHub must be reachable from the device. A brief delay is possible while weather or calendar requests finish.

## Daily use

Home shows the next activity, Sydney forecast and four upcoming priorities from the planner. See all shows up to 64 important/critical items for the current Sydney month. Tap a row to view its date. Clock > Home returns to the dashboard. Calendar > Weather > Clock > Home returns from the other pages. Calendar keeps its original pairing flow.

Use https://sahil86469.github.io/QuarterTurn/ to change events and priorities. No firmware release is required for content changes. For future firmware run the release workflow only after reviewing the code changes, then check and install on the display. No Arduino IDE or PC connection is required for compatible subsequent updates.

## Recovery and maintenance

The release uses P-256 signatures over a model-specific build number, file size and SHA-256 digest. The device checks the manifest with your pinned public key and checks the image digest before activating the new slot. It rejects equal or older build numbers. This application-layer verification is not hardware secure boot or automatic boot rollback. If a valid update will not start, recover via UART using the known-good sketch and original provision file. To change signing keys, provision the replacement public key over USB and replace the GitHub secret. Do not enable erase-all unless you are prepared to restore settings and pairing.

Never upload your USB build or Provision.h to GitHub. A GitHub build artifact alone lacks credentials for a blank display. The workflow builds a clean app-only binary. Keep the same partition layout across OTA releases. Do not change the workflow name/path or reset its build counter without planning version migration.

Port sources from Espressif ESP32_Display_Panel v1.0.3 examples/platformio/lvgl_v8_port (CC0). The supplied ESP panel supported-board configuration is from that release (Apache-2.0), with the original Waveshare S3 4.3 board selected. Upstream: https://github.com/esp-arduino-libs/ESP32_Display_Panel/tree/v1.0.3
