# Tare theme

The icons of [Tare](https://github.com/tare-OS/tare), a GNOME desktop on Debian: graphite drawings with one colour, in a version for each of GNOME's accent colours. GNOME does not colour an app's icon itself, so the icons follow the accent only where something changes the theme with it: Tare's theme service does, and on another desktop you change it yourself (see [Install](#install)).

There is one icon theme for each of GNOME's nine accents, `Tare-blue` to `Tare-yellow`. Each has Tare's own drawings and nothing else; every other icon is Adwaita's, GNOME's own theme, which each of them inherits. There is also one pointer theme, `Tare`: the mouse pointer in the same graphite, with a light edge, whatever the accent is.

## What is in it

| Icon | Names |
|---|---|
| Files | `org.gnome.Nautilus`, `system-file-manager` |
| Software | `org.gnome.Software` |
| Settings | `org.gnome.Settings` |
| Extension Manager | `com.mattjakeman.ExtensionManager` |
| LibreOffice | `tare-libreoffice`, the name Tare gives LibreOffice's launcher, and LibreOffice's own names for it: `libreoffice-startcenter`, `libreoffice-main` and the Flatpak's `org.libreoffice.LibreOffice` |
| USB drive | `drive-removable-media`, `drive-removable-media-usb`, `media-removable`, `drive-harddisk-usb` |
| Recycle bin, empty and full | `user-trash`, `user-trash-full` |
| 32 GNOME apps | Terminal, Text Editor, Calculator, Calendar, Clocks, Weather, Maps, Contacts, Image Viewer, Document Viewer, Video Player, Music, Disks, System Monitor, Screenshot, Help, Camera, Connections, Disk Usage Analyzer, Document Scanner, Archive Manager, Fonts, Logs, Passwords and Keys, Sound Recorder, Characters, Extensions, Tour, Tweaks, Evolution, Boxes and Decibels, each under its app's own name (`org.gnome.Calculator` and so on) |
| 35 more apps | A web browser (`web-browser`), Bluetooth, Photos and Shotwell, Rhythmbox, Transmission, GParted, Synaptic, Builder, Sysprof, Calls, Backups, Notes, To Do, Podcasts, Dictionary, Documents, Books, chat, Usage, Power Statistics, dconf Editor, Ear Tag, Bazaar, BudsLink, Wine, the software updater and software sources, six games, and the multimedia and office groups. They are Tare's own drawings, not the apps' own logos |
| LibreOffice's six apps | `libreoffice-writer`, `-calc`, `-impress`, `-draw`, `-math` and `-base`, and the names of the Flatpak (`org.libreoffice.LibreOffice.writer` and so on): LibreOffice's own icons with the page in graphite, the app's colour kept on its corner, under LibreOffice's licence and not Tare's (see [Licence](#licence)) |
| GNOME Web and Parental Controls | `org.gnome.Epiphany`, `org.freedesktop.MalcontentControl`: the apps' own icons in Tare's colours, under the apps' licences and not Tare's (see [Licence](#licence)) |
| GNOME Software's components | `system-component-addon`, `-application`, `-codecs`, `-driver`, `-firmware`, `-input-sources`, `-language`, `-os-updates` and `-runtime` |
| Tare's mark | `start-here`, `distributor-logo` |
| 66 kinds of file | Adwaita's names (`text-x-generic`, `x-office-spreadsheet`, `audio-x-generic` and so on), `application-pdf`, and 39 more under the names of their types: archives, disc images, e-books, torrents, encrypted files and keys, calendars, databases, source code, data files (JSON, YAML, XML), Markdown, style sheets, build files, patches, translations, launchers, e-mails, feeds, subtitles, themes, colour profiles, virtual disks, vector and layered images, game ROMs, Windows programs, Debian, Flatpak, Snap and Android packages, logs, playlists, MIDI, sheet music, audio projects and map data |
| 27 devices | Adwaita's names (`computer`, `drive-harddisk`, `printer`, `input-keyboard`, `phone` and so on), and `computer-laptop`, `drive-harddisk-solidstate`, `audio-speakers`, `network-wired`, `media-floppy` and `multimedia-player` |
| Network and server | `network-workgroup`, `preferences-system-network`, `network-server` |
| Signs | `dialog-error`, `dialog-warning`, `dialog-information`, `dialog-question`, the picture of a user who has none (`avatar-default`) and of an image that is missing (`image-missing`) |
| Pointer | The theme `Tare`: the 35 shapes of Adwaita's pointer under the same names, 16 more that older programs ask for (pencil, colour picker, single arrows, tees, corners), and 99 other names for them, the old X11, Qt and KDE ones included. Each is there as SVG, which GNOME 51 and later draw, and as an Xcursor file, for X11 programs and older versions of GNOME |
| Small sizes | The kinds of file, the devices, the bin, network, server and Tare's mark are drawn a second time on a 16 by 16 grid, flat and simpler. A theme shows those up to 28 pixels |
| Folders | Adwaita's own drawings, in the accent's colour |

The folders are not in this repository or in a release. They are Adwaita's drawings, which are blue whatever the accent is, so the `folders` script of a release reads them from the Adwaita on the computer and gives each theme a copy in its colour.

## Install

Take `tare-theme-VERSION.tar.gz` from a [release](https://github.com/tare-OS/tare-theme/releases) and:

```sh
mkdir -p ~/.local/share/icons
tar -xzf tare-theme-*.tar.gz -C ~/.local/share/icons
~/.local/share/icons/folders
gsettings set org.gnome.desktop.interface icon-theme Tare-yellow
gsettings set org.gnome.desktop.interface cursor-theme Tare
```

Use the theme of your accent in the line of the icon theme. On Tare, the theme service then changes it whenever you choose another accent in **Settings › Appearance**. On another desktop nothing does: set the other one yourself.

X11 programs may not look for a pointer in `~/.local/share/icons`. If they show another one, give them a link, and start them again:

```sh
mkdir -p ~/.icons
ln -s ~/.local/share/icons/Tare ~/.icons/Tare
```

Run `folders` again after an update of Adwaita.

## Build

`make build` makes the nine themes, the pointer theme and the archive in `dist/`. It needs bash, sed and tar, and nothing else.

- `icons/` has the drawings, each drawn once, in brass: `#e5a50a`, a light `#ffe189` and a dark `#b98006`, with greys for the rest. Brass is the yellow accent, so the yellow theme is the drawings as they are.
- `src/shades` has, for each accent, the three colours that take the place of the brass, and the five that take the place of Adwaita's blues in the folders.
- `small/` has the small drawings, 16 by 16, with the same three colours. Each has the name of a drawing in `icons/` and is its small size, never an icon of its own.
- `src/aliases` has the other names a drawing is installed under: older names of the same app, and the names of the file types that share a drawing.
- `pointer/` has the pointer's Xcursor files and `pointer-scalable/` the same shapes as SVG, both as `src/pointer` drew them. They are kept here so that the build needs no drawing library; after a change to `src/pointer`, run it again (it needs python3-cairo) and `make test` says whether the two folders are what it draws.
- `VERSION` has the version, which each icon theme states in its `index.theme` (the pointer has none, so that apps do not list it as an icon theme). It says `dev` here: the release workflow writes the version of the release branch in it before it builds, so nothing is bumped by hand.

A new drawing is a 128 by 128 SVG in the folder of its kind (`icons/apps`, `icons/categories`, `icons/devices`, `icons/mimetypes`, `icons/places`, `icons/status`), named as the icon it stands for, with no colour but those three and greys (LibreOffice's six are the one exception: the corner of the page keeps the app's colour, which says which app it is). Draw it yourself: a drawing taken from another project brings that project's licence with it, and then needs a note in the file (inside the `<svg>`, since GTK 3 does not show an icon with a long comment before it), an entry in `NOTICE` and the licence's text in `licenses/`, which `make test` checks. An icon that is often shown small (in a list of files, say) should have a 16 by 16 drawing of the same name in `small/` too; only `devices`, `mimetypes` and `places` have small drawings so far, and another kind needs its folder added to the theme file in `src/build`. `make test` builds the themes and checks them, and `make check` lints the scripts (shellcheck, shfmt).

## Licence

MIT, see [LICENSE](LICENSE), except eight drawings. The icons of GNOME Web, Parental Controls and LibreOffice's six apps are those apps' own with other colours, and stay under the apps' licences: GPL-3.0-or-later, GPL-2.0-or-later and MPL-2.0. LibreOffice is a trademark of The Document Foundation, which Tare is not part of. [NOTICE](NOTICE) names the eight files, where they come from and what was changed, and the texts are in [licenses/](licenses/). Each theme of a release has `LICENSE`, `NOTICE` and `licenses/` in it.

The folders that `folders` makes on a computer are copies of Adwaita's drawings and stay under Adwaita's licence.
