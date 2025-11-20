#include "application.h"
#include "communication/adc_communication.h"
#include <QTimer>
#include <QDateTime>
#include <QFontDatabase>
#include <QSettings>
#include <QScreen>
#include <QApplication>
#include <QFile>
#include <QStandardPaths>
#include <QDir>
#include "ui/mainwindow.h"
//#include "storage/database.h"
#include "ui/qfonticon.h"
#include "ui/mainwindow.h"

Application* Application::m_instance    = nullptr;
extern QtMessageHandler msgHandler;



#define ADD_MODULE(MODULE_CLASS,MODULE_ID) m_communications[MODULE_ID] = new CommunicationThread::Manager<MODULE_CLASS>(MODULE_ID);

Application::Application(QObject *parent)
    : QObject(parent)
{
    m_instance      = this;
    QApplication::setApplicationName("Sensory");
    QApplication::setApplicationVersion(version());
    QFontDatabase::addApplicationFont(":/fonts/res/fonts/FontAwesome5_solid.otf");
    QFontIcon::addFont(":/fonts/res/fonts/FontAwesome5_solid.otf");
    path();
    m_settings.init();
    qDebug() << "main thread id" << QThread::currentThreadId();
    if( settings()->global.isInstallLogFile() ) {
        QFile mFile;
        mFile.remove(QString("%1log.txt").arg(settings()->global.logFileDirectory()));
        qInstallMessageHandler(msgHandler);
    }

    ADD_MODULE(ADC_communication,Module::JETMOTOR_AVM);

    mainWindow  = new MainWindow(nullptr);
    mainWindow->setInterface(getInterface(Module::JETMOTOR_AVM).get());

    m_communicationLoopTimer    = new CommunicationThread::Timer(nullptr);
    m_communicationLoopTimer->start(QThread::HighestPriority);
    m_loopTimer     = new QTimer(this);
    //    connect(m_loopTimer,SIGNAL(timeout()),this,SLOT(loop()));

    for( int moduleIdx = 0 ; moduleIdx < Module::COUNT_AVM ; moduleIdx++ )
        m_communications[moduleIdx]->init();

    //    RS422_Interface::fixedPropertyRefrence();
    emit inited();


    mainWindow->show();


    //        m_loopTimer->start(3);
}

QString Application::version()
{
    static QString vName;
    if( vName.length() <= 0 ) {
        char vNameStr[20];
        sprintf(vNameStr,"%d.0%d.%d",app_version);
        vName   = QString::fromUtf8(vNameStr);
    }
    return vName;
}

void Application::sendNotification(QString title, QString msg, int type, int duration)
{
    //    mainWindow->sendNotification(title,msg,type,duration);
}

void Application::reboot()
{
    qApp->exit(EXIT_CODE_REBOOT);
}

std::tuple<bool,QString,quint16> Application::getModuleNameFromEquipmentID(quint16 eqID)
{
    for( int eqIndex = 0 ; eqIndex < Module::MODULE_INFORMATION.count() ; eqIndex++ ) {
        if( Module::MODULE_INFORMATION.at(eqIndex).defaultEqId == eqID ) {
            return std::make_tuple(true,Module::MODULE_INFORMATION[eqIndex].name,eqIndex);
        }
    }
    return std::make_tuple(false,"unknown",-1);
}

std::tuple<bool,QString> Application::getDataNameFromDataID(quint16 eqId, quint8 dataID)
{
    int moduleIdx   = -1;
    for( moduleIdx = 0 ; moduleIdx < Module::MODULE_INFORMATION.count() ; moduleIdx++ ) {
        if( Module::MODULE_INFORMATION.at(moduleIdx).defaultEqId == eqId ) {
            break ;
        }
    }

    if( moduleIdx >= 0 && moduleIdx < Module::COUNT_AVM ) {
        SensorDataInterface *sData = getInterface(moduleIdx)->simulatorRuleManager()->dataInterface();
        for( int objIdx = 0 ; objIdx < sData->objectCount() ; objIdx++ ) {
            if( dataID == sData->object(objIdx)->opt.m_dataID && sData->object(objIdx)->opt.m_type == SensorVar::LOCAL_VAR )
                return std::make_tuple(true,sData->object(objIdx)->m_name);
        }
    }
    return std::make_tuple(false,"unknown");
}

void Application::initPath()
{
    m_standardPath.inited   = true;
    // m_standardPath.basePath = QStandardPaths::writableLocation(QStandardPaths::DataLocation);
    m_standardPath.basePath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    m_standardPath.interfaceSensorDataPath   = QString("%1/interface/config/").arg(m_standardPath.basePath);
    m_standardPath.defaultSerialConfig       = QString("%1/serial.ini").arg(m_standardPath.basePath);
    m_standardPath.dbPath                    = QString("%1/database_v3.db").arg(m_standardPath.basePath);

    qDebug() << m_standardPath.basePath;

    QDir dir(m_standardPath.interfaceSensorDataPath);
    if( !dir.exists() )
        dir.mkpath(m_standardPath.interfaceSensorDataPath);
}

