#pragma once

#include <QString>
#include <QUrl>
#include <Qt>

#include <optional>

namespace kode::plugins::terminal
{

// Where a terminal's shell starts and what it runs: in a folder of this Mac,
// the login shell there; in a host's (ssh://), the command Kode gives for it
// (Workspace.shellCommand(): ssh through its connection), run by the login
// shell here.
struct ShellStart {
    // Empty: the home folder.
    QString directory;
    // Empty: the login shell.
    QString command;
};

// For `folder` (empty: the home folder); `hostCommand`, Kode's for a host's
// folder. None when a host's folder has no command (a host Kode does not know).
[[nodiscard]] std::optional<ShellStart> shellStartFor(const QUrl &folder, const QString &hostCommand);

// A script of this Mac run by sh (konsoll.run: the Agents' sign-in), from the home folder.
[[nodiscard]] ShellStart scriptStart(const QString &path);

// Whether the terminal takes a key Kode's menus have a shortcut for (Qt's
// ShortcutOverride): every key but ⌘'s, which stay the app's (⌘C, ⌘K, ⌘W…),
// so ⌃D, ⌃I, ⌃G, ⌥ and F-keys reach the shell; ⌃Tab (Kode's switcher) and
// ⌃` (Show Terminal) stay Kode's.
[[nodiscard]] bool takesKey(qint32 key, Qt::KeyboardModifiers modifiers) noexcept;

} // namespace kode::plugins::terminal
