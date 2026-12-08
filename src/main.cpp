#include "window.h"
#include <QAbstractButton>
#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QCryptographicHash>
#include <QDir>
#include <QKeyEvent>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QMessageBox>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QDebug>

namespace {
class ButtonShortcutBlocker : public QObject {
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if ((event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease)
            && qobject_cast<QAbstractButton *>(watched)) {
            const auto *keyEvent = static_cast<QKeyEvent *>(event);
            if (keyEvent->key() == Qt::Key_Space || keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
                return true;
            }
        }
        return QObject::eventFilter(watched, event);
    }
};
} // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc,argv);
    ButtonShortcutBlocker shortcutBlocker(&app);
    app.installEventFilter(&shortcutBlocker);
    QApplication::setApplicationName("StudyAgenda");
    QApplication::setApplicationVersion("0.1.0");
    QApplication::setOrganizationName("StudyAgenda");
    QLocale::setDefault(QLocale(QLocale::Chinese,QLocale::China));
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("StudyAgenda 本地学习日程"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOptions({
        QCommandLineOption("hidden", "Start in the system tray."),
        QCommandLineOption("no-autostart", "Do not register Windows login startup."),
        QCommandLineOption("data-dir", "Use a separate data directory (does not register startup).", "directory"),
        QCommandLineOption("smoke-test", "Check SQLite and the UI using temporary data, then exit.")
    });
    parser.process(app);
    try {
        if (parser.isSet("smoke-test")) {
            QTemporaryDir temporary;
            if (!temporary.isValid()) throw agenda::StoreError("Cannot create temporary directory");
            const auto path = temporary.filePath("smoke.db");
            {
                agenda::Store store(path);
                agenda::Plan plan;
                plan.title = QStringLiteral("学习英语");
                store.create(plan);
            }
            agenda::Store reopened(path);
            if (reopened.sessions(QDate::currentDate()).size() != 1) return 2;
            agenda::Window window(reopened,false);
            window.show();
            app.processEvents();
            qInfo().noquote() << "StudyAgenda smoke test passed; Qt" << qVersion() << "; SQLite" << reopened.sqliteVersion();
            return 0;
        }
        QString dataDir = parser.value("data-dir");
        if (dataDir.isEmpty()) {
            auto base = qEnvironmentVariable("LOCALAPPDATA");
            if (base.isEmpty()) base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
            dataDir = QDir(base).filePath("StudyAgenda");
        }
        dataDir = QDir(dataDir).absolutePath();
        if (!QDir().mkpath(dataDir)) throw agenda::StoreError(QStringLiteral("无法创建数据目录：") + dataDir);
        QLockFile lock(QDir(dataDir).filePath("studyagenda.lock"));
        lock.setStaleLockTime(0);
        const auto hash = QCryptographicHash::hash(dataDir.toUtf8(),QCryptographicHash::Sha256).toHex().left(24);
        const QString serverName = "StudyAgenda-" + QString::fromLatin1(hash);
        if (!lock.tryLock(0)) {
            QLocalSocket socket;
            socket.connectToServer(serverName);
            if (!socket.waitForConnected(3000)) throw agenda::StoreError(QStringLiteral("StudyAgenda 已运行，但暂时无法连接。请从系统托盘打开。"));
            socket.write(QDate::currentDate().toString(Qt::ISODate).toUtf8() + '\n');
            socket.waitForBytesWritten(1000);
            return 0;
        }
        QLocalServer server;
        QLocalServer::removeServer(serverName);
        if (!server.listen(serverName)) throw agenda::StoreError(server.errorString());
        agenda::Store store(QDir(dataDir).filePath("studyagenda.db"));
        agenda::Window window(store);
        app.setQuitOnLastWindowClosed(!window.trayVisible());
        QObject::connect(&server,&QLocalServer::newConnection,&window,[&] {
            while (auto *socket = server.nextPendingConnection()) {
                const auto receive = [socket,&window] {
                    if (!socket->canReadLine()) return;
                    const auto date = QDate::fromString(QString::fromUtf8(socket->readLine()).trimmed(),Qt::ISODate);
                    window.openDate(date);
                    socket->disconnectFromServer();
                };
                QObject::connect(socket,&QLocalSocket::readyRead,&window,receive);
                QObject::connect(socket,&QLocalSocket::disconnected,socket,&QObject::deleteLater);
                receive();
            }
        });
#ifdef Q_OS_WIN
        if (!parser.isSet("no-autostart") && !parser.isSet("data-dir")) {
            QSettings startup("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",QSettings::NativeFormat);
            startup.setValue("StudyAgenda",'"' + QDir::toNativeSeparators(QApplication::applicationFilePath()) + "\" --hidden");
            startup.sync();
            if (startup.status() != QSettings::NoError)
                window.statusBar()->showMessage(QStringLiteral("无法设置登录自动启动，请检查当前用户注册表权限。"));
        }
#endif
        if (!parser.isSet("hidden") || !window.trayVisible()) window.show();
        return app.exec();
    } catch (const std::exception &error) {
        if (parser.isSet("smoke-test")) { qCritical() << error.what(); return 1; }
        QMessageBox::critical(nullptr,QStringLiteral("StudyAgenda 无法启动"),QString::fromUtf8(error.what()));
        return 1;
    }
}
