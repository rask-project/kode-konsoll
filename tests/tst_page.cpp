#include <Kode/Sdk/Host.h>
#include <Kode/Sdk/Plugin.h>
#include <Kode/Sdk/Process.h>

#include <QDir>
#include <QFileInfo>
#include <QKeyEvent>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using namespace kode::sdk;

namespace
{

// A Host for the page alone: files here, the shell's command for a host, nothing else.
class FakeHost : public Host
{
public:
    [[nodiscard]] std::unique_ptr<ProcessRun> startProcess(Process &) override { return {}; }
    void readFile(const QUrl &, const QObject *, BytesRead done) override { done(std::unexpected{QString{}}); }
    void writeFile(const QUrl &, const QByteArray &, const QObject *, Written done) override
    {
        done(std::unexpected{QString{}});
    }
    void stat(const QUrl &url, const QObject *, Stated done) override
    {
        const QFileInfo info{url.toLocalFile()};
        done(FileEntry{
            .name = info.fileName(),
            .size = -1,
            .flags = (info.exists() ? FileEntry::Exists : 0U) | (info.isDir() ? FileEntry::Folder : 0U),
        });
    }
    void list(const QUrl &, const QObject *, Listed done) override { done(std::unexpected{QString{}}); }
    void trash(const QUrl &, const QObject *, Written done) override { done(std::unexpected{QString{}}); }
    void
    diffLines(const QString &, const QString &, const QObject *, std::function<void(QList<LineChange>)> done) override
    {
        done({});
    }
    void setBuildFolder(const QUrl &, const QUrl &) override {}
    [[nodiscard]] QUrl buildFolder(const QUrl &) const override { return {}; }
    [[nodiscard]] QString shellCommand(const QUrl &) const override { return u"exec /bin/sh"_s; }
    [[nodiscard]] QUrl activeFolder() const override { return {}; }
    [[nodiscard]] QVariant setting(const QString &, const QString &) const override { return {}; }
    void setSetting(const QString &, const QString &, const QVariant &) override {}
    [[nodiscard]] QList<quint64> documents() const override { return {}; }
    [[nodiscard]] quint64 activeDocument() const override { return 0; }
    [[nodiscard]] ViewRef *activeView() const override { return nullptr; }
    [[nodiscard]] DocumentState documentState(quint64) const override { return {}; }
    [[nodiscard]] qint64 length(quint64) const override { return 0; }
    [[nodiscard]] qint64 lineCount(quint64) const override { return 0; }
    [[nodiscard]] QString text(quint64, qint64, qint64) const override { return {}; }
    [[nodiscard]] QString line(quint64, qint64) const override { return {}; }
    [[nodiscard]] qint64 lineAt(quint64, qint64) const override { return 0; }
    [[nodiscard]] qint64 lineStart(quint64, qint64) const override { return 0; }
    bool applyEdits(quint64, const QList<Edit> &) override { return false; }
    bool save(quint64) override { return false; }
    void setMarks(quint64, const QList<LineMark> &, QObject *) override {}
    void setLabels(quint64, const QList<LineLabel> &, const QList<LabelRun> &, qint64, QObject *) override {}
    void setBands(quint64, const QList<LineBand> &) override {}
    void setActions(quint64, const QList<LineAction> &) override {}
    [[nodiscard]] bool labelColumn(quint64) const override { return false; }
    void setLabelColumn(quint64, bool) override {}
    void open(const QUrl &file, qint32 line, qint32 column) override
    {
        opened = file.toString() + u':' + QString::number(line) + u':' + QString::number(column);
    }
    QString opened;
    void findFiles(const QUrl &, const QString &, qint32, const QObject *, const std::function<void(QList<QUrl>)> &done)
        override
    {
        done({});
    }
    void compare(const QUrl &, const QString &, const QString &, const QStringList &) override {}
    void openText(const QUrl &, const QString &, const QString &) override {}
    void merge(const QUrl &, const QString &) override {}
    void openFolder(const QUrl &, bool) override {}
    void closeFolder(const QUrl &) override {}
    void followMove(const QUrl &, const QUrl &) override {}
    void watch(const QUrl &) override {}
    void unwatch(const QUrl &) override {}
    void decorateFiles(const QUrl &, const QList<FileDecoration> &) override {}
    void setProblems(const QString &, const QUrl &, const QList<Problem> &) override {}
    void clearProblems(const QString &) override {}
    [[nodiscard]] PluginInfo pluginFor(const QUrl &) const override { return {.id = u"konsoll"_s}; }
    [[nodiscard]] QObject *service(const QString &) const override { return nullptr; }
    void setBadge(const QString &, const QUrl &, const QString &) override {}
    void setContext(const QString &, const QString &) override {}
    void showPage(const QString &) override {}
    void hidePage(const QString &place, const QUrl &folder) override { hidden = place + u' ' + folder.toString(); }
    QString hidden;
    void registerCommand(Command &) override {}
};

QQuickItem *findByType(QQuickItem *root, const char *type)
{
    QList<QQuickItem *> stack{root};
    while (!stack.isEmpty()) {
        QQuickItem *const item{stack.takeLast()};
        if (QString::fromLatin1(item->metaObject()->className()).startsWith(QLatin1StringView{type})) {
            return item;
        }
        stack.append(item->childItems());
    }
    return nullptr;
}

} // namespace

