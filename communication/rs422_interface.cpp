#include "rs422_interface.h"
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QDateTime>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QFileInfo>
#include <QDir>

const QStringList RS422_Interface::ERROR_CODE_TR = QStringList() << "" << "deivce not found" << "permission denid" << "can't open port" << "serial config error"
                                                                 << "framing error" << "break condition error" << "can't write" << "can't read"
                                                                 << "resource error" << "unsupported operation error" << "unknown error"
                                                                 << "timeout error" << "can't open port";

RS422_Interface::RS422_Interface(QObject *parent, Module::ModuleInformation moduleInfo, quint8 moduleID)
    : MessageParser(parent,moduleInfo) , m_moduleID(moduleID)
{
    m_serialConfig      = app()->settings()->serial.getSerialConfig((Module::AV_Modules) moduleID);
    m_lastValidConnMode = m_serialConfig.connMode;
    m_serialConfig.waitForInit  = false;
    for( quint8 virIdx = 0 ; virIdx < m_moduleInformation.virtualCount ; virIdx++ )
        m_lastPWriteMessage.append("");

    //    m_extraConfig.m_parent  = this;
    m_serialPort    = new QSerialPort(this);


    connect(m_serialPort,SIGNAL(readyRead()),this,SLOT(readyReay()));
    connect(m_serialPort,&QSerialPort::errorOccurred,this,[=](QSerialPort::SerialPortError e) {
        qDebug() << "ee" << e << ERROR_CODE_TR[e];
        m_lastError = ERROR_CODE_TR[e];
        if( e != QSerialPort::NoError )
            emit errorOccurred((int)e,ERROR_CODE_TR[e]);
    });

    connect(this,&RS422_Interface::requestCloseEvent,this,[this](){
        QByteArray buff = QByteArrayLiteral("\xa0\xa1\xa2\xa3");
        if( m_open ) {
            m_serialPort->write(buff);
            m_serialPort->flush();
        }
        close();
    });
}

void RS422_Interface::setPortConfig(Module::SerialConfig cfg) {
    m_serialConfig = cfg;
    m_serialPort->setPortName(cfg.portName);
    m_serialPort->setParity((QSerialPort::Parity) cfg.parity);
    m_serialPort->setBaudRate(cfg.baudRate);
    m_serialPort->setDataBits((QSerialPort::DataBits) cfg.dataBits);
    m_serialPort->setFlowControl((QSerialPort::FlowControl) cfg.flowControl);
    m_serialPort->setStopBits((QSerialPort::StopBits) cfg.stopBit);
    m_serialConfig.waitForInit  = true;
}


void RS422_Interface::fn_sensorDataModified(int objIdx) {
    if( objIdx >= 0 ) {
        simulatorRuleManager()->dataInterface()->fieldUpdated(objIdx);
        emit sensorDataModified();
    }
}

void RS422_Interface::reloadConfig_lastFile()
{
    QString extConfigPath   = app()->settings()->global.getModule_externalConfig(m_moduleID);
    if( extConfigPath.length() )
        loadConfigFromFile(extConfigPath);
}

void RS422_Interface::fixedPropertyRefrence()
{
    for( quint8 mIdx = 0 ; mIdx < Module::COUNT_AVM ; mIdx++ ) {
        app()->getInterface(mIdx).get()->simulatorRuleManager()->dataInterface()->fixedPropertyRefrence();
    }
}

bool RS422_Interface::open()
{
    qDebug() << "open";
    m_incorrectSerialRate = 0;
    m_incorrectArincRate    = 0;
    m_serialTimeout = 0;
    m_serialConfig.waitForInit  = false;
    m_connectionMode    = m_serialConfig.connMode;
    m_serialPause       = false;
    MessageParser::clear();

    if( m_serialPort->isOpen() ) {
        m_serialPort->close();
    }
    //    simulatorRuleManager()->stop();
    simulatorRuleManager()->dataInterface()->dataProtocolType =  UNKNOWN_PT;
    m_localRequestDataID.clear();
    //    removeReceivedRequestFields(0xff);
    //    fixedPropertyRefrence();

    if( m_connectionMode == Module::PHYSICAL_CONNECTED_MCM || m_connectionMode == Module::SIMULATOR_CONNECTED_MCM ) {
        m_lastValidConnMode = m_connectionMode;
        preOpenInit();
        m_open  = m_serialPort->open(QIODevice::ReadWrite);
        //        m_serialPort->setReadBufferSize(2);
        if( m_open ) {
            //            m_extraConfig.sync();

            //            simulatorRuleManager()->dataInterface()->fixedPropertyRefrence();
            m_msgCounter    = 0;
            m_serialPause   = true;
            //            simulatorRuleManager()->init();
            afterOpenInit();
            //            if( m_connectionMode == Module::SIMULATOR_CONNECTED_MCM )
            //                simulatorRuleManager()->start();
        }

    }
    else {
        m_lastError = ERROR_CODE_TR[m_serialPort->error()];
        m_open      = false;
        m_serialPause   = true;
    }

    emit serialConnectionStateChanged(m_open);
    return m_open;
}

