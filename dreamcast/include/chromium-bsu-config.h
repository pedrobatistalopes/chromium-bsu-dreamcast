/* Dreamcast stages 2.2A/B compile configuration, 2026-11-11.
 * No host configure results; unavailable backends must fail visibly.
 */
#ifndef CHROMIUM_BSU_DC_CONFIG_H
#define CHROMIUM_BSU_DC_CONFIG_H
#define PACKAGE "chromium-bsu"
#define PACKAGE_NAME "Chromium B.S.U."
#define PACKAGE_VERSION "0.9.16.1"
#define PACKAGE_STRING "Chromium B.S.U. 0.9.16.1"
#define VERSION "0.9.16.1"
#define PKGDATADIR "/cd/data"
#define USE_SDL 1
#define SDL_MAIN_HANDLED 1
// Maple is polled natively; no duplicate SDL joystick events.
#define CHROMIUM_DREAMCAST 1
#define CHROMIUM_BOOT_DIAGNOSTICS 1
#define IMAGE_DREAMCAST 1
#define TEXT_DREAMCAST 1
#define AUDIO_DREAMCAST 1
/* ENABLE_NLS, CDROM, EXPERIMENTAL and desktop alternative backends stay undefined.
 * Translation support remains pending; no release executable is produced.
 */
#endif
