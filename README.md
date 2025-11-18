# DAA_Convex_Hull

This project provides multiple C implementations of the convex hull algorithm, including SDL2-based visualizations.

## Repository Layout
- `convex_hull.c` – Console-only convex hull implementation.
- `convex_hull_sdl.c` – SDL2 visualization.
- `convex_hull_sdl_animated.c` – SDL2 animated visualization.
- `points.txt` – Sample input data.

---

## Windows Setup (MSYS2 + SDL2)

1. **Install MSYS2**
   - Download the latest installer from <https://www.msys2.org/>.
   - Run the installer and follow the prompts (use the default installation path `C:\msys64`).
   - Launch the new **MSYS2 MSYS** terminal from the Start menu.

2. **Update the base system**
   ```sh
   pacman -Syu
   # When prompted, close the window. Re-open the MSYS2 MSYS terminal and run:
   pacman -Su
   ```

3. **Install the required toolchain and libraries (use the UCRT64 environment)**
   - Open **MSYS2 UCRT64** from the Start menu.
   - Install build tools and SDL2:
     ```sh
     pacman -S \
       mingw-w64-ucrt-x86_64-gcc \
       mingw-w64-ucrt-x86_64-pkg-config \
       mingw-w64-ucrt-x86_64-SDL2
     ```

4. **Add the UCRT64 `bin` directory to Path (optional but convenient)**
   - Example: `C:\msys64\ucrt64\bin`.
   - This allows running `gcc` and the compiled executables directly from PowerShell or Command Prompt.

---

## macOS Setup (Homebrew + SDL2)

1. **Install Homebrew** (skip if already installed)
   ```sh
   /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
   ```

2. **Install the toolchain and SDL2**
   ```sh
   brew update
   brew install gcc sdl2 pkg-config
   ```
   > macOS already ships with `clang`. You can use either `clang` or Homebrew `gcc` for compilation.

3. **Ensure SDL2 headers and libraries are discoverable**
   - Homebrew stores them under `/opt/homebrew` (Apple Silicon) or `/usr/local` (Intel).
   - `pkg-config --libs --cflags sdl2` should print the necessary flags.

---

## Building the Programs

### SDL2 Visualizations

Use the SDL2 build once per target file. Replace the source filename to switch between `convex_hull_sdl.c` and `convex_hull_sdl_animated.c`.

- **Windows (MSYS2 UCRT64 shell)**
  ```sh
  gcc convex_hull_sdl.c -o convex_hull_sdl.exe $(pkg-config --cflags --libs sdl2)
  ```

- **macOS (Terminal)**
  ```sh
  cc convex_hull_sdl.c -o convex_hull_sdl $(pkg-config --cflags --libs sdl2)
  ```

### Console-Only Version

No SDL2 dependency is required for `convex_hull.c`.

- **Windows (MSYS2 UCRT64 shell)**
  ```sh
  gcc convex_hull.c -o convex_hull.exe
  ```

- **macOS (Terminal)**
  ```sh
  cc convex_hull.c -o convex_hull
  ```

---

## Running the Programs

1. Place input points in `points.txt` (each line: `x y`).
2. Run the desired executable from the same directory so the program can read `points.txt`.

- **Windows example**
  ```sh
  ./convex_hull_sdl.exe
  ```

- **macOS example**
  ```sh
  ./convex_hull_sdl
  ```

> The SDL2 visualizations open a window displaying the computed convex hull. Close the window to exit. The console-only version prints results to stdout.

---

## Tips
- If `pkg-config` cannot locate SDL2, ensure the corresponding `bin` directory is on your `PATH` (Windows) or `pkg-config` search path includes Homebrew prefixes (macOS).
- Re-run `pacman -Syu` (Windows) or `brew update && brew upgrade` (macOS) periodically to stay up to date.