void RS422_Interface::close()
{
    m_serialConfig.connMode     = Module::ConnectionMode::DISCONNECTED_MCM;
    m_serialConfig.waitForInit  = true;
    afterClosePort();
}

QStringList RS422_Interface::availablePorts()
{
    static QStringList m_avSerials;
    static qint64 m_lastTime_AVPortCheck = 0;

    QList<QSerialPortInfo> mAVPort  = QSerialPortInfo::availablePorts();

    if( QDateTime::currentDateTime().toSecsSinceEpoch() - m_lastTime_AVPortCheck > 1 ) {
        m_lastTime_AVPortCheck  = QDateTime::currentDateTime().toSecsSinceEpoch();
        QList<QSerialPortInfo> mAVPort  = QSerialPortInfo::availablePorts();
        m_avSerials.clear();
        for( quint8 idx = 0 ; idx < mAVPort.count() ; idx++ ) {
            //            if( mAVPort.at(idx).isValid() )
            m_avSerials.append(mAVPort.at(idx).portName());
        }
    }
    return m_avSerials;
}

bool RS422_Interface::loadConfigFromFile(QString filePath) {
    if( QFileInfo::exists(filePath) ) {

    }
    else if( !( filePath.contains("/") || filePath.contains("\\") ) )
        filePath.prepend(QString("%1%2/").arg(app()->path().interfaceSensorDataPath).arg(simulatorRuleManager()->dataInterface()->uniqueID()));
    if( filePath.right(5).compare(".json") != 0 )
        filePath.append(".json");
    qDebug() << "load config " << filePath;
    QFile mFile(filePath);
    if( mFile.open(QIODevice::Text|QIODevice::ReadOnly) ) {
        QJsonDocument jDoc;
        jDoc    = jDoc.fromJson(mFile.readAll());
        if( jDoc.isNull() ) {
            mFile.close();
            return false;
        }
        QJsonObject rootObj = jDoc.object();
        if( rootObj.value("version").toInt(0) < CONFIG_FILE_VERSION ) {
            return false;
        }

        m_extraConfigFilename = QFileInfo(filePath).baseName();
        loadDynamicFieldsFromJson(rootObj.value("dynamicFields").toObject(QJsonObject()));

        SensorDataInterface *sData  = simulatorRuleManager()->dataInterface();
        for( int i = sData->objectCount()-1 ; i >= 0 ; i-- )
            if( sData->object(i)->opt.m_type == SensorDataInterface::Variable::REQ_PERIODIC_VAR ||
                    sData->object(i)->opt.m_type == SensorDataInterface::Variable::REQ_REPETIVIVE_VAR )
                sData->removeObject(i);

        QJsonObject rqFObj      = rootObj.value("requestFields").toObject();
        QJsonArray rqFieldsJArr = rqFObj.value("periodic").toArray();
        for( quint16 rqFIdx = 0 ; rqFIdx < rqFieldsJArr.count() ; rqFIdx++ ) {
            QJsonObject rqField = rqFieldsJArr.at(rqFIdx).toObject();

            QVariant dynamicVar = QVariant::fromValue<int>(0);
            SensorDataInterface::Variable var   = VAR_TO_INPUT(dynamicVar,SensorDataInterface::Variable::Option(dynamicVar));
            var.opt.m_dataID    = rqField.value("dataID").toInt();
            var.m_typeId        = var.opt.m_dataID >= 0x90 && var.opt.m_dataID <= 0x99 ? STRING_VT : DOUBLE_VT;
            var.opt.m_type      = SensorDataInterface::Variable::REQ_PERIODIC_VAR;
            var.opt.m_equipmentID   = rqField.value("eqID").toInt();
            var.m_name          = QString("0x%1,0x%2").arg(QString::number(var.opt.m_equipmentID,16)).arg(QString::number(var.opt.m_dataID,16));
            sData->addObject(var);
        }

        rqFieldsJArr = rqFObj.value("repetitive").toArray();
        for( quint16 rqFIdx = 0 ; rqFIdx < rqFieldsJArr.count() ; rqFIdx++ ) {
            QJsonObject rqField = rqFieldsJArr.at(rqFIdx).toObject();

            QVariant dynamicVar = QVariant::fromValue<int>(0);
            SensorDataInterface::Variable var   = VAR_TO_INPUT(dynamicVar,SensorDataInterface::Variable::Option(dynamicVar));
            var.opt.m_dataID    = rqField.value("dataID").toInt();
            var.m_typeId        = var.opt.m_dataID >= 0x90 && var.opt.m_dataID <= 0x99 ? STRING_VT : DOUBLE_VT;;
            var.opt.m_type      = SensorDataInterface::Variable::REQ_REPETIVIVE_VAR;
            var.opt.m_equipmentID   = rqField.value("eqID").toInt();
            var.m_name          = QString("0x%1,0x%2").arg(QString::number(var.opt.m_equipmentID,16)).arg(QString::number(var.opt.m_dataID,16));
            sData->addObject(var);
        }
        sData->commitObjects();

        bool state  = simulatorRuleManager()->loadFromJsonObject(rootObj.value("simulator").toObject(QJsonObject()));
        simulatorRuleManager()->init();

        mFile.close();
        app()->settings()->global.setModule_externalConfig(moduleId(),filePath);
        return state;
    }
    return false;
}

