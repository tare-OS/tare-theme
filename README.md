<div align="center">

<img src="media/tare-logo.svg" alt="Tare logo" width="160">

<h1>Tare Theme</h1>

<p>The icons and the mouse pointer of <a href="https://github.com/tare-OS/tare"><b>Tare</b></a>, for GNOME.<br>
Graphite drawings with one colour, in each of GNOME's nine accents.</p>

<a href="https://github.com/tare-OS/tare-theme/releases/latest"><img src="https://img.shields.io/github/v/release/tare-OS/tare-theme?style=flat-square" alt="Latest release"></a>
<a href="https://github.com/tare-OS/tare-theme/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/tare-OS/tare-theme/ci.yml?branch=main&style=flat-square&label=CI" alt="CI status"></a>
<a href="#licence"><img src="https://img.shields.io/badge/License-MIT-blue.svg?style=flat-square" alt="MIT license, except six drawings"></a>

<p>
<a href="#installation"><b>Install</b></a> &nbsp;·&nbsp;
<a href="#what-is-in-it"><b>What is in it</b></a> &nbsp;·&nbsp;
<a href="https://github.com/tare-OS/tare-theme/releases"><b>Releases</b></a> &nbsp;·&nbsp;
<a href="#development"><b>Development</b></a>
</p>

<img src="media/icons.png" alt="27 of the icons in the yellow accent, among them Files, Software, Settings, Terminal, Calendar, a USB drive, the full recycle bin and a PDF" width="808">

</div>

