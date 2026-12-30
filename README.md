# RevivedCharmBar

English · [日本語](README.ja.md) · [Download for Windows x64](https://github.com/valhalla-xz/RevivedCharmBar/releases/latest)

Bring the Windows 8.1 Charms Bar to Windows 11. Move the pointer into a right corner, then along the edge to reveal Search, Share, Start, Devices and Settings. A clock and status panel appears at the lower left.

RevivedCharmBar runs as a standalone C++ desktop app. It uses Win32, Direct2D and DirectWrite. It does not inject code into Explorer, replace system files or require administrator privileges.

<p>
<img src="docs/bar-en.png" height="432" alt="Five charms in a black sidebar">
<img src="docs/settings-en.png" height="432" alt="Purple Settings flyout with six quick actions">
<img src="docs/clock-en.png" width="261" alt="Clock, weekday, date and status icons">
</p>

## Get started

1. Download the x64 ZIP from [Releases](https://github.com/valhalla-xz/RevivedCharmBar/releases/latest), extract it and run **Charms.exe**. The executable is unsigned. No installer or startup task is required.
2. Press **Win+C** or **Ctrl+Alt+C**, or click the blue tray icon. With a mouse, pause at the upper-right corner and move down, or start at the lower-right corner and move up.
3. Use the arrow keys or Tab to navigate, Enter to select, Backspace to go back and Esc to dismiss. Right-click the tray icon and choose **Exit** to quit.

Hover over a charm, select it with the keyboard or open a flyout, and the bar stays visible for **10 seconds** after the pointer leaves. Moving back cancels the countdown. Esc or a click in another window dismisses it immediately. Hints and an unselected bar still close quickly.

## What opens

| Charm | Action |
| --- | --- |
| Search | Windows Search |
| Share | Copy text first, then select **Share copied text** to choose a destination in the Windows share sheet. |
| Start | The Windows Start menu |
| Devices | Project, Cast, printers and Bluetooth |
| Settings | Network, sound, display brightness, Notification Center, the Windows shutdown dialog and typing settings. Control Panel and Change PC settings both open Windows Settings home. |

Settings pages open maximized where supported. Power only opens the chooser. The clock uses 24-hour time, shows adapter link status and omits the battery when unavailable.

## Preferences

Right-click the tray icon. **Language / 言語** offers English, Japanese and the system default. Automatic mode uses Japanese for a Japanese Windows UI and English otherwise. You can also start the app with `--lang=en` or `--lang=ja` after exiting the running copy.

Hot corners, animations and the clock can be switched independently. Changes are stored in `%LOCALAPPDATA%\RevivedCharmBar\settings.ini`. **Restore defaults** resets these preferences. To uninstall, exit and remove the extracted files and, optionally, this preferences folder.

## Compatibility and privacy

- Target and test platform: Windows 11 26H2 x64, build 26300. Meiryo UI is preferred, with Segoe UI as a fallback. The interface approximates Windows 8.1. Touch edge swipes are not implemented.
- If Windows reserves Win+C, the app uses a low-level keyboard hook to detect this shortcut. It does not save keystrokes. The tray menu shows a session-only Win+C counter. If Windows opens Copilot or keyboard settings instead, try Ctrl+Alt+C.
- Sharing reads Unicode text from the clipboard when Windows requests the data. Check what you copied before sharing. Files and arbitrary app selections are not supported.
- Win+C was confirmed on the test PC. English and Japanese render tests, settings navigation, shortcut handling and simulated DPI tests passed. Physical mixed-DPI displays, real Explorer restarts and every shell action have not been verified.

## Build and test

Install Visual Studio with Desktop development with C++, MSVC x64 and a Windows SDK with C++/WinRT. The release was built with Visual Studio 2026 and SDK 10.0.28000.0. Exit the tray app first. From PowerShell in the repository root, run

```powershell
.\build.cmd
(Start-Process .\Charms.exe -ArgumentList '--test --lang=en' -Wait -PassThru).ExitCode
.\Charms.exe --show
```

The test briefly displays panels. A zero exit code means success. Add `--shell` to test tray and shortcut registration or `--capture` to write panel bitmaps in the working directory. Geometry and animation parameters are in [metrics.h](metrics.h).

[MIT License](LICENSE) · Independent project, unaffiliated with Microsoft.