void RS422_Interface::loadDynamicFieldsFromJson(QJsonObject rootObj)
{
    if( !rootObj.contains("fields") )
        return ;

    SensorDataInterface *sInterface   = simulatorRuleManager()->dataInterface();
    for( int i = sInterface->objectCount()-1 ; i >= sInterface->fixedFieldCount() ; i-- )
        if( sInterface->object(i)->opt.m_type == SensorDataInterface::Variable::LOCAL_VAR )
            sInterface->removeObject(i);

    QJsonArray fieldsArr    = rootObj.value("fields").toArray();
    foreach( QJsonValue fieldVal , fieldsArr ) {
        QJsonObject fieldObj = fieldVal.toObject();

        QVariant value;
        QString fieldTypename;
        switch (fieldObj.value("type").toInt()) {
        case VariableType::INT_VT:
            value  = QVariant::fromValue<int>(0);
            fieldTypename   = typeid(int).name();
            break;
        case VariableType::QUINT16_VT:
            value  = QVariant::fromValue<quint16>(0);
            fieldTypename   = typeid(quint16).name();
            break;
        case VariableType::BOOL_VT:
            value   = QVariant::fromValue<bool>(true);
            fieldTypename   = typeid(bool).name();
            break;
        case VariableType::DOUBLE_VT:
            value   = QVariant::fromValue<double>(0);
            fieldTypename   = typeid(double).name();
            break;
        case VariableType::STRING_VT:
            value   = QVariant::fromValue<QByteArray>("");
            fieldTypename   = typeid(QByteArray).name();
            break;
        case COUNT_VT:
        case UNKNOWN_VT:
            break;
        }

        quint16 transmitInterval    = fieldObj.value("transmitInterval").toInt(40);
        quint8 byteCnt              = fieldObj.value("byteCnt").toInt(4);
        if( transmitInterval < Application::TIMER_DELAY )
            transmitInterval   = Application::TIMER_DELAY;
        if( byteCnt == 0 || byteCnt > 4 )
            byteCnt    = 4;


        SensorDataInterface::Variable var   = VAR_TO_INPUT(value,SensorDataInterface::Variable::Option(value));
        var.m_name      = fieldObj.value("label").toString();
        var.m_typeId    = (VariableType) fieldObj.value("type").toInt();
        var.m_typename  = fieldTypename;
        var.opt.m_type  = SensorDataInterface::Variable::LOCAL_VAR;
        var.opt.m_dataID    = fieldObj.value("dataId").toInt(0);
        var.opt.m_factor    = fieldObj.value("factor").toInt(1);
        var.opt.m_transmitInterval  = transmitInterval;
        var.opt.m_unitDivider       = fieldObj.value("unitDiv").toDouble(1);
        var.opt.m_unitName          = fieldObj.value("unitName").toString();
        var.opt.m_byteCount         = byteCnt;
        var.opt.m_defaultRange      = QPair<int,int>(fieldObj.value("range.from").toDouble(0),fieldObj.value("range.to").toDouble(100));
        sInterface->addObject(var);
    }
    sInterface->commitObjects();
}

