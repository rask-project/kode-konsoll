#include "ShellStart.h"

namespace kode::plugins::terminal
{

std::optional<ShellStart> shellStartFor(const QUrl &folder, const QString &hostCommand)
{
    if (folder.isEmpty()) {
        return ShellStart{};
    }
    if (folder.isLocalFile()) {
        return ShellStart{.directory = folder.toLocalFile(), .command = {}};
    }
    if (hostCommand.isEmpty()) {
        return std::nullopt;
    }
    return ShellStart{.directory = {}, .command = hostCommand};
}

ShellStart scriptStart(const QString &path)
{
    QString quoted{path};
    quoted.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
    return ShellStart{.directory = {}, .command = QStringLiteral("exec /bin/sh '") + quoted + QLatin1Char('\'')};
}

bool takesKey(qint32 key, Qt::KeyboardModifiers modifiers) noexcept
{
    // On macOS Qt's ControlModifier is ⌘ and MetaModifier the Control key.
    if (modifiers.testFlag(Qt::ControlModifier)) {
        return false;
    }
    if (!modifiers.testFlag(Qt::MetaModifier)) {
        return true;
    }
    return key != Qt::Key_Tab && key != Qt::Key_Backtab && key != Qt::Key_QuoteLeft && key != Qt::Key_AsciiTilde;
}

} // namespace kode::plugins::terminal
