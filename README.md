# duskswitch

[Español](README.es.md)

Switches Windows 10/11 between light and dark mode. A single native executable written in C with plain
Win32, about 110 KB, with no installer and no dependencies. It lives in the notification area.

- Switch by hand from the tray icon or with `duskswitch.exe /toggle`.
- Fixed schedule, for example light at 07:00 and dark at 19:00.
- Sunrise and sunset, computed locally with the NOAA algorithm from a built-in catalog of about 330 cities
  or from coordinates typed by hand. Nothing is sent over the network. City and country names follow the
  interface language, and search finds a city by its name in any of the supported languages, ignoring case
  and accents.
- The tray icon shows the current theme, and its tooltip the time of the next scheduled change.
- Interface in English, Spanish, Portuguese, French, German and Italian, following the Windows display
  language.

## Usage

Run `duskswitch.exe`, pick a mode and press "Save and apply". Closing the window keeps it running in the
tray; right-click the tray icon and choose "Exit" to quit. The "?" button and "About" in the tray menu
summarize what follows.

Automatic switching only works while duskswitch is running, so tick "Start with Windows". This adds
`duskswitch.exe /tray` to `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`; if you move the executable,
start it once from its new place and the entry follows it. Idle, it uses about 2 MB of private memory.

Settings are stored in `duskswitch.ini`, next to the executable, so keep it in a folder you can write to.

You can still switch by hand while automatic switching is on; it acts again at the next sunrise, sunset or
fixed time.

## Building

With [w64devkit](https://github.com/skeeto/w64devkit) (GCC for Windows), either unpacked in
`tools\w64devkit` or on the `PATH`:

```
build.cmd
```

| file | contents |
|---|---|
| `duskswitch.c` | window, tray, schedule and settings |
| `sun.h` | solar elevation, sunrise and sunset |
| `cities.h` | city catalog |
| `lang.h` | interface text in every language |
| `icon.h` | icon drawing, shared by the program and `gen_icon.c` |
| `gen_icon.c` | writes the executable's icon at build time |

There are no images in the repository: the program draws its window and tray icons at the exact size for
the screen, and `gen_icon.c` draws the one Explorer shows.

## License

[MIT](LICENSE)
