#include "TerminalKeys.h"

#include "ShellStart.h"

#include <QKeyEvent>

namespace kode::plugins::terminal
{

TerminalKeys::TerminalKeys(QObject *parent) : QObject{parent} {}

TerminalKeys::~TerminalKeys()
{
    if (m_target != nullptr) {
        m_target->removeEventFilter(this);
    }
}

void TerminalKeys::setTarget(QObject *target)
{
    if (m_target == target) {
        return;
    }
    if (m_target != nullptr) {
        m_target->removeEventFilter(this);
    }
    m_target = target;
    if (m_target != nullptr) {
        m_target->installEventFilter(this);
    }
    emit targetChanged();
}

bool TerminalKeys::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::ShortcutOverride) {
        return QObject::eventFilter(watched, event);
    }
    const auto *const key{static_cast<const QKeyEvent *>(event)};
    if (!takesKey(key->key(), key->modifiers())) {
        return false;
    }
    // Accepted: the key comes to the view as a key press, the menu's shortcut does not fire.
    event->accept();
    return true;
}

} // namespace kode::plugins::terminal
