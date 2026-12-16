# HyprSmartShot

Native C++23 screenshot and annotation tool for Hyprland on Wayland. It uses OpenCV to detect UI panels, windows, inventory grids, item slots and dialogue boxes, and learns from your choices which boxes you actually want.

## Key Features
- **Box detection:** OpenCV finds windows, panels, grids, slots and dialogues in about 60 ms at 1080p. The detector runs in a short-lived worker process, so the main program stays small.
- **Learned ranking:** an on-device model (online logistic regression) learns from the boxes you pick, skip or mark with `+` / `−`, and orders and filters candidates for you. It is stored locally and never leaves your machine.
- **Hierarchical scroll zoom:** step through nested UI levels (slot → row → container → window) with the mouse wheel.
- **Fast overlay:** the frame is captured natively (`ext-image-copy-capture-v1`, `wlr-screencopy` fallback) and the overlay appears in about 40 ms. An optional low-RAM daemon keeps triggers instant.
- **Pinning:** pin any selection as a frameless floating Wayland window.
- **Annotation & OCR:** hands the selection to Satty for editing, or runs Tesseract (`eng+ces`) and copies the text to the clipboard.
- **Settings & themes:** a separate GTK4 settings window opens only on demand; colours follow the Catppuccin or Pywal palette; English and Czech UI.

## Tech Stack
- **Core:** C++23, CMake + Ninja, Wayland (`wlr-layer-shell`, `xdg-shell`, `fractional-scale-v1`), Cairo + Pango
- **Vision:** OpenCV (loaded only in the worker), per-user learned ranking
- **Tools:** `satty`, `tesseract`, `wl-clipboard`, Hyprland
- **Packaging:** Arch Linux `PKGBUILD`, systemd user unit, GitHub Actions release builds
