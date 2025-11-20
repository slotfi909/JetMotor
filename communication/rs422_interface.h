#ifndef RS422Interface_H
#define RS422Interface_H

#include "application.h"
#include "messageparser.h"
#include "simulatorrulemanager.h"

class QSerialPort;
class RS422_Interface;

/**
 * @brief
 * Each module has a class called data.
 * In the data class, a series of variables is defined, when serial communication is established, this data is transferred in series.
 * Data class variables can be edited through the config file, opening the config file and reading its settings is done through this class.
 * For example, in the FDAU module, you can completely define the variables in a new way.
 */
class Interface_ExtraConfig {

    friend class RS422_Interface;

public:
    //    struct ReserveVar {
    //        QString name;
    //        quint8 dataId;
    //        quint8 transmitInterval;
    //        VariableType type;
    //        QPair<int,int> range;
    //    };

public:
    /**
     * @brief
     *
     * @return QString
     */
    QString filename() const { return m_filename; }
    /**
     * @brief
     *
     * @return bool
     */
    bool isValid() const { return m_valid; }
    /**
     * @brief
     * ذخیره کردن ترجمه
     * Using this function, we open the config file path and all the settings are extracted
     * @param filePath
     * @return bool
     */
    void load(QJsonObject rootObj,QString filePath);
    void appendField(FieldParam_SDataInterface field);
    /**
     * @brief
     * When the file is opened, the configuration file settings are stored in a structure.
     * After calling this function, the settings stored in the structure are applied to any serial interface such as FDAUCommunication::SensorData.
     */
    void sync();
    /**
     * @brief
     * Returns the field information recorded in the config file
     * @param idx
     * @return const FieldParam_SDataInterface
     */
    const FieldParam_SDataInterface& fieldAt(quint8 idx) const { return m_fields[idx]; }

    //    double unitDevider(quint8 dataId) { return m_unitDevider[dataId]; }
    //    QList<quint8> reserveDataIdList() { return m_reserveVars.keys(); }
    //    const ReserveVar reserveVarInfo(quint8 dataID) const { return m_reserveVars.value(dataID); }
    /**
     * @brief
     *
     */
    void clear() {
        m_valid = false;
        m_filename.clear();
        m_fields.clear();
        //        m_unitDevider.clear();
        //        m_reserveVars.clear();
    }

    void reset() {
        m_valid     = true;
        m_fields.clear();
    }

    void setInfo(QString fname) {
        m_filename  = fname;
    }

private:
    RS422_Interface *m_parent   = nullptr; /**< TODO: rs422 interface such as FDAUCommunication */
    bool m_valid    = false; /**< TODO: if config file structer is valid return true */
    QString m_filename; /**< TODO: config filename */
    QList<FieldParam_SDataInterface> m_fields; /**< TODO: list of fields that store in config file */
    //    QMap<quint8,double> m_unitDevider;
    //    QMap<quint8,ReserveVar> m_reserveVars;
};

/**
 * @brief
 * This class is used as the parent class of all modules.
 * Any module that needs to use hardware serial inherits from this class.
 * The complete management of the serial, including opening and closing the serial and reading the contents of the received data and sending the desired data is the responsibility of this class.
 */
class RS422_Interface : public MessageParser
{
    Q_OBJECT
    friend class SimulatorRuleManagerWidget;
    static const QStringList ERROR_CODE_TR; /**< TODO: serial error code translator */
    static const quint16 CONFIG_FILE_VERSION  = 0x01; /**< TODO: describe */

protected:


public:
    /**
     * @brief
     * constructor
     * @param parent CommunicationClass
     * @param defaultEquipmentId_ each module contain equipmentId
     * @param moduleID from Module::AV_Modules
     */
    explicit RS422_Interface(QObject *parent,Module::ModuleInformation moduleInfo,quint8 moduleID);
    /**
     * @brief
     * setup hardware serial port config such as baudrate
     * @param cfg
     */
    void setPortConfig(Module::SerialConfig cfg);
    Module::SerialConfig portConfig() { return m_serialConfig; }
    void reloadConfig_lastFile();
    static void fixedPropertyRefrence();
    void fn_sensorDataModified(int objIdx);
    virtual void loop(const quint16 delay) = 0;
    /**
     * @brief
     * open hardware serial port such as simulator or hardware mode
     * @param connMode
     * @return bool
     */
    bool open();
    void close();
    QString extraConfigFilename() { return m_extraConfigFilename; }
    void setExtraConfigFilename(QString fname) { m_extraConfigFilename = fname; }
    /**
     * @brief
     * check serial is open
     * @return bool
     */
    inline bool isOpen() { return m_open; }
    /**
     * @brief
     * return list of av ports
     * @return QStringList
     */
    static QStringList availablePorts();
    /**
     * @brief
     * return equipmentID that received from serial,some times defaultEquipmentId and equipmentId is deferent,
     * because equipmentId received from serial but default equipment id is hardcode
     * @return quint16
     */
    quint16 equipmentId() { return m_equipmentId; }
    /**
     * @brief
     *
     * @return quint16
     */
    quint16 defaultEquipmentId() { return m_moduleInformation.defaultEqId; }
    /**
     * @brief
     *
     * @return QString
     */
    QString lastError() { return m_lastError ; }
    /**
     * @brief
     * return connection mode( simulator or hardware or disconnected)
     * @return Module::ConnectionMode
     */
    Module::ConnectionMode connectionMode() { return m_connectionMode; }
    /**
     * @brief
     * from Module::AV_Modules enums
     * @return quint8
     */
    quint8 moduleId() { return m_moduleID; }
    /**
     * @brief
     * init Communication SensorData Property from Config file
     * this function call load function in Interface_ExtraConfig.
     * @param filePath
     * @return bool
     */
    bool loadConfigFromFile(QString filePath);

