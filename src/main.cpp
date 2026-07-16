#include <QApplication>
#include <QFont>
#include <QDebug>
#include <cstdio>
#include <cstdlib>
#include "gui/gamewindow.h"

static void syneraMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg) {
    if (type == QtWarningMsg && msg.startsWith(QStringLiteral("QFont::setPointSize: Point size <= 0")))
        return;

    const QByteArray localMsg = msg.toLocal8Bit();
    const char* level = "Debug";
    switch (type) {
    case QtDebugMsg:    level = "Debug"; break;
    case QtInfoMsg:     level = "Info"; break;
    case QtWarningMsg:  level = "Warning"; break;
    case QtCriticalMsg: level = "Critical"; break;
    case QtFatalMsg:    level = "Fatal"; break;
    }
    std::fprintf(stderr, "%s: %s (%s:%u, %s)\n",
                 level,
                 localMsg.constData(),
                 context.file ? context.file : "unknown",
                 context.line,
                 context.function ? context.function : "unknown");
    if (type == QtFatalMsg)
        std::abort();
}

int main(int argc, char* argv[]) {
    qInstallMessageHandler(syneraMessageHandler);

    QApplication app(argc, argv);
    QFont appFont(QStringLiteral("Microsoft YaHei"));
    appFont.setPointSize(10);
    app.setFont(appFont);
    app.setApplicationName("Synera");
    app.setApplicationVersion("1.0");

    GameWindow window;
    window.show();

    return app.exec();
}
