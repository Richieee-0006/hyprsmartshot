# Changelog

All notable changes to HyprSmartShot. Versions follow `{full}.{major}.{minor}`.

## [Unreleased]

### Changed
- Faster capture-to-overlay path (1080p, 20 interleaved runs vs. 0.2.1): the overlay is visible after
  ~40 ms instead of ~48 ms and detected boxes are ready after ~75 ms instead of ~95 ms.
  - The CV worker is forked before the screen capture and loads OpenCV while the compositor
    produces the frame; the frame is handed over through a shared memfd (no extra copy in the worker).
  - Text-region detection and the large-scale panel mask run concurrently with the Canny/contour
    pipeline (`HSS_CV_SERIAL=1` forces the old serial order; results are identical).
  - Overlay fonts are loaded on a helper thread during the capture, so the first frame no longer
    pays for Pango/fontconfig start-up.

### Added
- `HSS_TRACE=1` prints a per-phase timeline (capture, worker, detection stages) to stderr;
  `--benchmark-exit` now also reports `benchmark_cv_ready_ms`.

## [0.2.1] - 2026-12-14

### Added
- **Learned box ranking** (`BoxLearner`): an online logistic regression over box type, preset,
  window class, size, position, contrast/edge scores and nesting context. It learns which box
  you want from the box you act on, the nested boxes you skipped, hand-drawn regions and
  explicit `+`/`-` feedback. State is stored in `~/.local/state/hyprsmartshot/box_model.json`.
- Hover now starts on the box the model expects, and boxes you keep rejecting are hidden once
  enough data has been collected.

### Changed
- Copy, Save, Pin and Annotate no longer add silent positive votes to the legacy per-type bias;
  that bias only moves on explicit `+`/`-`.
- Packaging (`PKGBUILD`, `PKGBUILD-git`, `.SRCINFO`) and `CMakeLists.txt` bumped to 0.2.1.

### Fixed
- Offline CI: the live provider model list is mocked in `test_config`; `requests` added to the
  reference test requirements.

## [0.2.0] - 2026-11-26

### Changed
- **Standalone C++23 Wayland rewrite** with a low-RAM hybrid daemon. Capture goes straight
  through `ext-image-copy-capture`; OpenCV/libcurl workers live in a separate library that is
  unloaded when idle. The previous QML shell is kept on the `legacy/qml` branch.

### Added
- Visible layer-shell popouts are included in detection, with a guard against floating-window
  bleed.
- Free and local AI vision providers with cached, searchable model discovery; API keys are
  auto-loaded from `~/.config/hyprsmartshot/api_keys.env`.
- Dedicated `hyprsmartshot-pin` binary for pin-to-screen, calibration presets, app
  auto-detection, paragraph and multi-column panel detection, modular JSON config with Pywal
  theme sync and OCR language selection.
- Arch Linux packaging (`PKGBUILD`, desktop entry).

### Fixed
- Annotate quoting, action hanging, named workspaces, 1px fractional-scaling drift and
  multi-monitor coordinate normalisation.

## [0.0.1] - 2026-10-25

Initial release.
