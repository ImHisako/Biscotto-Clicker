# Biscotto Clicker

Biscotto Clicker is a Windows autoclicker with configurable left and right clicks, hotkeys, click sounds, and click recording and playback. It is based on [Toad Clicker by Steve987321 and contributors](https://github.com/Steve987321/toadclicker).

## Download

Open the latest successful run of [Build Windows](https://github.com/ImHisako/Biscotto-Clicker/actions/workflows/build.yml). Under **Artifacts**, download **BiscottoClicker-Windows-x64**, extract it, and run `BiscottoClicker.exe`.

The workflow builds Debug and Release for Windows x64 on pushes to `main`, pull requests, and manual runs. Keep the Slint runtime DLL beside the executable when extracting the artifact.

## Build locally

Install Visual Studio 2022 with **Desktop development with C++**, the Windows SDK, CMake 3.21 or newer, and the [Slint 1.19.1 Windows x64 C++ SDK](https://github.com/slint-ui/slint/releases/tag/v1.19.1). Set `Slint_DIR` to the SDK directory containing `SlintConfig.cmake`.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DSlint_DIR=$env:Slint_DIR"
cmake --build build --config Release
cmake --install build --config Release --prefix dist
```

Run `dist/BiscottoClicker.exe`. You can also open the CMake project directly in Visual Studio.

## Profiles and recordings

Keep profile files next to the executable. The **configs** tab lists both `.biscotto` and legacy `.toad` profiles. Saving a legacy profile creates a `.biscotto` copy. New profiles use `.biscotto`. Place `.wav` and `.raw` click sounds beside the executable. Recordings use `.txt` by default, with a custom extension available from the recorder tab.

## Click timing and target windows

The left and right clickers each have a timing dropdown with an independent choice saved in profiles.

**Advanced options** are open by default on the **Clickers** page. Use the toggle to collapse the cursor rules, hotbar restrictions, and double-click settings.

- **No Randomizations** uses a fixed rate at the midpoint of the CPS range and holds the button down for half of each cycle. With **Use average CPS** enabled, the left clicker uses that slider value directly.
- **Randomizations** samples a whole-number CPS rate within the configured range, including the minimum and maximum. It keeps that rate for about one second and holds the button down for half of each cycle.
- **Extra Randomizations** samples CPS the same way and varies how long the button stays down on each click, between 35% and 65% of the cycle.

In **Settings → Target window**, choose **Minecraft Java** to detect the focused game window, including Lunar Client, or **Custom window** to pick an instance by title. The picker also shows the window class and process ID. The detector recognizes LWJGL 2 (including 1.7.10 and 1.8.9), GLFW, and SDL3 (used by [Minecraft Java 26.3](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-3)). The clickers run only while the selected window is in the foreground. SDL3 targets automatically use Windows input.

## Source layout

| Folder | Responsibility |
|---|---|
| `src/app` | Windows entry point, application lifecycle, and startup |
| `ui` | Slint views, reusable controls, and the dashboard data model |
| `src/ui` | C++ callbacks linking the dashboard to Biscotto services |
| `src/clicker` | Left and right clicks, double clicks, jitter, and recording |
| `src/config` | Profile discovery, validation, and JSON persistence |
| `src/input` | Hotkeys, mouse hook, and Minecraft hotbar keys |
| `src/audio` | Click sound playback and audio devices |
| `src/platform` | Windows enumeration and target window selection |
| `src/common` | Logging, timing, and shared utilities |
| `vendor` | Bundled nlohmann/json |

Licensed under the [GNU General Public License v3.0](LICENSE).