> **Almost all of these are Tare's own drawings, not the apps' logos.** The makers of the apps do not support them. Please report problems with them [here](https://github.com/tare-OS/tare-theme/issues), not to the apps or to GNOME.
>
> Tare Theme was developed with the help of generative AI, the drawings included. See [Use of AI](#use-of-ai).

Tare Theme has icons for LibreOffice and some of GNOME's apps, for kinds of file, for devices and for the system's own signs. Any icon it does not have comes from Adwaita, GNOME's own theme.

## Nine accents

<div align="center">
<img src="media/accents.png" alt="Files, Settings and Tare's mark in blue, teal, green, yellow, orange, red, pink, purple and slate" width="808">
</div>
<br>

There is one icon theme for each accent GNOME offers: `Tare-blue`, `Tare-teal`, `Tare-green`, `Tare-yellow`, `Tare-orange`, `Tare-red`, `Tare-pink`, `Tare-purple` and `Tare-slate`.

GNOME does not colour app icons itself, so something has to change the theme when you change the accent:

- **On Tare**, the theme service does it. Choose an accent in **Settings › Appearance** and the icons follow.
- **On another desktop**, you change the icon theme yourself.

## The pointer

<div align="center">
<img src="media/pointer.png" alt="Twelve shapes of the pointer: arrow, link, text, grab, help, busy, crosshair, not allowed, zoom, colour picker, pencil and resize" width="836">
</div>
<br>

The pointer theme is called `Tare`. It is the same graphite with a light edge, whatever the accent is, so it shows on light and dark windows.

## What is in it

- **Apps:** LibreOffice and 24 others, most of them GNOME's, such as Files, Settings, Terminal, Calendar and Maps.
- **Files:** 90 kinds, from documents and archives to source code, e-books and disk images.
- **Settings:** the categories of settings programs and menus, such as sound, displays, users and accessories.
- **Devices and places:** 26 devices, USB drives, the recycle bin, networks and servers.
- **Small sizes:** files, devices and places are drawn a second time on a 16 by 16 grid, flat and simpler, so they stay clear in a list.
- **Folders:** Adwaita's own drawings, in your accent's colour.
- **Every other app:** a service that shows an installed app the theme has no drawing for with its own icon in the theme's colours. See [the icons of other apps](#the-icons-of-other-apps).
- **Pointer:** 51 shapes, as SVG for GNOME 51 and later and as Xcursor files for X11 programs and older versions of GNOME.

<details>
<summary><b>Every icon and the names it has</b></summary>
<br>

| Icon | Names |
|---|---|
| Files | `org.gnome.Nautilus`, `system-file-manager` |
| Software | `org.gnome.Software` |
| Settings | `org.gnome.Settings` |
| Extension Manager | `com.mattjakeman.ExtensionManager` |
| LibreOffice | `tare-libreoffice`, the name Tare gives LibreOffice's launcher, and LibreOffice's own names for it: `libreoffice-startcenter`, `libreoffice-main` and the Flatpak's `org.libreoffice.LibreOffice` |
| USB drive | `drive-removable-media`, `drive-removable-media-usb`, `media-removable`, `drive-harddisk-usb` |
| Recycle bin, empty and full | `user-trash`, `user-trash-full` |
| 12 GNOME apps | Terminal, Text Editor, Calendar, Weather, Maps, Music, Document Scanner, Sound Recorder, Extensions, Tweaks, Evolution and Boxes, each under its app's own name (`org.gnome.Calendar` and so on) |
| 8 more apps | Rhythmbox, Calls, Notes, To Do, Podcasts, Power Statistics, dconf Editor and Ear Tag. They are Tare's own drawings, not the apps' own logos |
| Yaru's other names | The names that Yaru, Ubuntu's theme, has for apps and kinds of file lead to Tare's drawing of the same thing: `calendar-app`, `terminal-app`, `mail-app`, `text-enriched`, `rar` and so on |
| LibreOffice's six apps | `libreoffice-writer`, `-calc`, `-impress`, `-draw`, `-math` and `-base`, and the names of the Flatpak (`org.libreoffice.LibreOffice.writer` and so on): LibreOffice's own icons with the page in graphite, the app's colour kept on its corner, under LibreOffice's licence and not Tare's (see [Licence](#licence)) |
| GNOME Software's components | `system-component-addon`, `-application`, `-codecs`, `-driver`, `-firmware`, `-input-sources`, `-language`, `-os-updates` and `-runtime` |
| Settings and menu categories | Sound, displays, wallpaper, screen saver, screen lock, colour, accessibility, keyboard shortcuts, online accounts, users, sharing, power, date and time, fonts, language and the rest, under the names older settings programs and menus ask for (`preferences-system-sound`, `applications-accessories` and so on). GNOME's own Settings shows symbolic icons, which are Adwaita's |
| Tare's mark | `start-here`, `distributor-logo` |
| 90 kinds of file | Adwaita's names (`text-x-generic`, `x-office-spreadsheet`, `audio-x-generic` and so on), `application-pdf`, and 63 more under the names of their types: archives, disc images, e-books, torrents, encrypted files and keys, calendars, databases, source code, data files (JSON, YAML, XML), Markdown, style sheets, build files, patches, translations, launchers, e-mails, feeds, subtitles, themes, colour profiles, virtual disks, vector and layered images, game ROMs, Windows programs, Debian, Flatpak, Snap and Android packages, logs, playlists, MIDI, sheet music, audio projects, map data, PostScript, Publisher, formulas, Java archives, web links, 3D printer files and files of an unknown kind. Six audio formats (MP3, FLAC, OGG, WAV, WMA and M4A) and eleven office formats (those of Word, Excel, PowerPoint, Access and Hangul, and six of OpenDocument) each have a drawing with the name of the format on it |
| 26 devices | Adwaita's names (`computer`, `drive-harddisk`, `printer`, `input-mouse`, `phone` and so on), and `computer-laptop`, `drive-harddisk-solidstate`, `audio-speakers`, `network-wired`, `media-floppy` and `multimedia-player` |
| Network and server | `network-workgroup`, `preferences-system-network`, `network-server` |
| Signs | `dialog-error`, `dialog-warning`, `dialog-information`, `dialog-question`, the picture of a user who has none (`avatar-default`) and of an image that is missing (`image-missing`) |
| Pointer | The theme `Tare`: the 35 shapes of Adwaita's pointer under the same names, 16 more that older programs ask for (pencil, colour picker, single arrows, tees, corners), and 99 other names for them, the old X11, Qt and KDE ones included. Each is there as SVG, which GNOME 51 and later draw, and as an Xcursor file, for X11 programs and older versions of GNOME |
| Small sizes | The kinds of file, the devices, the bin, network, server and Tare's mark are drawn a second time on a 16 by 16 grid, flat and simpler. A theme shows those up to 28 pixels |
| Folders | Adwaita's own drawings, in the accent's colour |

</details>
<br>

## The icons of other apps

The theme draws a few apps by hand. Every other app you have installed keeps its own icon, which a small service shows in the theme's colours: the largest part of the icon becomes graphite, one smaller part takes your accent, and the rest becomes greys. An icon of one colour becomes a sign in your accent on a graphite tile.

- **Your apps:** when you log in, and when an app is installed or removed, it writes the icon of each app into your own folder of the theme, `~/.local/share/icons/Tare-ACCENT/scalable/apps`, in all nine accents. A name the theme draws by hand is left to the theme, and so is a picture you put in that folder yourself.
- **Apps you have not installed:** a store shows them with the pictures of its catalogue, which the service does not touch.
- **Without it:** nothing breaks. Apps the theme does not draw show their own icons as they are.

It runs as you, with no rights of its own. `tare-icons --remove` takes away every icon it wrote and nothing else.

The release's archive has its source in `service/`: it is C, and whoever packages the theme compiles it. Tare does. The service's Debian packaging is there too, in `service/debian/`, for the package `tare-icons`. On another desktop it is one more step after the [installation](#installation), and needs Meson, a C compiler and the development files of GLib, librsvg, cairo and zlib:

```bash
meson setup ~/.cache/tare-icons-build ~/.local/share/icons/service \
  --prefix="$HOME/.local" -Dshades="$HOME/.local/share/icons/shades"
meson install -C ~/.cache/tare-icons-build
systemctl --user daemon-reload
systemctl --user enable --now tare-icons-sync.path tare-icons-sync.service
```

To take it away again, run `~/.local/libexec/tare/tare-icons --remove`, turn the two units off with `systemctl --user disable --now`, and delete `~/.local/libexec/tare` and the two `tare-icons-sync` units in `~/.local/lib/systemd/user`.

## Installation

Tare comes with this theme, so there is nothing to install there. On another GNOME desktop:

1. Download `tare-theme-VERSION.tar.gz` from the [latest release](https://github.com/tare-OS/tare-theme/releases/latest).
2. Unpack it, from the folder you saved it in, and make the folder icons:

   ```bash
   mkdir -p ~/.local/share/icons
   tar -xzf tare-theme-*.tar.gz -C ~/.local/share/icons
   ~/.local/share/icons/folders
   ```

3. Turn on the icons, with your accent in place of `yellow`, and the pointer:

   ```bash
   gsettings set org.gnome.desktop.interface icon-theme Tare-yellow
   gsettings set org.gnome.desktop.interface cursor-theme Tare
   ```

The `folders` script is there because the folder icons are not in a release. They are Adwaita's drawings, which are blue whatever the accent is. The script reads them from the Adwaita on your computer and gives each theme a copy in its colour. Run it again after an update of Adwaita.

<details>
<summary><b>X11 programs show another pointer</b></summary>
<br>

They may not look for a pointer in `~/.local/share/icons`. Give them a link, and start them again:

```bash
mkdir -p ~/.icons
ln -s ~/.local/share/icons/Tare ~/.icons/Tare
```

</details>

<details>
<summary><b>Uninstall</b></summary>
<br>

Go back to your desktop's own icons and pointer:

```bash
gsettings reset org.gnome.desktop.interface icon-theme
gsettings reset org.gnome.desktop.interface cursor-theme
```

Then delete what the release put in `~/.local/share/icons`: the folder `Tare`, the nine folders `Tare-blue` to `Tare-yellow`, the folder `service`, and the files `folders` and `shades`. If you made the link for X11 programs, delete `~/.icons/Tare` too.

</details>
<br>

## Reporting problems

Please report a wrong or missing icon in the [issue tracker](https://github.com/tare-OS/tare-theme/issues). Say which app or kind of file it is and which accent you use (`gsettings get org.gnome.desktop.interface icon-theme`). A screenshot helps.

Please don't report a security problem in a public issue. Use GitHub's [private vulnerability reporting](https://github.com/tare-OS/tare-theme/security/advisories/new).

## Development

Everything is done with `make` from the project folder:

| Command | What it does |
| --- | --- |
| `make build` | Make the nine icon themes, the pointer theme and the release's archive in `dist/` |
| `make test` | Build the themes and check them |
| `make check` | Lint the scripts (shellcheck, shfmt) |
| `make help` | List these commands |

The build needs bash, sed and tar, and nothing else. The service is the one part that is compiled: its tests are part of `make test` where Meson, a C compiler, and the development files of GLib, librsvg, cairo and zlib are installed, and are passed over where they are not.

| Path | What it has |
| --- | --- |
| `icons/` | The drawings, each drawn once, in brass |
| `small/` | The small drawings, 16 by 16. Each has the name of a drawing in `icons/` and is its small size, never an icon of its own |
| `src/shades` | For each accent, the three colours that take the place of the brass, and the five that take the place of Adwaita's blues in the folders |
| `src/aliases` | The other names a drawing is installed under: older names of the same app, and the file types that share a drawing |
| `src/pointer` | The script that draws the pointer |
| `service/` | The service that shows other apps' icons in the theme's colours, in C: `recolour.c` sorts an icon into its parts and paints them, `picture.c` reads and writes the pictures, `sync.c` keeps the icons of installed apps, `tests/` checks each, and `debian/` is its Debian packaging, as the package `tare-icons` |
| `pointer/`, `pointer-scalable/` | The pointer as Xcursor files and as SVG, as `src/pointer` drew them |
| `media/` | The pictures on this page. The build does not use them |

<details>
<summary><b>Add or change an icon</b></summary>
<br>

- **Format:** a 128 by 128 SVG in the folder of its kind (`icons/apps`, `icons/categories`, `icons/devices`, `icons/mimetypes`, `icons/places` or `icons/status`), named as the icon it stands for. To make a drawing smaller or move it, use a `<g transform>` and not an `<svg>` inside the `<svg>`: GTK 4 cuts such a drawing off when it has a shadow, which `make test` checks.
- **Colours:** only the brass and greys. The brass is `#e5a50a`, a light `#ffe189` and a dark `#b98006`. It is also the yellow accent, so the yellow theme is the drawings as they are. LibreOffice's six apps are the one exception: the corner of the page keeps the app's colour, which says which app it is.
- **Small size:** an icon that is often shown small, in a list of files for example, should have a 16 by 16 drawing of the same name in `small/`. Only `devices`, `mimetypes` and `places` have small drawings so far; another kind needs its folder added to the theme file in `src/build`.
- **Licence:** make a new drawing. One taken from another project brings that project's licence with it. It then needs a note in the file, an entry in `NOTICE` and the licence's text in `licenses/`, which `make test` checks. Put the note inside the `<svg>`: GTK 3 does not show an icon with a long comment before it.

</details>

<details>
<summary><b>Change the pointer</b></summary>
<br>

Change `src/pointer` and run it. It needs python3-cairo. `pointer/` and `pointer-scalable/` are its output, kept in the repository so that the build needs no drawing library. `make test` says whether the two folders are what the script draws.

</details>

<details>
<summary><b>Versions and releases</b></summary>
<br>

`VERSION` says `dev` here, and nothing is bumped by hand: the release workflow writes the version of the release branch in it before it builds. Each icon theme states its version in its `index.theme`. The pointer theme has no such file, so that apps do not list it as an icon theme.

</details>
<br>

## Use of AI

AI tools are used to develop Tare Theme. They help make its drawings and write its scripts, tests and documentation.

Some projects do not accept work made with AI. So please don't take Tare Theme's drawings or code to GNOME or to the apps as they are.

## Maintainers

Tare Theme is maintained by [@mordilloSan](https://github.com/mordilloSan). GNOME and the makers of the apps are not involved in it.

## Licence

Tare Theme is under the [MIT License](LICENSE), except six drawings. These are LibreOffice's own icons in other colours, and stay under LibreOffice's licence:

| Icon | Licence |
| --- | --- |
| LibreOffice Writer, Calc, Impress, Draw, Math and Base | MPL-2.0 |

[NOTICE](NOTICE) names the six files, where they come from and what was changed, and the text is in [licenses/](licenses/). Each icon theme of a release has `LICENSE`, `NOTICE` and `licenses/` in it.

The folders that `folders` makes on your computer are copies of Adwaita's drawings and stay under Adwaita's licence. LibreOffice is a trademark of The Document Foundation, which Tare is not part of.

<div align="center">
<sub>Released under the <a href="LICENSE">MIT License</a>, except the drawings named in <a href="NOTICE">NOTICE</a></sub>
</div>
