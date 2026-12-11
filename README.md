# Konsoll (a terminal, for Kode)

A terminal in [Kode](https://rask-project.github.io/kode/)'s panel:
[Konsoll](https://github.com/rask-project/konsoll)'s own, embedded — its VT
emulator, scrollback, PTY sessions, renderer, links, images and shell
integration (Konsoll's `terminal/` library, `Konsoll.Terminal`). The plan:
Kode's `docs/PLUGINS.md`, section 11 and stage P11.

- **The Terminal page** (the bottom panel; a right click on its button moves
  it to the right one): the window's folder's terminals as tabs — Kode's, as the Agent page's, the title edge to edge, × at the left (the current tab's, others' on hover)
  as macOS's, no title above
  them —,
  + for a new one, × (or the right-click menu's Close Terminal) ends one; a shell that
  exits takes its tab. The last one closed hides the panel; showing the page
  again (its button, ⌃`) starts a new one. The terminals run on while the page is hidden and
  while Kode runs.
- **For other plugins**: `konsoll.run`, a script of this Mac in a new tab
  (Kode's `Workspace.runCommand()`, SDK 1.18): the Agents plugin's sign-in
  opens here instead of Terminal.
- **Where they run**: in the window's folder — on an `ssh://` folder, on its
  host, through Kode's own connection to it (SDK 1.17's
  `Workspace.shellCommand()`: no second sign-in).
- **Commands**: View > Show Terminal (⌃`: the page, a terminal started when
  none is), View > New Terminal (⌃⇧`), and Open in Terminal in the sidebar's
  right-click menu (the entry's folder, or a file's).
- **In Kode**: the editor's font (SDK 1.17's `Workspace.editorFontFamily`,
  `editorFontSize`); ⌘click on a file path opens it in Kode at its line;
  ⌃D, ⌃I, ⌃G, ⌥ and the F-keys go to the shell, not to Kode's menus — ⌘'s
  stay Kode's (⌘C, ⌘V and ⌘A act on the terminal), as do ⌃Tab and ⌃`;
  a program's notification (OSC 9, 777) posted while Kode is in the
  background.
- **Settings** (Settings > Plugins > Konsoll): the cursor (block, underline,
  bar) and whether it blinks.

## Building

Against Kode's plugin SDK (1.17 or later): the
`KodeSdk-<version>-macos-arm64.tar.xz` of a Kode release (`tools/fetch-sdk.sh
<folder>` downloads the newest that fits the manifest's `sdk`, with `gh`), or a
Kode build's `sdk/` folder. Konsoll is a submodule:

```sh
git submodule update --init                       # external/konsoll
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/opt/Qt/6.12.0/macos -DCMAKE_BUILD_TYPE=Debug \
  -DKodeSdk_DIR="$(tools/fetch-sdk.sh build/sdk | tail -n 1)"
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build build --target kodeplugin_konsoll_qmllint
cmake --build build --target package-plugin       # build/kode-plugin-konsoll-<version>-macos-arm64.zip
```

## Running

```sh
/Applications/Kode.app/Contents/MacOS/Kode --plugin-folder "$PWD/build/plugin"
```

## Releasing

Set `version` in `kode-plugin.json`, then tag it (`git tag v0.1.0 && git
push origin v0.1.0`): `.github/workflows/release.yml` builds, tests and
publishes the zip and its SHA-256 on a GitHub Release.

## Layout

- `kode-plugin.json`: the manifest — the Terminal page, the three commands,
  the settings.
- `external/konsoll`: Konsoll (a submodule at a release tag); its
  `terminal/` library is built static and position independent, linked into
  the plugin's library with its QML plugin (`Q_IMPORT_QML_PLUGIN` in
  `src/Terminals.cpp`). Its headers are a system library's here (Konsoll's
  own rules).
- `qml/Service.qml`: the commands. `qml/TerminalPage.qml`: the page — the
  tabs, the terminal shown (`TerminalView`, made for the tab shown only),
  its right-click menu.
- `src/Terminals`: every folder's terminals (QML singleton).
  `src/TerminalTabs`: a folder's, each a `konsoll::TerminalSession` (owned),
  ⌘clicked files and notifications sent to Kode. `src/TerminalKeys`: the
  keys the terminal takes before Kode's menus (Qt's ShortcutOverride).
  `src/ShellStart`: where a terminal starts and which keys it takes, as pure
  functions the tests reach.
- `tests/`: `tst_shellstart` (the pure functions), `tst_tabs` (the tabs over
  real shells), `tst_page` (the page loaded as Kode loads it, from
  `build/plugin`, over a stand-in host).
- `.github/workflows/`: `ci.yml` and `release.yml`, as the template's.
