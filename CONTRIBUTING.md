# Contributing to HyprSmartShot

Thank you for your interest in contributing to **HyprSmartShot**! We welcome bug reports, feature requests, translation contributions, and code improvements.

---

## Development Setup

1. **Clone the repository**:
   ```bash
   git clone git@github.com:Richieee-0006/hyprsmartshot.git
   cd hyprsmartshot
   ```

2. **Build with the tests enabled** (dependencies: see `packaging/arch/PKGBUILD`):
   ```bash
   cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DENABLE_TESTS=ON
   cmake --build build -j"$(nproc)"
   ```

3. **Run the test suite**:
   ```bash
   # Native C++ suites (detector, learner, selector, config, ...):
   ctest --test-dir build --output-on-failure

   # Localization and packaging checks (Python standard library only):
   python3 -m unittest discover -s tests
   ```

---

## Adding a New Language (Localization)

HyprSmartShot provides a dedicated helper script to generate and validate translation templates:

1. **Generate a translation template**:
   ```bash
   # Pre-populate with English reference text:
   scripts/localization_template.py <lang_code>

   # Or generate with blank values:
   scripts/localization_template.py <lang_code> --empty
   ```
   *(e.g., `scripts/localization_template.py de`, `scripts/localization_template.py ja`)*

2. **Translate the values**:
   Edit `localization/<lang_code>.json`. Keep all keys and format placeholders (such as `{path}`) intact.

3. **Verify your translation**:
   ```bash
   # Validate key parity and syntax:
   scripts/localization_template.py --check <lang_code>

   # Or run the full test suite:
   python3 -m unittest discover -s tests
   ```

4. **Submit a Pull Request**!

---

## Git & Commit Guidelines

- **Branching**: Create a dedicated feature branch for your changes:
  ```bash
  git checkout -b feature/your-feature-name
  # or
  git checkout -b fix/issue-description
  ```

- **Commit Messages**: Keep commit messages concise, clear, and conventional:
  - `feat: add german translation`
  - `fix: prevent magnifier clipping on screen edge`
  - `docs: update installation instructions`

---

## Pull Request Process

1. Ensure all tests pass (`ctest --test-dir build` and `python3 -m unittest discover -s tests`).
2. Fill out the PR template checklist completely.
3. Keep pull requests focused on a single topic or feature.
