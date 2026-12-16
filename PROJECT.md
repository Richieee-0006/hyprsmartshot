# Project: HyprSmartShot

Native C++23 Wayland/Hyprland screenshot tool with OpenCV box detection and a per-user learned box ranking. Current release: see `CHANGELOG.md` (scheme `{full}.{major}.{minor}`, tags `vX.Y.Z`). The old Quickshell/QML + Python implementation is kept on branch `legacy/qml`.

## Architecture
- **Core binary (`hyprsmartshot`, also `hyprsmartshot-pin`)**: single-threaded Wayland client (`wayland-client`, `wlr-layer-shell`, `ext-image-copy-capture-v1` with `wlr-screencopy` fallback, `ext-data-control-v1`, `xdg-shell`, `viewporter`, `fractional-scale-v1`, `cursor-shape-v1`, Cairo + Pango, `xkbcommon`, libpng/libjpeg). No GPU context, no Qt/QML, no GTK.
- **Daemon (`src/ipc/daemon.cpp`)**: optional `hyprsmartshot daemon` on `$XDG_RUNTIME_DIR/hyprsmartshot.sock` (`0600` + `SO_PEERCRED`), `inotify` config reload. Without a daemon the binary runs standalone.
- **Vision plugin (`libhss_vision.so`)**: OpenCV + libcurl loaded with `dlopen` only in a short-lived forked worker (`src/vision/vision_bridge.cpp`). The worker is forked before the screen capture and receives the frame through a memfd, so detection overlaps with capture and font warm-up. Detection stages (`src/vision/detect_ui.cpp`): text regions and the panel mask run concurrently (`HSS_CV_SERIAL=1` forces the serial path; results are identical).
- **Learned ranking (`src/vision/learner.*`, `src/overlay/selector.*`)**: online logistic regression (AdaGrad) over 512 hashed features; model in `~/.local/state/hyprsmartshot/box_model.json`. Trained from the chosen box (+), skipped nested boxes (weak −), hand-drawn regions and explicit `+`/`−`. Trust ramps over ~30 samples; once trust ≥ 0.5, boxes with p < 0.10 are hidden. `rating.cpp` keeps the coarse type/preset/size bias that the learner refines.
- **Settings GUI (`hyprsmartshot-settings`)**: separate GTK4 binary started on demand.
- **Packaging**: `packaging/arch/PKGBUILD` (+ `.SRCINFO`, `.desktop`), `packaging/systemd/hyprsmartshot.service`; `.github/workflows/release.yml` builds the tarball and the Arch package after a tag.

## Diagnostics
- `HSS_TRACE=1`: millisecond timeline of capture, CV worker and first render on stderr.
- `hyprsmartshot universal --standalone --benchmark-exit`: prints `benchmark_first_commit_ms` and `benchmark_cv_ready_ms`.
- Reference timings (1080p, same machine, median of 20 interleaved runs): overlay visible 47.6 → 39.6 ms, boxes ready 94.8 → 75.0 ms.

## Interface Contracts
- CV worker input: `FrameHeader{width,height,stride,bytes}` on a socketpair, pixels in a memfd (BGRA); result is JSON on the pipe. Worker exits after one job; `VisionJob::cancel()` closes the fds and kills it.
- `hss_vision_detect_cv(bgra, width, height, stride, clients, cfg, opts)` is the only plugin entry point; the frame is borrowed, not copied.
- Hyprland IPC is read over the UNIX socket (`src/core/hyprland_ipc.cpp`); client rectangles are filtered by the active workspace and offset/scaled by the monitor geometry before they reach the detector.
- Pin window: `hyprsmartshot pin <image>`; Wayland `app_id = hyprsmartshot-pin`; exit code 0 on Esc / `q` / click.

## Code Layout
- `src/core/`: config, i18n, Hyprland IPC, image ops, actions (copy, save, annotate, OCR, pin).
- `src/overlay/`: layer-shell overlay, renderer, selector.
- `src/vision/`: CV detector, bridge to the worker, learner, rating, AI client.
- `src/ipc/`, `src/settings/`, `src/wayland/`: daemon, settings GUI, protocol glue.
- `tests/cpp/test_main.cpp`: 11 native test suites (`hyprsmartshot_tests`, built with `-DENABLE_TESTS=ON`).
- `config/`, `localization/` (`en.json`, `cs.json`), `packaging/`, `protocols/`, `scripts/`.
- Legacy reference, still tracked until retired: `shell.qml`, `components/`, `vision/*.py`, `bin/`, `tests/*.py`. The CI job `Test Reference Python Detector & i18n` still exercises them.

## Open Items
- Publish on the AUR (registration was closed; tracked in the Caelestia Todo tab).
- Retire the legacy QML/Python files from `main` (kept on `legacy/qml`).