    bool saveConfigToFile(QString postfix);
    QJsonObject exportDynamicFields();
    QJsonObject exportRequestedFields();
    QStringList availableConfigFiles();

    /**
     * @brief
     * Each module uses a class called SimulatorRuleManager to be in simulator mode.
     * This class returns the address of the SimulatorRuleManager class
     * @return SimulatorRuleManager
     */
    virtual SimulatorRuleManager* simulatorRuleManager() = 0;
    QByteArray createPacket(quint8 dataID,quint8 rsv,const QByteArray &data);
    bool isSerialPause() { return m_serialPause; }
    void setSerialPause(bool s);
    Module::ConnectionMode lastValidConnectionMode() { return m_lastValidConnMode; }

private:
    /**
     * @brief
     * The data received from the serial is received in the form of a message, where each message contains a number of packets.
     * After analysis by another class, this function is automatically called and you can get the data of each packet separately.
     */
    void parseConfigPackets() override;
    void removeReceivedRequestFields(quint8 virtualId);
    void loadDynamicFieldsFromJson(QJsonObject rootObj);
    void appendDynamicFieldFromObject(FieldParam_SDataInterface field);

protected:
    /**
     * @brief
     * This function performs several processes in series.
     * Send data to hardware serial
     * If the sent protocol is type 1, it saves it and if no data is received from the serial after 500 milliseconds, it resends it.
     * Using a helper class, it estimates the speed of sending data, etc.
     * @param buff
     * @param pType
     * @param simulator
     * @return qint64
     */
    qint64 write(QByteArray buff ,MSGProtocolType pType,quint8 virtualId,bool simulator,bool isNack);
    /**
     * @brief
     * This function is called automatically before the hardware serial is ready to open.
     * And the communication class like FDAUCommunication can do the initial settings
     */
    virtual void preOpenInit()  = 0;
    virtual void afterClosePort()  = 0;
    /**
     * @brief
     * This function is called automatically after the hardware serial is ready to open.
     * And the communication class like B can do the initial settings
     */
    virtual void afterOpenInit();

    /**
     * @brief
     * This function is called through the application class every Application::TIMER_DELAY milliseconds.
     * A series of activities that this class does are:
     * Sending data when the module is in simulator mode.
     */
    void loop();
    /**
     * @brief
     *
     * @param protocolType
     * @param packets
     * @return QByteArray
     */
    QByteArray createMessage(MSGProtocolType protocolType , QList<QByteArray> *packets);
    /**
     * @brief
     *
     * @param buff
     * @param startIdx
     * @return quint16
     */
    quint16 createChecksum(QByteArray &buff,quint16 startIdx);

signals:
    void errorNotif(QString err);
    void errorOccurred(int,QString);
    /**
     * @brief
     *
     * @param simulator
     */
    void newPacketSent(bool simulator);
    /**
     * @brief
     *
     * @param id
     */
    void equipmentIdReceived(quint16 id);
    /**
     * @brief
     *
     * @param bool
     */
    void serialConnectionStateChanged(bool);

protected slots:
    /**
     * @brief
     *
     */
    void readyReay();


public:
    Module::ConnectionMode m_connectionMode     = Module::DISCONNECTED_MCM; /**< TODO: describe */
    Module::ConnectionMode m_lastValidConnMode  = Module::DISCONNECTED_MCM;
    quint16 m_equipmentId   = 0; /**< TODO: describe */
    QList<quint8> m_localRequestDataID; /**< TODO: describe */
    quint8 m_moduleID   = 0; /**< TODO: describe */
    bool m_validDevDetected = false;
    QString m_extraConfigFilename;
    quint32 m_incorrectSerialRate;
    quint32 m_incorrectArincRate;
    quint32 m_serialTimeout;
    quint32 m_arincTimeout;
    bool m_injectFaltData = false;
    bool m_repeatitiveData = false;


public:
    Module::SerialConfig m_serialConfig; /**< TODO: describe */
    bool            m_open = false; /**< TODO: describe */
    QSerialPort     *m_serialPort   = nullptr; /**< TODO: describe */
    QList<QByteArray>   m_lastPWriteMessage; /**< TODO: last message that write in serial and protocol type is PROTOCOL_1 */
    QString         m_lastError; /**< TODO: describe */
    bool m_serialPause  = false; /**< TODO: describe */
    quint8 m_msgCounter;



};

#endif // RS422Interface_H
