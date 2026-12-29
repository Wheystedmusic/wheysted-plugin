# Wheysted Plugin

Placeholder JUCE audio plugin (gain knob, gold/black UI) proving the full
build pipeline. The real effect replaces the DSP/UI once the design is set.

- **Formats:** VST3 + AU (Logic) + Standalone — Mac (universal arm64/x86_64)
  and Windows. No VST2: Steinberg ended VST2 licensing in 2018; every
  modern DAW loads VST3/AU.
- **Framework:** JUCE pinned to tag `8.0.10` via CMake FetchContent.
- **CI:** GitHub Actions builds macOS + Windows on every push to `main`
  and uploads the plugin bundles as downloadable artifacts.

## Kurt's setup steps (one time)

### 1. Create the private repo
1. Go to https://github.com/new (signed in as **Wheystedmusic**).
2. Repository name: `wheysted-plugin`
3. Visibility: **Private**.
4. Do **not** add a README/.gitignore/license (this folder already has them).
5. Click **Create repository**.

### 2. Give Muse push access (fine-grained token)
Never paste a password or token into chat. Use Muse's secure entry when
asked, or hand the token over through the secure credential flow only.

1. GitHub → profile photo → **Settings** → **Developer settings** →
   **Personal access tokens** → **Fine-grained tokens** →
   **Generate new token**.
2. Token name: `claude-wheysted-plugin`
3. Expiration: 90 days (renewable).
4. Repository access: **Only select repositories** → `Wheystedmusic/wheysted-plugin`.
5. Permissions → Repository permissions:
   - **Contents: Read and write** (push code)
   - **Actions: Read and write** (trigger/read builds)
   - **Metadata: Read-only** (auto-selected)
6. Generate, copy the token once, and provide it **only** through Muse's
   secure entry prompt — never in chat, email, or a file in this repo.

With that, Muse can push this scaffold, watch the first Actions run,
fix any build failure, and revalidate until both macOS and Windows
artifacts come out green.

### 3. Download a build
GitHub repo → **Actions** tab → latest green run → **Artifacts**:
`wheysted-plugin-macos` / `wheysted-plugin-windows`.

Install:
- **Mac VST3:** `~/Library/Audio/Plug-Ins/VST3/`
- **Mac AU:** `~/Library/Audio/Plug-Ins/Components/`
- **Windows VST3:** `C:\Program Files\Common Files\VST3\`

Unsigned builds trigger Gatekeeper/SmartScreen warnings until Apple
Developer signing + notarization ($99/yr) is set up for release.

## Local build (optional)

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requires CMake 3.22+, Xcode (Mac) or Visual Studio 2022 (Windows).
JUCE downloads automatically at configure time.

## Layout

```
CMakeLists.txt                  JUCE FetchContent + juce_add_plugin
Source/PluginProcessor.{h,cpp}  DSP (placeholder gain)
Source/PluginEditor.{h,cpp}     UI (placeholder gold/black knob)
.github/workflows/build.yml     macOS + Windows CI, artifact upload
```
