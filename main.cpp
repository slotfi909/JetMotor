#include <QApplication>
#include "application.h"
#include <QDebug>
//#include <windows.h>

FILE *logFile   = nullptr;
void myMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    if( !logFile )
        logFile = fopen(QString("%1log.txt").arg(app()->settings()->global.logFileDirectory()).toUtf8().data(), "a");
    if (logFile==NULL)
        return;


    QByteArray localMsg = msg.toLocal8Bit();
    switch (type) {
    case QtDebugMsg:
        fprintf(logFile, "Debug: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
        break;
    case QtWarningMsg:
        fprintf(logFile, "Warning: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
        break;
    case QtCriticalMsg:
        fprintf(logFile, "Critical: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
        break;
    case QtFatalMsg:
        fprintf(logFile, "Fatal: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
        break;
    default:
        fprintf(logFile, "default: %s (%s:%u, %s)\n", localMsg.constData(), context.file, context.line, context.function);
        break;
    }
    fflush(logFile);
}
QtMessageHandler msgHandler = myMessageOutput;

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication a(argc, argv);
    app();
    return a.exec();
}
