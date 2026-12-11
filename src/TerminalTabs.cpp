#include "TerminalTabs.h"

#include "ShellStart.h"

#include <Kode/Sdk/Files.h>
#include <Kode/Sdk/Workspace.h>

#include <TerminalBackend.h>
#include <TerminalSession.h>

#include <QGuiApplication>
#include <QTimer>

#include <algorithm>
#include <iterator>
#include <utility>

namespace kode::plugins::terminal
{

namespace
{

QString nameOf(const QUrl &folder)
{
    if (folder.isEmpty()) {
        return QStringLiteral("~");
    }
    const QString name{folder.adjusted(QUrl::StripTrailingSlash).fileName()};
    return name.isEmpty() ? folder.host() : name;
}

// A path the terminal shows, on `folder`'s machine.
QUrl fileOn(const QUrl &folder, const QString &path)
{
    if (folder.isEmpty() || folder.isLocalFile()) {
        return QUrl::fromLocalFile(path);
    }
    QUrl url{folder};
    url.setPath(path);
    return url;
}

QString hostCommandFor(const QUrl &folder)
{
    const sdk::Workspace *const workspace{sdk::Workspace::shared()};
    if (folder.isEmpty() || folder.isLocalFile() || workspace == nullptr) {
        return {};
    }
    return workspace->shellCommand(folder);
}

} // namespace

TerminalTabs::TerminalTabs(QUrl folder, QObject *parent) : QAbstractListModel{parent}, m_folder{std::move(folder)} {}

TerminalTabs::~TerminalTabs() = default;

void TerminalTabs::setCurrent(qint32 current)
{
    const qint32 bounded{m_tabs.empty() ? -1 : std::clamp(current, 0, count() - 1)};
    if (m_current == bounded) {
        return;
    }
    m_current = bounded;
    emit currentChanged();
}

void TerminalTabs::add(const QUrl &folder)
{
    const QUrl where{folder.isEmpty() ? m_folder : folder};
    const std::optional<ShellStart> start{shellStartFor(where, hostCommandFor(where))};
    if (!start) {
        setError(tr("Kode is not connected to %1.").arg(where.host()));
        return;
    }
    startTab(*start, where);
}

bool TerminalTabs::run(const QUrl &script)
{
    if (!script.isLocalFile()) {
        return false;
    }
    startTab(scriptStart(script.toLocalFile()), m_folder);
    return true;
}

void TerminalTabs::startTab(const ShellStart &start, const QUrl &where)
{
    setError({});
    auto session{std::make_unique<konsoll::TerminalSession>()};
    session->setWorkingDirectory(start.directory);
    session->setCommand(start.command);
    konsoll::TerminalBackend *const backend{session->backend()};
    // A ⌘clicked file opens in Kode (line and column 1-based, 0: none).
    backend->setFileLinksHandled(true);
    connect(
        backend,
        &konsoll::TerminalBackend::fileLinkActivated,
        this,
        [where](const QString &path, int line, int column) {
            if (sdk::Workspace *const workspace{sdk::Workspace::shared()}; workspace != nullptr) {
                workspace->open(fileOn(where, path), line - 1, column - 1);
            }
        }
    );
    // A program's notification (OSC 9, 777) while the user is in another app.
    connect(
        backend,
        &konsoll::TerminalBackend::notificationRequested,
        this,
        [](const QString &title, const QString &body) {
            sdk::Workspace *const workspace{sdk::Workspace::shared()};
            if (workspace != nullptr && QGuiApplication::applicationState() != Qt::ApplicationActive) {
                workspace->notify(title.isEmpty() ? tr("Terminal") : title, body, QStringLiteral("konsoll"));
            }
        }
    );
    connect(backend, &konsoll::TerminalBackend::displayTitleChanged, this, [this, backend]() {
        if (const qint32 row{rowOf(backend)}; row >= 0) {
            emit dataChanged(index(row), index(row), {TitleRole});
        }
    });
    // Not from its own signal: the session would be destroyed in it.
    const auto ended{[this, backend]() { QTimer::singleShot(0, this, [this, backend]() { remove(rowOf(backend)); }); }};
    connect(session.get(), &konsoll::TerminalSession::finished, this, ended);
    connect(session.get(), &konsoll::TerminalSession::failed, this, [this, ended](const QString &error) {
        setError(error);
        ended();
    });

    const qint32 row{count()};
    beginInsertRows({}, row, row);
    m_tabs.emplace_back(Tab{.session = std::move(session), .name = nameOf(where)});
    endInsertRows();
    emit countChanged();
    m_tabs.back().session->componentComplete();
    setCurrent(row);
}

void TerminalTabs::openAt(const QUrl &target)
{
    sdk::Files::stat(target, this, [this, target](std::expected<sdk::FileEntry, QString> entry) {
        const bool folder{entry.has_value() && entry->folder()};
        add(folder ? target : target.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash));
        askFocus();
    });
}

void TerminalTabs::close(qint32 index)
{
    remove(index);
}

void TerminalTabs::askFocus()
{
    if (m_focusAsked) {
        return;
    }
    m_focusAsked = true;
    emit focusAskedChanged();
}

bool TerminalTabs::takeFocus()
{
    if (!m_focusAsked) {
        return false;
    }
    m_focusAsked = false;
    emit focusAskedChanged();
    return true;
}

qint32 TerminalTabs::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant TerminalTabs::data(const QModelIndex &index, qint32 role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Tab &tab{*std::next(m_tabs.begin(), index.row())};
    konsoll::TerminalBackend *const backend{tab.session->backend()};
    switch (role) {
    case BackendRole:
        return QVariant::fromValue(static_cast<QObject *>(backend));
    case TitleRole: {
        const QString title{backend->displayTitle()};
        return title.isEmpty() ? tab.name : title;
    }
    default:
        return {};
    }
}

QHash<qint32, QByteArray> TerminalTabs::roleNames() const
{
    return {{BackendRole, "backend"}, {TitleRole, "title"}};
}

qint32 TerminalTabs::rowOf(const konsoll::TerminalBackend *backend) const
{
    const auto found{std::ranges::find_if(m_tabs, [backend](const Tab &tab) {
        return tab.session->backend() == backend;
    })};
    return found == m_tabs.end() ? -1 : static_cast<qint32>(found - m_tabs.begin());
}

void TerminalTabs::remove(qint32 row)
{
    if (row < 0 || row >= count()) {
        return;
    }
    beginRemoveRows({}, row, row);
    // Its session closes the PTY on its own thread, without blocking.
    m_tabs.erase(m_tabs.begin() + row);
    endRemoveRows();
    emit countChanged();
    // The one before it shown when it was shown, or was before it.
    if (m_tabs.empty()) {
        m_current = -1;
    } else if (row < m_current || m_current >= count()) {
        m_current = std::max(m_current - 1, 0);
    }
    emit currentChanged();
}

void TerminalTabs::setError(const QString &error)
{
    if (m_error == error) {
        return;
    }
    m_error = error;
    emit errorChanged();
}

} // namespace kode::plugins::terminal
