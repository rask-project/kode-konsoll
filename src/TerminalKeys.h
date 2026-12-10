#pragma once

#include <QObject>
#include <QPointer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace kode::plugins::terminal
{

// The keys a terminal takes before Kode's menus (`target`, its view's input
// item): ⌃D, ⌃I, ⌃G, ⌥ and the F-keys reach the shell, ⌘'s stay Kode's
// (takesKey()).
class TerminalKeys : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QObject *target READ target WRITE setTarget NOTIFY targetChanged)
public:
    explicit TerminalKeys(QObject *parent = nullptr);
    ~TerminalKeys() override;
    TerminalKeys(const TerminalKeys &) = delete;
    TerminalKeys &operator=(const TerminalKeys &) = delete;
    TerminalKeys(TerminalKeys &&) = delete;
    TerminalKeys &operator=(TerminalKeys &&) = delete;

    [[nodiscard]] QObject *target() const { return m_target.data(); }
    void setTarget(QObject *target);

signals:
    void targetChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QPointer<QObject> m_target;
};

} // namespace kode::plugins::terminal