void RS422_Interface::appendDynamicFieldFromObject(FieldParam_SDataInterface field)
{
    SensorDataInterface *sInterface   = simulatorRuleManager()->dataInterface();
    QVariant value;
    QString fieldTypename;
    switch (field.varType) {
    case VariableType::INT_VT:
        value  = QVariant::fromValue<int>(0);
        fieldTypename   = typeid(int).name();
        break;
    case VariableType::QUINT16_VT:
        value  = QVariant::fromValue<quint16>(0);
        fieldTypename   = typeid(quint16).name();
        break;
    case VariableType::BOOL_VT:
        value   = QVariant::fromValue<bool>(true);
        fieldTypename   = typeid(bool).name();
        break;
    case VariableType::DOUBLE_VT:
        value   = QVariant::fromValue<double>(0);
        fieldTypename   = typeid(double).name();
        break;
    case VariableType::STRING_VT:
        value   = QVariant::fromValue<QByteArray>("");
        fieldTypename   = typeid (QByteArray).name();
        break;
    case COUNT_VT:
    case UNKNOWN_VT:
        break;
    }

    quint16 transmitInterval    = field.transmitInterval;
    quint8 byteCnt              = field.byteCnt;
    if( transmitInterval < Application::TIMER_DELAY )
        transmitInterval   = Application::TIMER_DELAY;
    if( byteCnt == 0 || byteCnt > 4 )
        byteCnt    = 4;


    SensorDataInterface::Variable var   = VAR_TO_INPUT(value,SensorDataInterface::Variable::Option(value));
    var.m_name      = field.label;
    var.m_typeId    = (VariableType) field.varType;
    var.m_typename  = fieldTypename;
    var.opt.m_type  = SensorDataInterface::Variable::LOCAL_VAR;
    var.opt.m_dataID    = field.dataID;
    var.opt.m_factor    = field.factor;
    var.opt.m_transmitInterval  = transmitInterval;
    var.opt.m_unitDivider       = field.unitDiv;
    var.opt.m_unitName          = field.unitName;
    var.opt.m_byteCount         = byteCnt;
    var.opt.m_defaultRange      = QPair<int,int>(field.rangeFrom,field.rangeTo);
    sInterface->addObject(var);
}

bool RS422_Interface::saveConfigToFile(QString postfix)
{
    QString mSavePath   = QString("%1%2/").arg(app()->path().interfaceSensorDataPath).arg(simulatorRuleManager()->dataInterface()->uniqueID());
    QDir mDir(mSavePath);
    if( !mDir.exists() )
        mDir.mkpath(mSavePath);

    QString saveFilename    = extraConfigFilename();
    if( postfix != extraConfigFilename() )
        saveFilename        = postfix;
    QString savePath = QString("%1%2.json").arg(mSavePath).arg(saveFilename);
    QFile mFile(savePath);
    if( mFile.open(QIODevice::Text|QIODevice::WriteOnly) ) {
        QJsonObject rootJObj;
        rootJObj["version"]         = CONFIG_FILE_VERSION;
        rootJObj["modifyDate"]      = QDateTime::currentSecsSinceEpoch();
        rootJObj["dynamicFields"]   = exportDynamicFields();
        rootJObj["requestFields"]   = exportRequestedFields();
        rootJObj["simulator"]       = simulatorRuleManager()->exportConfig();
        QJsonDocument jDoc(rootJObj);
        mFile.write(jDoc.toJson(QJsonDocument::Indented));
        mFile.flush();
        mFile.close();
        app()->settings()->global.setModule_externalConfig(moduleId(),savePath);
        return true;
    }
    return false;
}

QJsonObject RS422_Interface::exportDynamicFields()
{
    QJsonArray jArrObjs;
    QJsonObject jObjObjs;
    SensorDataInterface *sData  = simulatorRuleManager()->dataInterface();
    for( int objIdx = sData->fixedFieldCount() ; objIdx < sData->objectCount() ; objIdx++ ) {
        const SensorVar *obj    = sData->object(objIdx);
        if( obj->opt.m_type == SensorVar::LOCAL_VAR ) {
            QJsonObject jObj;
            jObj["label"]     = obj->m_name;
            jObj["dataId"]    = obj->opt.m_dataID;
            jObj["type"]      = obj->type();
            jObj["transmitInterval"] = obj->opt.m_transmitInterval;
            jObj["factor"]    = obj->opt.m_factor;
            jObj["unitDiv"]   = obj->opt.m_unitDivider;
            jObj["unitName"]  = obj->opt.m_unitName;
            jObj["byteCnt"]   = obj->opt.m_byteCount;
            jObj["range.from"]= obj->opt.m_defaultRange.first;
            jObj["range.to"]  = obj->opt.m_defaultRange.second;
            jArrObjs.append(jObj);
        }
    }
    jObjObjs["fields"]  = jArrObjs;
    return  jObjObjs;
}

