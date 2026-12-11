#include "TerminalTabs.h"
#include "Terminals.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using kode::plugins::terminal::Terminals;
using kode::plugins::terminal::TerminalTabs;

class TestTabs : public QObject
{
    Q_OBJECT

private slots:
    void keepsAFoldersTerminals();
    void closesATerminalAndItsTab();
    void dropsATabWhoseShellExits();
    void runsAScriptInATab();
};

void TestTabs::keepsAFoldersTerminals()
{
    Terminals terminals;
    const QTemporaryDir folder;
    const QUrl url{QUrl::fromLocalFile(folder.path())};
    TerminalTabs *const tabs{terminals.at(url)};
    // One list per folder, a trailing slash or not.
    QCOMPARE(terminals.at(QUrl::fromLocalFile(folder.path() + u'/')), tabs);
    QVERIFY(terminals.at({}) != tabs);

    tabs->add();
    tabs->add();
    QCOMPARE(tabs->count(), 2);
    QCOMPARE(tabs->current(), 1);
    QVERIFY(tabs->error().isEmpty());
    // Named by the folder until the shell sets a title.
    QVERIFY(!tabs->data(tabs->index(0), TerminalTabs::TitleRole).toString().isEmpty());
    QVERIFY(tabs->data(tabs->index(0), TerminalTabs::BackendRole).value<QObject *>() != nullptr);

    // The focus asked once, taken once.
    tabs->askFocus();
    QVERIFY(tabs->focusAsked());
    QVERIFY(tabs->takeFocus());
    QVERIFY(!tabs->takeFocus());
}

void TestTabs::closesATerminalAndItsTab()
{
    Terminals terminals;
    TerminalTabs *const tabs{terminals.at({})};
    tabs->add();
    tabs->add();
    tabs->add();
    tabs->setCurrent(2);
    tabs->close(2);
    QCOMPARE(tabs->count(), 2);
    QCOMPARE(tabs->current(), 1);
    tabs->close(0);
    QCOMPARE(tabs->count(), 1);
    QCOMPARE(tabs->current(), 0);
    tabs->close(0);
    QCOMPARE(tabs->count(), 0);
    QCOMPARE(tabs->current(), -1);
}

void TestTabs::dropsATabWhoseShellExits()
{
    Terminals terminals;
    TerminalTabs *const tabs{terminals.at({})};
    tabs->add();
    QCOMPARE(tabs->count(), 1);
    auto *const backend{tabs->data(tabs->index(0), TerminalTabs::BackendRole).value<QObject *>()};
    QVERIFY(backend != nullptr);
    QVERIFY(QMetaObject::invokeMethod(backend, "writeText", Q_ARG(QString, u"exit\r"_s)));
    QTRY_COMPARE_WITH_TIMEOUT(tabs->count(), 0, 15000);
    QCOMPARE(tabs->current(), -1);
}

void TestTabs::runsAScriptInATab()
{
    Terminals terminals;
    TerminalTabs *const tabs{terminals.at({})};
    const QTemporaryDir folder;
    const QString script{folder.filePath(u"run.command"_s)};
    const QString mark{folder.filePath(u"ran"_s)};
    QFile file{script};
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("touch '" + mark.toUtf8() + "'\n");
    file.close();
    QVERIFY(!tabs->run(QUrl{u"ssh://box/run.command"_s}));
    QVERIFY(tabs->run(QUrl::fromLocalFile(script)));
    QCOMPARE(tabs->count(), 1);
    // It ends with the script: its tab goes.
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(mark), 15000);
    QTRY_COMPARE_WITH_TIMEOUT(tabs->count(), 0, 15000);
}

QTEST_MAIN(TestTabs)
#include "tst_tabs.moc"
