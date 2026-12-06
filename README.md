# Biscotto Clicker

Biscotto Clicker is a Windows autoclicker with configurable left and right clicks, hotkeys, click sounds, and click recording and playback. It is based on [Toad Clicker by Steve987321 and contributors](https://github.com/Steve987321/toadclicker).

## Download

Open the latest successful run of [Build Windows](https://github.com/ImHisako/Biscotto-Clicker/actions/workflows/build.yml). Under **Artifacts**, download **BiscottoClicker-Windows-x64**, extract it, and run `BiscottoClicker.exe`.

The workflow builds Debug and Release for Windows x64 on pushes to `main`, pull requests, and manual runs. The downloadable artifact contains the Release executable and the license.

## Build locally

Install Visual Studio 2022 with **Desktop development with C++** and a Windows SDK. Open `BiscottoClicker.sln`, select **Release | x64**, then build the solution. From a Visual Studio Developer PowerShell, the equivalent command is:

```powershell
msbuild BiscottoClicker.sln /m /p:Configuration=Release /p:Platform=x64
```

The executable is written to `bin/Release/BiscottoClicker.exe`. To regenerate the Visual Studio files with Premake, run `premake5 vs2022` and open the generated solution in `build/vs2022/`.

## Profiles and recordings

Keep profile files next to the executable. The **configs** tab lists both `.biscotto` and legacy `.toad` profiles. Saving a legacy profile creates a `.biscotto` copy. New profiles use `.biscotto`. Place `.wav` and `.raw` click sounds beside the executable. Recordings use `.txt` by default, with a custom extension available from the recorder tab.

## Click timing and target windows

The left and right clickers each have a timing dropdown. **Randomizations** varies the click interval within the configured CPS range and divides each cycle equally between press and release. **Extra Randomizations** also varies how much of each cycle the button stays down. Profiles save both choices independently.

Under **Misc**, choose **Minecraft** to detect the focused Minecraft Java window or choose **Custom Window** to pick an instance by title. The picker also shows the window class and process ID. Minecraft 1.7.10 uses LWJGL 2, intermediate releases use GLFW, and [Minecraft Java 26.3 uses SDL3](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-3). The clickers run only while the selected window is in the foreground. SDL3 targets automatically use Windows input.

## Source layout

| Folder | Responsibility |
|---|---|
| `src/app` | Windows entry point, application lifecycle, and startup |
| `src/ui` | ImGui window, theme, and individual tabs |
| `src/clicker` | Left and right clicks, double clicks, jitter, and recording |
| `src/config` | Profile discovery, validation, and JSON persistence |
| `src/input` | Hotkeys, mouse hook, and Minecraft hotbar keys |
| `src/audio` | Click sound playback and audio devices |
| `src/platform` | Windows enumeration and target window selection |
| `src/common` | Logging, timing, and shared utilities |
| `vendor` | Bundled Dear ImGui and nlohmann/json |

Licensed under the [GNU General Public License v3.0](LICENSE).