QJsonObject RS422_Interface::exportRequestedFields()
{
    QJsonArray periodicRQFieldsJArr;
    QJsonArray repititiveRQFieldsJArr;

    SensorDataInterface *sData  = simulatorRuleManager()->dataInterface();
    for( int fIdx = 0 ; fIdx < sData->objectCount() ; fIdx++ ) {
        if( sData->object(fIdx)->opt.m_type == SensorDataInterface::Variable::REQ_PERIODIC_VAR ||
                sData->object(fIdx)->opt.m_type == SensorDataInterface::Variable::REQ_REPETIVIVE_VAR ) {
            QJsonObject fieldJObj;
            fieldJObj["eqID"]   = sData->object(fIdx)->opt.m_equipmentID;
            fieldJObj["dataID"] = sData->object(fIdx)->opt.m_dataID;
            if( sData->object(fIdx)->opt.m_type == SensorDataInterface::Variable::REQ_PERIODIC_VAR )
                periodicRQFieldsJArr.append(fieldJObj);
            else
                repititiveRQFieldsJArr.append(fieldJObj);
        }
    }

    QJsonObject rqFieldsJObj;
    rqFieldsJObj["periodic"]    = periodicRQFieldsJArr;
    rqFieldsJObj["repetitive"]  = repititiveRQFieldsJArr;
    return rqFieldsJObj;
}

QStringList RS422_Interface::availableConfigFiles()
{
    QStringList avFiles;
    QString mLoadPath   = QString("%1%2/").arg(app()->path().interfaceSensorDataPath).arg(simulatorRuleManager()->dataInterface()->uniqueID());

    QDir dir(mLoadPath);
    dir.setFilter(QDir::Files | QDir::Hidden | QDir::NoSymLinks);

    QFileInfoList list = dir.entryInfoList();
    for (int i = 0; i < list.size(); ++i) {
        QFileInfo fileInfo = list.at(i);
        fileInfo.fileName();
        QString title  = fileInfo.fileName();
        title  = title.left(title.length()-5);
        avFiles.append(title);
    }
    return avFiles;
}

void RS422_Interface::parseConfigPackets()
{
    bool mHasError  = false;
    quint16 tmpVal_u16  = 0;
    quint8 mVirtualId   = 0;
    quint16 mForeignObjIdx = 0;
    for( int pIdx = 0 ; pIdx < m_packets.count() ; pIdx++ ) {
        const Packet *packet  = &m_packets.at(pIdx);

        switch( packet->dataID ) {
        case 0xFF:
            convertByteArrayToOBject<quint16>(packet->data,m_equipmentId,sizeof (quint16),0,false);
            mVirtualId                      = packet->rsv;
            m_currentRSVMessage_virtualId   = mVirtualId;
            if( m_moduleInformation.virtualCount > 1 && m_moduleInformation.virtualCount > mVirtualId )
                m_waitForRSVNack[mVirtualId]    = false;

            emit equipmentIdReceived(m_equipmentId);
            break;
        case 0xFA:
            if( packet->rsv == 0xFA ) {
                if( protocolType() == PROTOCOL_2_PT ) {
                    if( !mHasError )
                        app()->sendNotification("Repetitive Data"
                                                ,QString("EquipmentID=%1: Repetitive data protocol(0xa5) and current protocol(0xa3) not matched!")
                                                .arg(QString::number(m_equipmentId,16)),3,6000);
                    mHasError   = true;
                }
                simulatorRuleManager()->dataInterface()->dataProtocolType   = PROTOCOL_1_PT;
                int fetchLen    = 0;
                while( packet->data.length() >= 3+fetchLen ) {
                    convertByteArrayToOBject<quint16>(packet->data,tmpVal_u16,sizeof (quint16),fetchLen,false);
                    QPair<quint16,quint8> periodicData(tmpVal_u16,packet->data.at(fetchLen+2));
                    if( !m_localRequestDataID.contains(periodicData.second))
                        m_localRequestDataID.append(periodicData.second);
                    if( periodicData.first != m_equipmentId ) {
                        if( mForeignObjIdx == 0 )
                            removeReceivedRequestFields(mVirtualId);
                        mForeignObjIdx ++;
                        simulatorRuleManager()->dataInterface()->addForeignObject(periodicData.first,periodicData.second,SensorVar::SND_PERIODIC_VAR,mVirtualId);
                    }
                    fetchLen    += 3;
                }
            }

            break;
        case 0xFB:
            if( packet->rsv == 0xFB ) {
                int fetchLen    = 0;
                if( protocolType() == PROTOCOL_1_PT ) {
                    if( !mHasError )
                        app()->sendNotification("Repetitive Data"
                                                ,QString("EquipmentID=%1: Repetitive data protocol(0xa3) and current protocol(0xa5) not matched!")
                                                .arg(QString::number(m_equipmentId,16)),3,6000);
                    mHasError   = true;
                }
                simulatorRuleManager()->dataInterface()->dataProtocolType   = PROTOCOL_2_PT;
                while( packet->data.length() >= 3+fetchLen ) {
                    convertByteArrayToOBject<quint16>(packet->data,tmpVal_u16,sizeof (quint16),fetchLen,false);
                    QPair<quint16,quint8> repetiviveData(tmpVal_u16,packet->data.at(fetchLen+2));
                    if( !m_localRequestDataID.contains(repetiviveData.second))
                        m_localRequestDataID.append(repetiviveData.second);
                    if( repetiviveData.first != m_equipmentId ) {
                        if( mForeignObjIdx == 0 )
                            removeReceivedRequestFields(mVirtualId);
                        mForeignObjIdx ++;
                        simulatorRuleManager()->dataInterface()->addForeignObject(repetiviveData.first,repetiviveData.second,SensorVar::SND_REPETIVIVE_VAR,mVirtualId);
                    }
                    fetchLen    += 3;
                }
            }
            break;
        default:
            break;
        }

    }

    if( mForeignObjIdx > 0 ) {
        simulatorRuleManager()->dataInterface()->commitObjects();
        simulatorRuleManager()->dataInterface()->fixedPropertyRefrence();
    }
}

