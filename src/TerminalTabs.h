#pragma once

#include "ShellStart.h"

#include <QAbstractListModel>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>
#include <vector>

namespace konsoll
{
class TerminalBackend;
class TerminalSession;
} // namespace konsoll

namespace kode::plugins::terminal
{

// A folder's terminals, the Terminal page's tabs (Terminals.at()): each a
// Konsoll session, running while Kode does — the page is made while shown,
// the sessions outlive it. A shell that exits takes its tab with it.
class TerminalTabs : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Terminals.at() gives them.")
    Q_PROPERTY(qint32 count READ count NOTIFY countChanged)
    // The tab shown; -1: none.
    Q_PROPERTY(qint32 current READ current WRITE setCurrent NOTIFY currentChanged)
    // A command asked for the terminal's focus; the page takes it (takeFocus()) once it shows.
    Q_PROPERTY(bool focusAsked READ focusAsked NOTIFY focusAskedChanged)
    // Why the last terminal did not start; empty: it did.
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
public:
    enum Role : quint16 {
        BackendRole = Qt::UserRole + 1,
        TitleRole,
    };

    explicit TerminalTabs(QUrl folder, QObject *parent = nullptr);
    ~TerminalTabs() override;
    TerminalTabs(const TerminalTabs &) = delete;
    TerminalTabs &operator=(const TerminalTabs &) = delete;
    TerminalTabs(TerminalTabs &&) = delete;
    TerminalTabs &operator=(TerminalTabs &&) = delete;

    [[nodiscard]] qint32 count() const noexcept { return static_cast<qint32>(m_tabs.size()); }
    [[nodiscard]] qint32 current() const noexcept { return m_current; }
    void setCurrent(qint32 current);
    [[nodiscard]] bool focusAsked() const noexcept { return m_focusAsked; }
    [[nodiscard]] QString error() const { return m_error; }

    // A new terminal in `folder` (empty: the folder's own), shown.
    Q_INVOKABLE void add(const QUrl &folder = {});
    // A new terminal in `target`, a folder, or a file's folder.
    Q_INVOKABLE void openAt(const QUrl &target);
    // A new terminal running `script`, a file of this Mac, by sh (konsoll.run); false: not one.
    Q_INVOKABLE bool run(const QUrl &script);
    // Ends the terminal at `index`: its shell gets SIGHUP.
    Q_INVOKABLE void close(qint32 index);
    Q_INVOKABLE void askFocus();
    // Whether the focus was asked for, which it no longer is.
    Q_INVOKABLE bool takeFocus();

    [[nodiscard]] qint32 rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, qint32 role) const override;
    [[nodiscard]] QHash<qint32, QByteArray> roleNames() const override;

signals:
    void countChanged();
    void currentChanged();
    void focusAskedChanged();
    void errorChanged();

private:
    struct Tab {
        std::unique_ptr<konsoll::TerminalSession> session;
        // Shown until the program sets a title.
        QString name;
    };

    void startTab(const ShellStart &start, const QUrl &where);
    [[nodiscard]] qint32 rowOf(const konsoll::TerminalBackend *backend) const;
    void remove(qint32 row);
    void setError(const QString &error);

    std::vector<Tab> m_tabs;
    QUrl m_folder;
    QString m_error;
    qint32 m_current{-1};
    bool m_focusAsked{false};
};

} // namespace kode::plugins::terminal
