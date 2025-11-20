#ifndef APPLICATION_H
#define APPLICATION_H

#include <QObject>
#include <QThread>
#include <memory>
#include "config/structure.h"
#include "config/settings.h"

class ADC_communication;

class RS422_Interface;
class QTimer;
class QSettings;
class MainWindow;
class NextDesignWindow;
//class Database;

/**
 * @brief
 *
 */
struct StandardPath {
    friend class Application;
private:
    bool inited = false; /**< TODO: describe */

public:
    QString basePath; /**< TODO: describe */
    QString interfaceSensorDataPath; /**< TODO: describe */
    QString defaultSerialConfig;
    QString dbPath;
};

namespace CommunicationThread {

class LoopRequester : public QObject
{
    Q_OBJECT
public:
    LoopRequester() {
                connect(this, SIGNAL(eventLoop()), this, SIGNAL(requestLoop()),Qt::QueuedConnection);
//        connect(this, &LoopRequester::eventLoop, this, [=](){
//            emit requestLoop();
//        });
    }

signals:
    void eventLoop();
    void requestLoop();

private slots:
    void loop();


private:

};

template<typename T>
class LoopProvider : public QObject
{
    //    Q_OBJECT
private:
    std::shared_ptr<T> m_communication;

public:
    LoopProvider();

public:
    std::shared_ptr<T> communication() { return m_communication; }
    void init(int moduleId);


public:
    void handleLoop();
};

class Manager_Impl {
public:
    virtual void init() = 0;
    virtual void loopEvent() = 0;
    virtual void fake_loop() = 0;
    virtual std::shared_ptr<RS422_Interface> interface() = 0;
};


class Timer;

template<typename T>
class Manager : public Manager_Impl {
private:
    LoopRequester m_requester;
    LoopProvider<T> m_provider;
    QThread* m_requestThread;
    QThread* m_provideThread;
    int m_moduleId;

public:
    explicit Manager(int moduleId);
    virtual void init();
    virtual void loopEvent() { emit m_requester.eventLoop(); }
    virtual std::shared_ptr<RS422_Interface> interface();
    std::shared_ptr<T> communication();
    virtual void fake_loop();

};

class Timer : public QThread {

    Q_OBJECT
public:
    explicit Timer(QObject *parent);
    virtual void run() override;

private slots:
    void loop();

signals:
    void timeOut();

private:
    QTimer *m_timer;
};

}

/**
 * @brief
 *
 */
class Application : public QObject
{
    Q_OBJECT
    friend class CommunicationThread::Timer;
    static const quint8 DISPLAY_COUNT   = 5; /**< TODO: describe */
    static const quint8 MMC_COUNT       = 5; /**< TODO: describe */
    static const quint8 AHRS_COUNT      = 2; /**< TODO: describe */
    static const quint8 SG_COUNT        = 3; /**< TODO: describe */

public:
    static const quint8 TIMER_DELAY     = 10; /**< TODO: describe */
    static const int EXIT_CODE_REBOOT   = 12345; /**< TODO: describe */

public:
    CommunicationThread::Manager<ADC_communication> *m_adcCommunication1;
    CommunicationThread::Manager<ADC_communication> *m_adcCommunication2;
    CommunicationThread::Manager_Impl *m_communications[2];
    MainWindow *mainWindow;
    NextDesignWindow *nextDesignWindow;
//    Database *database;

public:
    std::shared_ptr<RS422_Interface> getInterface(int module);

private:
    CFG::Settings m_settings; /**< TODO: describe */
    StandardPath m_standardPath; /**< TODO: describe */
    CommunicationThread::Timer *m_communicationLoopTimer;

public:
    /**
     * @brief
     *
     * @return Application
     */
    static Application* instance() {
        if( m_instance == nullptr )
            new Application(nullptr);
        return m_instance;
    }

    /**
     * @brief
     *
     * @return quint64
     */
    quint64 currentSecsSinceEpoch() { return m_currentSecSinceEpoch; }
    /**
     * @brief
     *
     * @return StandardPath
     */
    inline StandardPath path() { if(!m_standardPath.inited) initPath(); return m_standardPath; }
    /**
     * @brief
     *
     * @return CFG::Settings
     */
    inline CFG::Settings* settings() { return &m_settings;}
    /**
     * @brief
     *
     * @return QString
     */
    QString version();
    /**
     * @brief
     *
     * @param title
     * @param msg
     * @param type
     * @param duration
     */
    void sendNotification(QString title,QString msg,int type,int duration);
    /**
     * @brief
     *
     */
    void reboot();
    std::tuple<bool, QString, quint16> getModuleNameFromEquipmentID(quint16 eqID);
    std::tuple<bool, QString> getDataNameFromDataID(quint16 eqId,quint8 dataID);


signals:
    /**
     * @brief
     *
     */
    void inited();

private slots:
    /**
     * @brief
     *
     */
    void loop();

private:
    /**
     * @brief
     *
     * @param parent
     */
    explicit Application(QObject *parent = nullptr);
    /**
     * @brief
     *
     */
    void initPath();

private:
    static Application* m_instance; /**< TODO: describe */
    QTimer  *m_loopTimer; /**< TODO: describe */
    quint64 m_currentSecSinceEpoch = 0; /**< TODO: describe */

};

/**
 * @brief
 *
 * @return Application
 */
static inline Application *app() {
    return Application::instance();
}

#endif // APPLICATION_H
