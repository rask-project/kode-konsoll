#include "Terminals.h"

#include "TerminalTabs.h"

#include <TerminalEnvironment.h>

#include <QQmlEngine>
#include <QtQml/qqmlextensionplugin.h>

// Konsoll.Terminal is a static library in the plugin's: its QML plugin, imported once.
Q_IMPORT_QML_PLUGIN(Konsoll_TerminalPlugin)

namespace kode::plugins::terminal
{

Terminals::Terminals(QObject *parent) : QObject{parent} {}

Terminals::~Terminals() = default;

TerminalTabs *Terminals::at(const QUrl &folder)
{
    const QUrl key{folder.adjusted(QUrl::StripTrailingSlash)};
    auto &tabs{m_tabs[key.toString()]};
    if (tabs == nullptr) {
        // Konsoll's once per process: the key tracker, the shell functions, its previews' images on this engine.
        konsoll::prepareTerminalEnvironment(qmlEngine(this));
        tabs = std::make_unique<TerminalTabs>(key);
        QQmlEngine::setObjectOwnership(tabs.get(), QQmlEngine::CppOwnership);
    }
    return tabs.get();
}

} // namespace kode::plugins::terminal