void RS422_Interface::removeReceivedRequestFields(quint8 virtualId)
{
    SensorDataInterface *sData  = simulatorRuleManager()->dataInterface();
    const int objCnt            = sData->objectCount();

    for( int objIdx = objCnt-1 ; objIdx >= 0 ; objIdx-- ) {
        if( sData->object(objIdx)->opt.m_type == SensorVar::SND_PERIODIC_VAR || sData->object(objIdx)->opt.m_type == SensorVar::SND_REPETIVIVE_VAR ) {
            if( virtualId == 0xff )
                sData->removeObject(objIdx);
            else if( sData->object(objIdx)->opt.existsVirtualId(virtualId) ) {
                quint8 checkVirId   = 0;
                SET_BIT(checkVirId,virtualId);
                if( checkVirId == sData->object(objIdx)->opt.m_virtualIDList )
                    sData->removeObject(objIdx);
                else {
                    SensorVar::Option *opt   = (SensorVar::Option*) &sData->object(objIdx)->opt;
                    opt->setVirtualId(virtualId,false);
                }
            }
        }
    }
}

qint64 RS422_Interface::write(QByteArray buff, MSGProtocolType pType, quint8 virtualId, bool simulator, bool isNack)
{
    if( m_serialPause )
        return 0;

    if( m_open && buff.length() > 1 ) {
        //        qDebug() << "SerialWrite" << buff.toHex();
        m_statusInformation[virtualId].m_sendPacketInfo.readyPacket(buff);
        emit newPacketSent(simulator);
        if( pType == MSGProtocolType::PROTOCOL_1_PT ) {
            if( !isNack ) {
                if( !m_waitForRSVNack[virtualId] )
                    m_lastPacketTime_P1[virtualId]  = QDateTime::currentDateTime();
                m_waitForRSVNack[virtualId] = true;
            }
            m_lastPWriteMessage[virtualId]  = buff;

        }
        qint64 bWrite   = m_serialPort->write(buff);
//        qDebug() << QDateTime::currentMSecsSinceEpoch()%10000 << buff.toHex();
        if( bWrite  != buff.length() )
            qDebug() << "write" << bWrite << buff.length() ;
        return bWrite;
    }
    return  0;
}

void RS422_Interface::afterOpenInit()
{
    if( m_connectionMode == Module::SIMULATOR_CONNECTED_MCM ) {
        QList<QByteArray> packets;
        //        packets.append(QByteArrayLiteral("\xff\x02\x00").append(convertObjectTobyteArray<quint16>(m_moduleInformation.defaultEqId,sizeof (quint16),false)));

        SensorDataInterface *sData  = simulatorRuleManager()->dataInterface();
        QByteArray periodicFieldsData,repetitiveFieldsData;
        for( int idx = 0 ; idx < sData->objectCount() ; idx++ ) {
            QByteArray pData;
            if( sData->object(idx)->opt.m_type == SensorDataInterface::Variable::REQ_PERIODIC_VAR ) {
                pData.append(convertObjectTobyteArray<quint16>(sData->object(idx)->opt.m_equipmentID));
                pData.append(sData->object(idx)->opt.m_dataID);
                periodicFieldsData.append(pData);
                //                packets.append(createPacket(0xFA,0xFA,pData));
            }
            else if( sData->object(idx)->opt.m_type == SensorDataInterface::Variable::REQ_REPETIVIVE_VAR ) {
                pData.append(convertObjectTobyteArray<quint16>(sData->object(idx)->opt.m_equipmentID));
                pData.append(sData->object(idx)->opt.m_dataID);
                repetitiveFieldsData.append(pData);
                //                packets.append(createPacket(0xFB,0xFB,pData));
            }
        }

        if( periodicFieldsData.count() )
            packets.append(createPacket(0xFA,0xFA,periodicFieldsData));

        if( repetitiveFieldsData.count() )
            packets.append(createPacket(0xFB,0xFB,repetitiveFieldsData));


        for( int virIdx = 0 ; virIdx < m_moduleInformation.virtualCount ; virIdx++ ) {
            QByteArray identifyPacket   = QByteArrayLiteral("\xff\x02");
            identifyPacket.append((char) virIdx);
            identifyPacket.append(convertObjectTobyteArray<quint16>(m_moduleInformation.defaultEqId,sizeof (quint16),false));
            packets.prepend(identifyPacket);
            write(createMessage(PROTOCOL_1_PT,&packets),PROTOCOL_1_PT,virIdx,true,false);
            packets.removeFirst();
        }
        packets.clear();
    }
}

