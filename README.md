# Biscotto Clicker

Biscotto Clicker is a Windows x64 autoclicker with a compact Slint interface, independent left and right click controls, and automatic window detection for Minecraft Java Edition and Lunar Client.

## Get started

1. Open the latest successful **Build Windows** run and download **BiscottoClicker-Windows-x64** from **Artifacts**. [GitHub Actions](https://github.com/ImHisako/Biscotto-Clicker/actions/workflows/build.yml)
2. Extract the archive and run `BiscottoClicker.exe`. Keep `slint_cpp.dll` beside the executable.
3. Launch Minecraft Java or Lunar Client, then select **Settings → Target window → Minecraft Java** in Biscotto.
4. Open **Clickers**, select the activation mode and CPS range for each button you want to use, and enable its **On** switch. Return to the game and check that the target indicator shows **In focus**.

## Minecraft Java and Lunar Client compatibility

Biscotto recognizes the game window from its title and Windows window class, with a Java-process fallback. Automatic detection selects the Lunar Client game window and skips the launcher. **Settings → Target window** shows the detected client, window backend, and process ID.

| Minecraft Java versions | Window backend | Windows class |
| --- | --- | --- |
| 1.7.10 and 1.8.9 | LWJGL 2 | `LWJGL` |
| GLFW-era releases, including 1.21.11 | GLFW | `GLFW30` |
| 26.3 | SDL3 | `SDL_app` |

Biscotto automatically uses Windows input for SDL3 targets. Minecraft Java switched to SDL3 in 26.3, which Lunar Client also supports. [Minecraft 26.3 release notes](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-3) · [Lunar Client 26.3 announcement](https://www.lunarclient.com/news/lunar-client-monthly-recap-september-2026)

Automatic selection was verified with Lunar Client 1.8.9 running on Windows. The 1.7.10 and 26.3 detection cases were checked with simulated Win32 game windows.

Use **Custom window** to filter by title or window class and use the displayed process IDs to distinguish instances. Use **Active window** to follow the current foreground app. The clickers run only while the selected target is in the foreground.

## Clicker settings

Each mouse button has its own activation mode, shortcut, CPS range, and timing mode. CPS means clicks per second.

| Timing mode | CPS selection | Button hold |
| --- | --- | --- |
| **No Randomizations** | Fixed at the midpoint of the range | Half of each click cycle |
| **Randomizations** | Samples a whole-number CPS rate across the configured range, including both endpoints, approximately once per second | Half of each click cycle |
| **Extra Randomizations** | Uses the same CPS sampling as **Randomizations** | Varies between 35% and 65% of each cycle |

With **No Randomizations** and **Use average CPS** enabled, the left clicker uses the slider value directly.

Expand **Advanced options** on the **Clickers** page to configure cursor rules, hotbar restrictions, and double-click behavior. Both clickers allow a visible cursor by default. **Only with visible cursor** can restrict the right clicker to menus and other screens with a pointer. Use **Settings → Jitter** to configure horizontal and vertical intensity and the chance per generated click.

## Profiles, recordings, and sound

Keep these files next to `BiscottoClicker.exe` in the extracted folder.

- Use **Profiles** to save settings as `.biscotto` files or load legacy `.toad` profiles. Save a loaded legacy profile to create a `.biscotto` copy.
- Use **Recorder** to capture click timing for playback. Recordings use `.txt` by default and support a custom file extension.
- Use **Sound** to load `.wav` and `.raw` click sounds. Select **Refresh audio files** after adding new files.

## Build from source

Use Visual Studio 2022 with the **Desktop development with C++** workload and Windows SDK, CMake 3.21 or newer, and the Slint 1.19.1 C++ SDK for Windows x64 and MSVC. [Slint 1.19.1 SDK downloads](https://github.com/slint-ui/slint/releases/tag/v1.19.1)

Set `Slint_DIR` to the directory containing `SlintConfig.cmake`, then run these commands from the repository root in PowerShell.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DSlint_DIR=$env:Slint_DIR"
cmake --build build --config Release --parallel
cmake --install build --config Release --prefix dist
```

Run `dist/BiscottoClicker.exe` after installation. GitHub Actions builds Debug and Release for Windows x64 on pushes to `main`, pull requests, and manual runs. The Release job packages the executable and its runtime files. [Build workflow](.github/workflows/build.yml)

## Repository layout

| Directory | Responsibility |
| --- | --- |
| `src/app`, `src/ui`, `ui` | Application lifecycle, dashboard logic, and Slint interface |
| `src/clicker` | Click timing, double-click, Jitter, and recording |
| `src/input`, `src/platform` | Hotkeys, mouse input, and Windows target detection |
| `src/config`, `src/audio` | Profile storage and click sound playback |
| `src/common`, `vendor` | Shared utilities and bundled dependencies |

## License and credits

Biscotto Clicker is based on Toad Clicker by Steve987321 and its contributors. [Toad Clicker source](https://github.com/Steve987321/toadclicker)

Distributed under the GNU General Public License v3.0. [License](LICENSE)
