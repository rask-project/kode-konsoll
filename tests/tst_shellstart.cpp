#include "ShellStart.h"

#include <QTest>

using namespace Qt::StringLiterals;
using kode::plugins::terminal::scriptStart;
using kode::plugins::terminal::shellStartFor;
using kode::plugins::terminal::takesKey;

class TestShellStart : public QObject
{
    Q_OBJECT

private slots:
    void startsWhereTheFolderIs();
    void takesTheShellsKeys();
    void runsAScript();
};

void TestShellStart::startsWhereTheFolderIs()
{
    // No folder: the home folder's login shell.
    const auto home{shellStartFor({}, {})};
    QVERIFY(home.has_value());
    QVERIFY(home->directory.isEmpty());
    QVERIFY(home->command.isEmpty());

    // Here: the login shell in it.
    const auto local{shellStartFor(QUrl::fromLocalFile(u"/work/app"_s), {})};
    QVERIFY(local.has_value());
    QCOMPARE(local->directory, u"/work/app"_s);
    QVERIFY(local->command.isEmpty());

    // On a host: Kode's command (ssh through its connection), or none without one.
    const auto remote{shellStartFor(QUrl{u"ssh://me@box/srv"_s}, u"'/usr/bin/ssh' '-t' 'box'"_s)};
    QVERIFY(remote.has_value());
    QVERIFY(remote->directory.isEmpty());
    QCOMPARE(remote->command, u"'/usr/bin/ssh' '-t' 'box'"_s);
    QVERIFY(!shellStartFor(QUrl{u"ssh://me@box/srv"_s}, {}).has_value());
}

void TestShellStart::takesTheShellsKeys()
{
    // ⌃D, ⌃I, ⌃G, ⌃Space: the shell's, not Kode's Edit menu.
    QVERIFY(takesKey(Qt::Key_D, Qt::MetaModifier));
    QVERIFY(takesKey(Qt::Key_I, Qt::MetaModifier));
    QVERIFY(takesKey(Qt::Key_Space, Qt::MetaModifier));
    QVERIFY(takesKey(Qt::Key_C, Qt::MetaModifier | Qt::ShiftModifier));
    // ⌥, F-keys, Escape.
    QVERIFY(takesKey(Qt::Key_B, Qt::AltModifier));
    QVERIFY(takesKey(Qt::Key_F2, Qt::NoModifier));
    QVERIFY(takesKey(Qt::Key_Escape, Qt::NoModifier));
    // ⌘ stays Kode's (⌘C, ⌘K, ⌥⌘0), and ⌃Tab, ⌃`.
    QVERIFY(!takesKey(Qt::Key_C, Qt::ControlModifier));
    QVERIFY(!takesKey(Qt::Key_0, Qt::ControlModifier | Qt::AltModifier));
    QVERIFY(!takesKey(Qt::Key_S, Qt::ControlModifier | Qt::MetaModifier));
    QVERIFY(!takesKey(Qt::Key_Tab, Qt::MetaModifier));
    QVERIFY(!takesKey(Qt::Key_QuoteLeft, Qt::MetaModifier));
}

void TestShellStart::runsAScript()
{
    const auto start{scriptStart(u"/tmp/it's here/sign-in.command"_s)};
    QVERIFY(start.directory.isEmpty());
    QCOMPARE(start.command, u"exec /bin/sh '/tmp/it'\\''s here/sign-in.command'"_s);
}

QTEST_GUILESS_MAIN(TestShellStart)
#include "tst_shellstart.moc"