QByteArray RS422_Interface::createPacket(quint8 dataID,quint8 rsv,const QByteArray &data) {
    QByteArray packet;
    packet.append(dataID);
    packet.append((quint8) data.length());
    packet.append((quint8) rsv);
    packet.append(data);
    return packet;
}

void RS422_Interface::setSerialPause(bool s) {
    m_serialPause = s;
    if( m_serialPause ) {
        simulatorRuleManager()->stop();
    }
    else {
        if( m_serialPort )
            m_serialPort->readAll();
        simulatorRuleManager()->start();
        preOpenInit();
        afterOpenInit();
    }
}

void RS422_Interface::readyReay()
{

    //    if( m_serialPause )
    //        return ;

    QByteArray b    = m_serialPort->readAll();
    if( b.length() ) {
        if( app()->settings()->global.isInstallLogFile() )
            qDebug() << m_moduleID << b.toHex();
        append(b);
    }
}

void RS422_Interface::loop()
{
    //    if( m_waitForRSVNack)
    //        qDebug() << m_lastPacketTime_P1.msecsTo(QDateTime::currentDateTime());
    for( quint8 virIdx = 0 ; virIdx < m_moduleInformation.virtualCount ; virIdx++ )
        if( m_waitForRSVNack[virIdx] && m_lastPacketTime_P1[virIdx].msecsTo(QDateTime::currentDateTime()) >= 500 ) {
            if( m_lastPWriteMessage[virIdx].length() > 1 )
                write(m_lastPWriteMessage[virIdx],UNKNOWN_PT,virIdx,false,false);
        }
}

quint16 RS422_Interface::createChecksum(QByteArray &buff, quint16 startIdx)
{
    quint16 crc = 0;
    for( quint16 idx = startIdx ; idx < buff.length() ; idx++ )
        crc += (quint8) buff.at(idx);
    return crc;
}

QByteArray RS422_Interface::createMessage(MSGProtocolType protocolType, QList<QByteArray> *packets)
{
    QByteArray msg;
    msg.append(HEADER[protocolType]);

    if( m_injectFaltData && m_msgCounter%3 == 1 ) {
        msg[rand()%3] = rand();
    }

    QByteArray packetsBuff;
    if( packets ) {
        for( int i = 0 ; i < packets->count() ; i++ )
            packetsBuff.append(packets->at(i));
    }

    quint16 totalByteCnt    = packetsBuff.length() + 1 + 2;
    quint8 packetCnt        = packets ? packets->count() : 0;
    msg.append(m_repeatitiveData ? m_msgCounter/5 : m_msgCounter);
    msg.append(packetCnt);
    //    msg.append(convertObjectTobyteArray<quint16>(totalByteCnt,sizeof (quint16),false));
    msg.append(packetsBuff);
    quint16 mCheckSum   = createChecksum(msg,HEADER[protocolType].length());
    if( m_injectFaltData && m_msgCounter%3 == 1 )
        mCheckSum += rand()%20;
    msg.append(convertObjectTobyteArray<quint16>(mCheckSum,sizeof (quint16),false));
    msg.append(m_injectFaltData && m_msgCounter%4 == 1 ? (quint8) rand()  : (quint8) FOOTER);
    m_msgCounter++;
    return msg;
}

void Interface_ExtraConfig::load(QJsonObject rootObj, QString filePath)
{ 
    clear();

    m_valid     = true;
    m_filename  = QFileInfo(filePath).baseName();

    if( !rootObj.contains("fields") )
        return ;

    QJsonArray fieldsArr    = rootObj.value("fields").toArray();
    foreach( QJsonValue fieldVal , fieldsArr ) {
        QJsonObject fieldObj = fieldVal.toObject();
        FieldParam_SDataInterface data;
        data.label      = fieldObj.value("label").toString();
        data.dataID     = fieldObj.value("dataId").toInt(0);
        data.factor     = fieldObj.value("factor").toInt(1);
        data.unitDiv    = fieldObj.value("unitDiv").toDouble(1);
        data.unitName   = fieldObj.value("unitName").toString();
        data.varType    = fieldObj.value("type").toInt();
        data.byteCnt    = fieldObj.value("byteCnt").toInt(4);
        data.rangeFrom  = fieldObj.value("range.from").toDouble(0);
        data.rangeTo    = fieldObj.value("range.to").toDouble(100);
        data.transmitInterval   = fieldObj.value("transmitInterval").toInt(100);
        if( data.transmitInterval < Application::TIMER_DELAY )
            data.transmitInterval   = Application::TIMER_DELAY;
        if( data.byteCnt == 0 || data.byteCnt > 4 )
            data.byteCnt    = 4;
        m_fields.append(data);
    }
}