std::shared_ptr<RS422_Interface> Application::getInterface(int module) {
    if( module >= 0 && module < Module::COUNT_AVM )
        return m_communications[module]->interface();
    return nullptr;
}

void Application::loop()
{
    static quint64 lastMillis   = 0;
    static quint8 counter       = 0;
    if( qAbs(QDateTime::currentMSecsSinceEpoch()-lastMillis) >= TIMER_DELAY ) {
        lastMillis  = QDateTime::currentMSecsSinceEpoch();
        if( (counter*TIMER_DELAY)%700 == 0 )
            m_currentSecSinceEpoch  = QDateTime::currentSecsSinceEpoch();
        for( int moduleIdx = 0 ; moduleIdx < Module::COUNT_AVM ; moduleIdx++ )
            m_communications[moduleIdx]->fake_loop();
        mainWindow->loop(TIMER_DELAY,counter);

        counter++;
        if( counter >= 50*5 )
            counter = 0;
    }
}

void CommunicationThread::LoopRequester::loop()
{
    emit requestLoop();
}

template<typename T>
CommunicationThread::LoopProvider<T>::LoopProvider()
{

}

template<typename T>
void CommunicationThread::LoopProvider<T>::init(int moduleId)
{
    m_communication = std::make_shared<T>(this,moduleId);
}

template<typename T>
void CommunicationThread::LoopProvider<T>::handleLoop()
{
    if( m_communication.get()->portConfig().waitForInit )
        m_communication.get()->open();
    m_communication.get()->loop(app()->TIMER_DELAY);
}

template<typename T>
CommunicationThread::Manager<T>::Manager(int moduleId)
{
    m_requestThread     = new QThread(nullptr);
    m_provideThread     = new QThread(nullptr);
    m_moduleId          = moduleId;
    m_provider.init(moduleId);
}

template<typename T>
void CommunicationThread::Manager<T>::init()
{
    m_requester.moveToThread(m_requestThread);
    m_provider.moveToThread(m_provideThread);
    QObject::connect(&m_requester, &CommunicationThread::LoopRequester::requestLoop, &m_provider,[this](){m_provider.handleLoop();});
    m_requestThread->start();
    m_provideThread->start();
}

template<typename T>
std::shared_ptr<RS422_Interface> CommunicationThread::Manager<T>::interface()
{
    return m_provider.communication();
}

template<typename T>
std::shared_ptr<T> CommunicationThread::Manager<T>::communication() {
    return m_provider.communication();
}

template<typename T>
void CommunicationThread::Manager<T>::fake_loop()
{
    m_provider.handleLoop();
}

CommunicationThread::Timer::Timer(QObject *parent)
    : QThread(parent)
{
}

void CommunicationThread::Timer::run()
{
    qDebug() << "timer thread" << QThread::currentThreadId();
    //    m_timer = new QTimer(nullptr);
    //    connect(m_timer,SIGNAL(timeout()),this,SLOT(loop()));
    //    m_timer->setTimerType(Qt::PreciseTimer);
    //    m_timer->start(Application::TIMER_DELAY/4);
    QEventLoop eventLoop;
    quint64 lms = QDateTime::currentMSecsSinceEpoch();
    quint64 currMS  = QDateTime::currentMSecsSinceEpoch();
    int counter = 0;
    while(true) {
        currMS  = QDateTime::currentMSecsSinceEpoch();
        if( currMS-lms >= Application::TIMER_DELAY ) {
            loop();
            lms = currMS;
            //            if( counter%100 == 0 )
            //                eventLoop.processEvents(QEventLoop::AllEvents /*| QEventLoop::WaitForMoreEvents | QEventLoop::EventLoopExec*/);
            counter ++;
            if( counter > 1000 )
                counter = 0;
        }
    }
    //    exec();
}

void CommunicationThread::Timer::loop()
{
    static quint64 lastMillis   = 0;
    static int counter          = 0;
    //    if( qAbs(QDateTime::currentMSecsSinceEpoch()-lastMillis) >= Application::TIMER_DELAY ) {
    lastMillis  = QDateTime::currentMSecsSinceEpoch();
    for( int moduleIdx = 0 ; moduleIdx < Module::COUNT_AVM ; moduleIdx++ )
        app()->m_communications[moduleIdx]->loopEvent();

    counter++;
    //    }
}
