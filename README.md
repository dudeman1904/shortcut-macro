# Tilde Macro

A [Geode](https://geode-sdk.org) mod for Geometry Dash **2.2081** that plays a `.gdr2` macro when you press **~**.

## Usage

1. Install the mod (see below).
2. In GD, open **Geode → Tilde Macro → Settings** and choose your `.gdr2` file under **Macro file**. It loads immediately, with no prompt.
3. Enter a level and press **~**. The level restarts and the macro plays.
4. Press **~** again to stop.

If no valid macro is loaded, `~` is passed through as a normal key press. Load errors are written to the Geode log.

## Installing

Download the `.geode` file from the [Releases](../../releases) page (or from the Actions build artifacts) and drop it into your Geode `mods` folder.

## Building

Requirements: [Geode SDK and CLI](https://docs.geode-sdk.org/getting-started/geode-cli) and a C++ toolchain (Visual Studio on Windows, Xcode on macOS).

```sh
geode build
```

GitHub Actions builds Windows and macOS on every push (see `.github/workflows/build.yml`).

## Releasing

Fully automatic. Every push to `main` builds Windows and macOS and publishes a GitHub release with the `.geode` file attached.

The version is `<major>.<minor>` from `mod.json` plus the workflow run number as the patch (for example `v1.0.7`). To start a new minor or major version, change it in `mod.json` (e.g. `v1.1.0`); the patch number keeps counting up on its own.

## Notes

- Playback is frame-based. If a macro desyncs, set the game's TPS to the macro's recorded framerate (e.g. 240).
- **Status:** this has not been compiled or tested yet. The `gdr` calls and hook signatures are the likeliest places for small fixes, so please open an issue or PR if the build fails.
- For practice and fun only. Don't submit botted runs to leaderboards.

## License

MIT. See [LICENSE](LICENSE).
