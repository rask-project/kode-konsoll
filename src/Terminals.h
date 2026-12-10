#pragma once

#include <QObject>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <map>
#include <memory>

namespace kode::plugins::terminal
{

class TerminalTabs;

// Every folder's terminals, for the windows on it (the page, the commands).
class Terminals : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit Terminals(QObject *parent = nullptr);
    ~Terminals() override;
    Terminals(const Terminals &) = delete;
    Terminals &operator=(const Terminals &) = delete;
    Terminals(Terminals &&) = delete;
    Terminals &operator=(Terminals &&) = delete;

    // `folder`'s (empty: a window without one: the home folder), made on first use.
    [[nodiscard]] Q_INVOKABLE kode::plugins::terminal::TerminalTabs *at(const QUrl &folder);

private:
    std::map<QString, std::unique_ptr<TerminalTabs>> m_tabs;
};

} // namespace kode::plugins::terminal