void Interface_ExtraConfig::appendField(FieldParam_SDataInterface field)
{
    m_fields.append(field);
}

void Interface_ExtraConfig::sync()
{
    if( m_valid && m_parent ) {
        SensorDataInterface *sInterface   = m_parent->simulatorRuleManager()->dataInterface();
        for( int i = sInterface->objectCount()-1 ; i >= sInterface->fixedFieldCount() ; i-- )
            if( sInterface->object(i)->opt.m_type == SensorDataInterface::Variable::LOCAL_VAR )
                sInterface->removeObject(i);
        //        sInterface->m_dynamicFields.clear();
        //        sInterface->m_tr_reqDataID_to_objIdx.clear();
        //        sInterface->m_tr_dataID_to_ObjIdx.clear();
        //        sInterface->m_objects.erase(sInterface->m_objects.begin()+sInterface->fixedFieldCount(),sInterface->m_objects.end());
        //        for( int objIdx = 0 ; objIdx < sInterface->m_objects.count() ; objIdx++ )
        //            sInterface->m_tr_dataID_to_ObjIdx.insert(sInterface->m_objects.at(objIdx).opt.m_dataID,objIdx);

        for( int fIdx = 0 ; fIdx < m_fields.count() ; fIdx++ ) {
            QVariant value;
            QString fieldTypename;
            switch (m_fields[fIdx].varType) {
            case VariableType::INT_VT:
                value  = QVariant::fromValue<int>(0);
                fieldTypename   = typeid(int).name();
                break;
            case VariableType::QUINT16_VT:
                value  = QVariant::fromValue<quint16>(0);
                fieldTypename   = typeid(quint16).name();
                break;
            case VariableType::BOOL_VT:
                value   = QVariant::fromValue<bool>(true);
                fieldTypename   = typeid(bool).name();
                break;
            case VariableType::DOUBLE_VT:
                value   = QVariant::fromValue<double>(0);
                fieldTypename   = typeid(double).name();
                break;
            case VariableType::STRING_VT:
                value   = QVariant::fromValue<QByteArray>("");
                fieldTypename   = typeid (QByteArray).name();
                break;
            case COUNT_VT:
            case UNKNOWN_VT:
                break;
            }
            //            sInterface->m_dynamicFields.append(value);

            SensorDataInterface::Variable var   = VAR_TO_INPUT(value,SensorDataInterface::Variable::Option(value));
            var.m_name      = m_fields[fIdx].label;
            var.m_typeId    = (VariableType) m_fields[fIdx].varType;
            var.m_typename  = fieldTypename;
            var.opt.m_type  = SensorDataInterface::Variable::LOCAL_VAR;
            var.opt.m_dataID    = m_fields[fIdx].dataID;
            var.opt.m_factor    = m_fields[fIdx].factor;
            var.opt.m_transmitInterval  = m_fields[fIdx].transmitInterval;
            var.opt.m_unitDivider       = m_fields[fIdx].unitDiv;
            var.opt.m_unitName          = m_fields[fIdx].unitName;
            var.opt.m_byteCount         = m_fields[fIdx].byteCnt;
            var.opt.m_defaultRange      = QPair<int,int>(m_fields[fIdx].rangeFrom,m_fields[fIdx].rangeTo);
            sInterface->addObject(var);
        }
        sInterface->commitObjects();



        //        const SensorDataInterface *sInterface   = m_parent->simulatorRuleManager()->dataInterface();
        //        const quint8 objCnt = sInterface->objectCount();
        //        for( quint8 objIdx = 0 ; objIdx < objCnt ; objIdx++ ) {
        //            const quint8 dataID = sInterface->fieldDataID()->at(objIdx);
        //            if( !m_unitDevider.contains(dataID) )
        //                m_unitDevider.insert(dataID,1);
        //        }

        //        foreach( quint8 dataID, m_reserveVars.keys() ) {
        //            if( !m_unitDevider.contains(dataID) )
        //                m_unitDevider.insert(dataID,1);
        //        }
    }
}
