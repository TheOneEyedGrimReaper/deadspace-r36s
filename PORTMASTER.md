# Porting Dead Space Vita Loader to Linux Handhelds via PortMaster

This document captures the concrete steps and decisions needed to adapt the Vita-centric loader to Linux-based handhelds (e.g., Anbernic, Steam Deck) distributed through PortMaster.

> **Scope:** This is an engineering plan and checklist. The existing codebase is deeply tied to Vita SDK APIs and cannot run on Linux without significant refactors. Follow the items below to incrementally reach a working PortMaster build while preserving the Vita path.

## 1) Toolchain and build output
- Add a new CMake preset/option (e.g., `-DPORTMASTER_LINUX=ON`) that bypasses `vita.toolchain.cmake` and uses the host compiler.
- When `PORTMASTER_LINUX` is enabled:
  - Skip Vita-specific targets (`vita_create_self`, `vita_create_vpk`, Vita SDK stubs).
  - Link against SDL2, EGL + OpenGL ES (or desktop GL if targeting x86 handhelds), pthreads, and `dl`.
  - Produce a flat executable plus `data/` folder rather than a VPK. Target layout (example):

    ```
    ports/deadspace/
      deadspace.sh           # launcher (see section 8)
      deadspace              # loader binary
      assets/                # user-supplied game files
      lib/                   # bundled GLES/EGL/SDL2 if needed
      metadata.json          # PortMaster manifest
    ```
- Keep Vita builds as default to avoid regressions.
- A starter SDL2 scaffold (`portmaster_loader`) is available via `-DPORTMASTER_LINUX=ON` to validate assets and exercise window/input setup while gameplay glue is implemented.
  - Current scaffold: SHA1 check, SDL window + GL context, controller attach/detach logging, and a stubbed `pm_game_load()` entrypoint for the future ARMv6 loader.

## 2) Filesystem layout and data validation
- Replace Vita data paths (`ux0:data/deadspace/...`) with a PortMaster-friendly path, such as `${PORT_ROOT}/deadspace/assets/`.
- Preserve the SHA1 guard for the Xperia Play `libEAMGameDeadSpace.so` (expected `0ED42B611415015807F759EC9B5457857143CE39`), but point it to the new path.
- Add launcher logic to create the directory tree if missing and emit actionable error messages when assets are absent.

## 3) Platform abstraction layer
- Introduce a small platform shim (e.g., `platform/platform.h` with `#ifdef PLATFORM_VITA` / `PLATFORM_PORTMASTER`) to hide OS-specific calls.
- Wrap Vita-only includes and functions behind the Vita branch; create Linux implementations using POSIX/SDL2.
- Areas to cover:
  - Power/clock setup (no-op on Linux; remove `scePower*`).
  - Threading/timing (`sceKernel*` → pthreads/`clock_gettime`/`nanosleep`).
  - File IO paths and dialog/error reporting.

## 4) Input reimplementation (Vita → SDL2)
- Replace `sceCtrl*`, `sceTouch*`, and `sceMotion*` usage in `loader/reimpl/controls.c` with SDL2 GameController/Joystick + touch/mouse handling.
- Map SDL buttons/axes to the existing Android keycodes and pointer events the game expects (`kIdRawPointer*`, `AKEYCODE_*`).
- Implement configurable deadzones and sensitivity suitable for small analog sticks on handhelds.
- Provide accelerometer fallbacks: either use device IMU (SDL Sensor API) or expose a keybinding for Zero-G jump/fire-mode switching.
- Suggested default bindings (can be overridden by a simple config file):

  | SDL control | Android key / action |
  | --- | --- |
  | Left stick | Move (pointer emulation not needed) |
  | Right stick | Camera (map to drag pointer deltas) |
  | A / Cross | `AKEYCODE_DPAD_CENTER` (interact) |
  | B / Circle | `AKEYCODE_BACK` |
  | X / Square | `AKEYCODE_BUTTON_X` (reload) |
  | Y / Triangle | `AKEYCODE_BUTTON_Y` (stasis/quick turn) |
  | LB / RB | `AKEYCODE_BUTTON_L1` / `AKEYCODE_BUTTON_R1` (aim/fire) |
  | D-Pad | `AKEYCODE_DPAD_*` (weapon swap, locator) |
  | Start/Select | `AKEYCODE_BUTTON_START` / `AKEYCODE_BUTTON_SELECT` |

## 5) Graphics context
- Vita builds rely on VitaGL/PVR stubs. For PortMaster:
  - Create an EGL or SDL_GL context and load GL ES 2.0/3.0 entry points required by the game.
  - Ensure `resolve_imports` supplies GL symbols via `dlsym` or direct linkage instead of Vita stubs.
  - Verify viewport and swapchain behavior matches the game’s expectations (use `glViewport`/`SDL_GL_SwapWindow`).
  - Current scaffold: SDL window/renderer only (no GL). Replace with SDL_GL/EGL and wire symbols into the loader once the ARMv6 `.so` pathway is ready.
  - Progress: scaffold now creates an SDL OpenGL (ES) context and clears the screen; replace with actual GL symbol plumbing next.

## 6) Audio backend
- Rework `loader/android/EAAudioCore.c` to open an SDL2 audio device (or ALSA/Pulse directly) and feed the PCM buffers delivered through `Java_com_ea_EAAudioCore_AndroidEAAudioCore_Init/Release`.
- Mirror Vita buffer sizing (currently 512 frames at 44100 Hz) to minimize behavior differences.

## 7) JNI and Android facade adjustments
- The existing JNI shim (`jni_fake.c` / `jni_specific.h`) assumes Vita paths and helper routines. Audit any Vita-specific helpers and replace with portable equivalents (e.g., C stdlib, POSIX, SDL RWops for asset reads).
- Confirm that content directory queries return the PortMaster asset path and that language/locale queries still produce valid results.

## 8) Packaging for PortMaster
- Provide a launcher script (`deadspace.sh`) that sets `LD_LIBRARY_PATH`, points to the bundled GLES libraries if needed, and starts the loader.
- Ship a `metadata.json`/`config.json` per PortMaster’s spec, marking required data files and legal notices. Example starter manifest fields:

  ```json
  {
    "title": "Dead Space (Vita loader)",
    "version": "0.1.0-portmaster",
    "requires": ["libEAMGameDeadSpace.so", "assets/published/"]
  }
  ```
- Update README with Linux handheld installation instructions emphasizing that users must supply the Xperia Play v1.1.33 assets legally.

## 9) Testing checklist
- Build succeeds with `-DPORTMASTER_LINUX=ON` on a target handheld or devkit.
- Verify asset discovery and SHA1 check with a valid `libEAMGameDeadSpace.so`.
- Validate input mappings: movement, camera, D-Pad weapon swap, Zero-G jump/fire-mode toggle.
- Confirm audio playback and volume stability over extended sessions.
- Check rendering: correct aspect ratio, no GL errors, stable FPS with optional limiter.
- Long-play stability (crash-free for multiple chapters) and save/load integrity.

## 10) Legal reminder
This port must not ship proprietary game binaries or assets. End-users are responsible for providing the Xperia Play v1.1.33 game files they legally own. The loader should refuse to start without them and clearly communicate what is missing.