class TestPage : public QObject
{
    Q_OBJECT

private slots:
    void showsAFoldersTerminal();

private:
    FakeHost m_host;
};

void TestPage::showsAFoldersTerminal()
{
    QQmlEngine engine;
    for (const QString &folder : QString::fromUtf8(SDK_QML).split(u':')) {
        engine.addImportPath(folder);
    }
    engine.addImportPath(QString::fromUtf8(PLUGIN_QML));

    // The plugin's library loaded by the engine, Konsoll.Terminal inside it.
    QQmlComponent component{&engine};
    component.loadFromModule("KodePlugins.Konsoll", "TerminalPage");
    // Rask's plugins are Kode's: a released SDK has only their types (a Kode build tree's has them).
    if (component.errorString().contains(u"rask_"_s)) {
        QSKIP("Rask's QML plugins are not in this SDK.");
    }
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    const QTemporaryDir folder;
    QQuickWindow window;
    window.resize(800, 400);
    // Made first, its folder given after, as Kode's panel does (a Binding on the Loader's item).
    std::unique_ptr<QObject> made{component.create()};
    QVERIFY2(made != nullptr, qPrintable(component.errorString()));
    auto *const home{made->property("tabs").value<QObject *>()};
    made->setProperty("folder", QUrl::fromLocalFile(folder.path()));
    auto *const page{qobject_cast<QQuickItem *>(made.get())};
    page->setParentItem(window.contentItem());
    page->setSize(window.size());
    window.show();

    // Shown with none: one starts, in Konsoll's view.
    auto *const tabs{page->property("tabs").value<QObject *>()};
    QVERIFY(tabs != nullptr);
    QVERIFY(tabs != home);
    QTRY_COMPARE(tabs->property("count").toInt(), 1);
    // None in the home folder's list, which the page had before its folder.
    QCOMPARE(home->property("count").toInt(), 0);
    QTRY_VERIFY(findByType(page, "TerminalView") != nullptr);
    QQuickItem *const view{findByType(page, "TerminalView")};
    auto *const input{view->property("inputItem").value<QQuickItem *>()};
    QVERIFY(input != nullptr);
    // Shown: the focus in the terminal, not left where it was.
    QTRY_VERIFY(input->hasActiveFocus());
    QVERIFY(!tabs->property("focusAsked").toBool());

    // ⌃D is the shell's before Kode's menus; ⌘C stays theirs.
    QKeyEvent control{QEvent::ShortcutOverride, Qt::Key_D, Qt::MetaModifier};
    control.ignore();
    QCoreApplication::sendEvent(input, &control);
    QVERIFY(control.isAccepted());
    QKeyEvent command{QEvent::ShortcutOverride, Qt::Key_K, Qt::ControlModifier};
    command.ignore();
    QCoreApplication::sendEvent(input, &command);
    QVERIFY(!command.isAccepted());

    // A second terminal, then the first closed.
    QVERIFY(QMetaObject::invokeMethod(tabs, "add", Q_ARG(QUrl, QUrl{})));
    QCOMPARE(tabs->property("count").toInt(), 2);
    QCOMPARE(tabs->property("current").toInt(), 1);
    QVERIFY(QMetaObject::invokeMethod(tabs, "close", Q_ARG(qint32, 0)));
    QCOMPARE(tabs->property("count").toInt(), 1);
    QTRY_VERIFY(findByType(page, "TerminalView") != nullptr);

    // The last one closed: the page hidden in its folder's windows.
    QVERIFY(m_host.hidden.isEmpty());
    QVERIFY(QMetaObject::invokeMethod(tabs, "close", Q_ARG(qint32, 0)));
    QCOMPARE(m_host.hidden, u"konsoll/TerminalPage "_s + QUrl::fromLocalFile(folder.path()).toString());
}

QTEST_MAIN(TestPage)
#include "tst_page.moc"
