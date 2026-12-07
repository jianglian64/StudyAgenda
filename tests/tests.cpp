#include "editor.h"
#include "reminder.h"
#include "widgets.h"
#include "window.h"
#include <QCalendarWidget>
#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

using namespace agenda;
class Tests : public QObject {
    Q_OBJECT
private:
    static Plan sample(QDate date = QDate::currentDate().addDays(7)) {
        Plan p;
        p.title = QStringLiteral("学习英语 / English");
        p.notes = QStringLiteral("阅读第 1 章");
        p.start = date;
        return p;
    }
private slots:
    void recurrenceBoundaries() {
        Plan p = sample(QDate(2030,1,7)); // Monday
        p.end = p.start.addDays(10);
        QVERIFY(!occursOn(p,p.start.addDays(-1)));
        QVERIFY(occursOn(p,p.start));
        QVERIFY(occursOn(p,p.end));
        QVERIFY(!occursOn(p,p.end.addDays(1)));
        p.weekdays = (1 << 0) | (1 << 2) | (1 << 6);
        for (int day = 0; day < 7; ++day)
            QCOMPARE(occursOn(p,p.start.addDays(day)),day == 0 || day == 2 || day == 6);
        p.end = {};
        QVERIFY(occursOn(p,p.start.addDays(700)));
        p.weekdays = 0;
        QVERIFY(!validationError(p).isEmpty());
        p.weekdays = 127;
        p.duration = 0;
        QVERIFY(!validationError(p).isEmpty());
        p.duration = 30;
        p.time = QTime(23,50);
        QVERIFY(timeRange(p).contains(QStringLiteral("次日")));
    }
    void persistenceAndIndependentProgress() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("studyagenda.db");
        const auto p = sample();
        qint64 id;
        {
            Store store(path);
            id = store.create(p);
            Plan earlier = p;
            earlier.time = QTime(8,0);
            earlier.title = "Earlier";
            store.create(earlier);
            QCOMPARE(store.sessions(p.start).first().plan.title,QString("Earlier"));
            store.setStatus(id,p.start,Status::Completed);
            store.setStatus(id,p.start.addDays(1),Status::Skipped);
            QVERIFY(store.claimReminder(id,p.start));
        }
        Store reopened(path);
        const auto first = reopened.sessions(p.start).last();
        QCOMPARE(first.plan.title,p.title);
        QCOMPARE(first.plan.notes,p.notes);
        QCOMPARE(first.status,Status::Completed);
        QCOMPARE(reopened.sessions(p.start.addDays(1)).last().status,Status::Skipped);
        QCOMPARE(reopened.sessions(p.start.addDays(2)).last().status,Status::Pending);
        QVERIFY(!reopened.claimReminder(id,p.start));
        QVERIFY(!reopened.sqliteVersion().isEmpty());
        auto invalid = p;
        invalid.start = QDate::currentDate().addDays(-1);
        QVERIFY_THROWS_EXCEPTION(StoreError,reopened.create(invalid));
    }
    void emptyOptionalNotes() {
        Store store(":memory:");
        auto p = sample();
        p.notes = QString();
        store.create(p);
        auto session = store.sessions(p.start).first();
        QVERIFY(session.plan.notes.isEmpty());
        store.edit(session,p,Scope::OnlyThis);
        QVERIFY(store.sessions(p.start).first().plan.notes.isEmpty());
        store.remove(session,Scope::OnlyThis);
        QVERIFY(store.sessions(p.start).isEmpty());
    }
    void occurrenceAndFutureEdits() {
        Store store(":memory:");
        const auto p = sample();
        const auto id = store.create(p);
        store.setStatus(id,p.start,Status::Completed);
        auto first = store.sessions(p.start).first();
        Plan one = p;
        one.title = "Only this";
        one.time = QTime(20,0);
        store.edit(first,one,Scope::OnlyThis);
        QCOMPARE(store.sessions(p.start).first().plan.title,one.title);
        QCOMPARE(store.sessions(p.start.addDays(1)).first().plan.title,p.title);
        QCOMPARE(store.sessions(p.start).first().status,Status::Completed);
        const auto cut = p.start.addDays(2);
        store.setStatus(id,cut,Status::Skipped);
        QVERIFY(store.claimReminder(id,cut));
        auto atCut = store.sessions(cut).first();
        Plan replacement = p;
        replacement.start = cut;
        replacement.title = "New series";
        replacement.time = QTime(18,0);
        store.edit(atCut,replacement,Scope::ThisAndFuture);
        QCOMPARE(store.sessions(p.start).first().plan.title,one.title);
        QCOMPARE(store.sessions(p.start.addDays(1)).first().plan.title,p.title);
        QCOMPARE(store.sessions(cut).size(),1);
        const auto newSession = store.sessions(cut).first();
        QCOMPARE(newSession.plan.title,replacement.title);
        QVERIFY(newSession.plan.id != id);
        QCOMPARE(newSession.status,Status::Skipped);
        QVERIFY(!store.claimReminder(newSession.plan.id,cut));
        QCOMPARE(store.sessions(cut.addDays(20)).first().plan.time,QTime(18,0));
        Plan invalid = replacement;
        invalid.duration = 0;
        QVERIFY_THROWS_EXCEPTION(StoreError,store.edit(newSession,invalid,Scope::ThisAndFuture));
        QCOMPARE(store.sessions(cut).first().plan.title,replacement.title);
    }
    void deletionScopes() {
        Store store(":memory:");
        const auto p = sample();
        store.create(p);
        store.remove(store.sessions(p.start.addDays(1)).first(),Scope::OnlyThis);
        QVERIFY(store.sessions(p.start.addDays(1)).isEmpty());
        QCOMPARE(store.sessions(p.start).size(),1);
        QCOMPARE(store.sessions(p.start.addDays(2)).size(),1);
        store.remove(store.sessions(p.start.addDays(2)).first(),Scope::ThisAndFuture);
        QVERIFY(store.sessions(p.start.addDays(2)).isEmpty());
        QVERIFY(store.sessions(p.start.addYears(1)).isEmpty());
        QCOMPARE(store.sessions(p.start).size(),1);
    }
    void weeklyPersistence() {
        Store store(":memory:");
        auto p = sample();
        p.weekdays = 1 << (p.start.dayOfWeek() - 1);
        p.end = p.start.addDays(14);
        store.create(p);
        for (int i = 0; i <= 15; ++i)
            QCOMPARE(store.sessions(p.start.addDays(i)).size(),(i == 0 || i == 7 || i == 14) ? 1 : 0);
    }
    void reminderStartupSleepAndDuplicates() {
        Store store(":memory:");
        const auto p = sample();
        store.create(p);
        Reminder reminder(store);
        const QTimeZone zone("UTC");
        const QDateTime due(p.start,p.time,zone);
        QVERIFY(reminder.poll(due.addSecs(-1),1000,zone).isEmpty());
        QCOMPARE(reminder.poll(due,2000,zone).size(),1);
        QVERIFY(reminder.poll(due.addSecs(1),3000,zone).isEmpty());
        // A backward clock change and reaching the same local time cannot duplicate a reminder.
        QVERIFY(reminder.poll(due.addSecs(-1),4000,zone).isEmpty());
        QVERIFY(reminder.poll(due,5000,zone).isEmpty());
        reminder.reset();
        const auto next = due.addDays(1);
        QVERIFY(reminder.poll(next.addSecs(1),6000,zone).isEmpty()); // startup after due
        QVERIFY(reminder.poll(next.addSecs(2),7000,zone).isEmpty());
        reminder.reset();
        const auto third = due.addDays(2);
        QVERIFY(reminder.poll(third.addSecs(-1),8000,zone).isEmpty());
        QVERIFY(reminder.poll(third.addSecs(20),29000,zone).isEmpty()); // sleep gap
        QVERIFY(reminder.poll(third.addSecs(21),30000,zone).isEmpty());
        reminder.reset();
        const auto fourth = due.addDays(3);
        QVERIFY(reminder.poll(fourth.addSecs(-1),31000,zone).isEmpty());
        QCOMPARE(reminder.poll(fourth,32000,zone).size(),1); // next valid day still works
    }
    void timezoneAndMidnight() {
        Store store(":memory:");
        auto p = sample();
        p.time = QTime(0,0);
        store.create(p);
        Reminder reminder(store);
        const QTimeZone zone("UTC");
        const QDateTime midnight(p.start,p.time,zone);
        QVERIFY(reminder.poll(midnight.addSecs(-1),1000,zone).isEmpty());
        QCOMPARE(reminder.poll(midnight,2000,zone).size(),1);
        const QTimeZone east(3600);
        const auto session = store.sessions(p.start).first();
        QCOMPARE(localStart(session,east).time(),p.time);
        QCOMPARE(localStart(session,east).toUTC(),midnight.addSecs(-3600));
        // A zone change resets the comparison window; the new local day's reminder works normally.
        const auto tomorrow = midnight.addDays(1).addSecs(-3600);
        QVERIFY(reminder.poll(tomorrow.addSecs(-1),3000,east).isEmpty());
        QCOMPARE(reminder.poll(tomorrow,4000,east).size(),1);
    }
    void daylightSavingRules() {
        const QTimeZone zone("America/New_York");
        if (!zone.isValid()) QSKIP("IANA time-zone data is unavailable on this Windows installation");
        Session session;
        session.date = QDate(2027,3,14);
        session.plan.time = QTime(2,30);
        QVERIFY(!localStart(session,zone).isValid());
        session.date = QDate(2027,11,7);
        session.plan.time = QTime(1,30);
        const auto start = localStart(session,zone);
        QVERIFY(start.isValid());
        QCOMPARE(start.toUTC().time(),QTime(5,30)); // first occurrence is EDT, UTC-4
    }
    void createThroughUiAndUpdateStatus() {
        Store store(":memory:");
        Window window(store,false);
        window.show();
        auto *emptyCard = window.findChild<QFrame *>("emptyAgendaCard");
        QVERIFY(emptyCard && emptyCard->isVisible());
        auto *create = window.findChild<QPushButton *>("newPlan");
        QVERIFY(create);
        QTimer::singleShot(0,&window,[&] {
            auto *editor = window.findChild<Editor *>();
            QVERIFY(editor);
            auto *title = editor->findChild<QLineEdit *>("planTitle");
            auto *save = editor->findChild<QPushButton *>("savePlan");
            QVERIFY(title && save);
            QTest::mouseClick(save,Qt::LeftButton);
            QVERIFY(editor->isVisible()); // empty titles are rejected in the actual dialog
            QVERIFY(!editor->findChild<QLabel *>("validationError")->text().isEmpty());
            title->setText(QStringLiteral("界面创建的计划"));
            const auto editorShot = qEnvironmentVariable("STUDYAGENDA_EDITOR_SCREENSHOT");
            if (!editorShot.isEmpty()) {
                QCoreApplication::processEvents();
                QVERIFY(editor->grab().save(editorShot));
            }
            QTest::mouseClick(save,Qt::LeftButton);
        });
        QTest::mouseClick(create,Qt::LeftButton);
        QCOMPARE(store.sessions(QDate::currentDate()).size(),1);
        QVERIFY(!emptyCard->isVisible());
        auto *agendaList = window.findChild<QWidget *>("agendaList");
        QVERIFY(agendaList);
        auto cards = agendaList->findChildren<SessionCard *>();
        QCOMPARE(cards.size(),1);
        auto *cardTitle = cards.first()->findChild<QLabel *>("cardTitle");
        QVERIFY(cardTitle);
        QCOMPARE(cardTitle->text(),QStringLiteral("界面创建的计划"));
        const auto planId = store.sessions(QDate::currentDate()).first().plan.id;
        auto *combo = cards.first()->findChild<QComboBox *>(QString("status_%1").arg(planId));
        QVERIFY(combo);
        combo->setCurrentIndex(1);
        QTRY_COMPARE(store.sessions(QDate::currentDate()).first().status,Status::Completed);
        QCoreApplication::processEvents();
        QTest::mouseClick(window.findChild<QPushButton *>("nextDay"),Qt::LeftButton);
        QCOMPARE(window.selectedDate(),QDate::currentDate().addDays(1));
        QCoreApplication::processEvents();
        auto nextCards = agendaList->findChildren<SessionCard *>();
        QCOMPARE(nextCards.size(),1);
        QCOMPARE(nextCards.first()->findChild<QComboBox *>(QString("status_%1").arg(planId))->currentIndex(),0);
        QTest::mouseClick(window.findChild<QPushButton *>("today"),Qt::LeftButton);
        QCOMPARE(window.selectedDate(),QDate::currentDate());
        const auto screenshot = qEnvironmentVariable("STUDYAGENDA_SCREENSHOT");
        if (!screenshot.isEmpty()) {
            QCoreApplication::processEvents();
            QVERIFY(window.grab().save(screenshot));
        }
    }
    void closeKeepsTrayRunning() {
        if (!QSystemTrayIcon::isSystemTrayAvailable()) QSKIP("No system tray on this test platform");
        Store store(":memory:");
        Window window(store,true);
        window.show();
        QVERIFY(window.trayVisible());
        window.close();
        QVERIFY(!window.isVisible());
        QVERIFY(window.trayVisible());
    }
};
QTEST_MAIN(Tests)
#include "tests.moc"
