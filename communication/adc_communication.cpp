#include "adc_communication.h"
#include <QDateTime>
#include <QTimer>
#include <QtMath>
#include <QFile>


ADC_communication::ADC_communication(QObject *parent, quint8 moduleID)
    : RS422_Interface(parent,Module::MODULE_INFORMATION[moduleID],moduleID)
{
    m_timer     = new QTimer(this);
    //    m_logFile   = new QFile(this);
    m_incorrectSerialRate = 0;
    m_incorrectArincRate    = 0;
    m_serialTimeout = 0;
    m_arincTimeout    = 0;


    connect(m_timer,&QTimer::timeout,this,[this](){

    });
    reloadConfig_lastFile();
    for( int i = 0 ; i < m_sensorData.objectCount() ; i++ )
        ((SensorVar*) m_sensorData.object(i))->m_visible   = true;
}

void ADC_communication::loop(const quint16 delay)
{
    m_loopIdx ++;
    bool mOpen  = false;
    if( isOpen() ) {
        readyReay();
        mOpen   = true;
    }

    if( mOpen ) {
        if( !m_serialPause ) {
            m_tickIdx ++;
//            ++m_sampleGenTickIdx;
//            emit sensorDataModified();
            write(createMessage_currentState(PROTOCOL_2_PT), PROTOCOL_2_PT,0,m_connectionMode == Module::SIMULATOR_CONNECTED_MCM,false);
        }
        //        for( quint8 objIdx = 0 ; objIdx < m_sensorData.objectCount() ; objIdx++ ) {
        //            quint8 dataId  = m_sensorData.object(objIdx)->opt.m_dataID;
        //            if( dataId == 0x83 && QDateTime::currentMSecsSinceEpoch()-m_sensorData.object(objIdx)->opt.m_rsvLastDateTime>50 ) {
        //                qDebug() << "serial" << m_moduleID << QDateTime::currentMSecsSinceEpoch()-m_sensorData.object(objIdx)->opt.m_rsvLastDateTime << QDateTime::currentMSecsSinceEpoch() << m_sensorData.object(objIdx)->opt.m_rsvLastDateTime ;
        //            }
        //            if( dataId == 0x83 && QDateTime::currentMSecsSinceEpoch()-m_sensorData.object(objIdx)->opt.m_rsvLastDateTime>500 ) {
        //                m_serialTimeout ++;
        //                ( (SensorVar*) m_sensorData.object(objIdx))->opt.m_rsvLastDateTime = QDateTime::currentMSecsSinceEpoch();
        //                qDebug() << "serial" << m_moduleID << QDateTime::currentMSecsSinceEpoch()-m_sensorData.object(objIdx)->opt.m_rsvLastDateTime << QDateTime::currentMSecsSinceEpoch() << m_sensorData.object(objIdx)->opt.m_rsvLastDateTime ;
        //            }
        //        }

    }
}

void ADC_communication::parsePackets()
{
    // kamel nashode
    bool isSDataModified= false;
    qint32 tmpVal_32    = 0;
    quint8 tmpVal_u8 = 0;
    for( int pIdx = 0 ; pIdx < m_packets.count() ; pIdx++ ) {
        const Packet *packet  = &m_packets.at(pIdx);
        if( m_connectionMode == Module::SIMULATOR_CONNECTED_MCM ) {
            if( (tmpVal_u8 = m_sensorData.findRequestObjectIdxFromDID_EQID(0,packet->dataID)) != 0xff ) {
                isSDataModified = true;
                const SensorVar *sVar   = m_sensorData.object(tmpVal_u8);
                if( sVar->type() == STRING_VT || packet->data.length() == sVar->opt.m_byteCount ) {
                    tmpVal_32   = 0;
                    if( m_sensorData.object(tmpVal_u8)->type() == INT_VT ) {
                        convertByteArrayToOBject<qint32>(packet->data,tmpVal_32,sVar->opt.m_byteCount,0,false);
                        int dt   = tmpVal_32/((sVar->opt.m_factor+0.0)*sVar->opt.m_unitDivider);
                        memcpy((void*)sVar->ptr(),&dt,sizeof (int));
                    }
                    else if( m_sensorData.object(tmpVal_u8)->type() == DOUBLE_VT ) {
                        convertByteArrayToOBject<qint32>(packet->data,tmpVal_32,sVar->opt.m_byteCount,0,false);
                        double dt   = tmpVal_32/((sVar->opt.m_factor+0.0)*sVar->opt.m_unitDivider);
                        memcpy((void*)sVar->ptr(),(void*)&dt,sizeof (double));
                    }
                    else if( m_sensorData.object(tmpVal_u8)->type() == STRING_VT ) {
                        if( !sVar->opt.m_dynamicVar.isNull() )
                            // ((SensorVar*) sVar)->opt.m_dynamicVar.setValue<QByteArray>(packet->data);
                        ((SensorVar*) sVar)->opt.m_dynamicVar.setValue(packet->data);
                        else
                            memcpy((void*)sVar->ptr(),packet->data.data(),packet->data.length());
                    }
                    m_sensorData.fieldUpdated(tmpVal_u8);
                    if( sVar->opt.dc_signal )
                        sVar->opt.dc_signal(sVar->opt.m_refObjIdx);
                }
            }
        }
        else {
            if( (tmpVal_u8 = m_sensorData.findObjectIdxFromDataID(packet->dataID)) != 0xff ) {
                isSDataModified = true;
                const SensorVar *var = m_sensorData.object(tmpVal_u8);
                if( var->type() == STRING_VT || packet->data.length() == var->opt.m_byteCount ) {
                    if( var->type() == INT_VT ) {
                        convertByteArrayToOBject<qint32>(packet->data,tmpVal_32,var->opt.m_byteCount,0,false);
                        int dt   = tmpVal_32/((var->opt.m_factor+0.0)*var->opt.m_unitDivider);
                        memcpy((void*)var->ptr(),&dt,sizeof (int));
                    }
                    else if( var->type() == DOUBLE_VT ) {
                        convertByteArrayToOBject<qint32>(packet->data,tmpVal_32,var->opt.m_byteCount,0,false);
                        //                        double dt   = tmpVal_32/((var->opt.m_factor+0.0)*var->opt.m_unitDivider);
                        double dt = tmpVal_32;
                        memcpy((void*)var->ptr(),&dt,sizeof (double));
                    }
                    else if( m_sensorData.object(tmpVal_u8)->type() == STRING_VT ) {
                        if( !var->opt.m_dynamicVar.isNull() )
                            // ((SensorVar*) var)->opt.m_dynamicVar.setValue<QByteArray>(packet->data);
                            ((SensorVar*) var)->opt.m_dynamicVar.setValue(packet->data);
                        else
                            memcpy((void*)var->ptr(),packet->data.data(),packet->data.length());
                    }
                    m_sensorData.fieldUpdated(tmpVal_u8);
                }
            }
        }
    }

    if( protocolType() == PROTOCOL_1_PT ) {
        if( !m_validDevDetected )
            m_validDevDetected  = true;
    }

    if( isSDataModified )
        emit sensorDataModified();
}

void ADC_communication::preOpenInit()
{
    m_validDevDetected  = false;
    if( m_connectionMode == Module::SIMULATOR_CONNECTED_MCM ) {

    }

}

void ADC_communication::afterOpenInit()
{
    m_sampleGenTickIdx  = 0;
    RS422_Interface::afterOpenInit();
}

void ADC_communication::afterClosePort()
{

}

QByteArray ADC_communication::createMessage_currentState(MSGProtocolType protocol)
{
    QList<QByteArray> packets;
    for( int i = 0 ; i < m_sensorData.objectCount() ; i++ ) {
        const SensorVar* sVar   = m_sensorData.object(i);
        if( sVar->m_visible && qFloor(m_transmitInterval/(app()->TIMER_DELAY+0.0)) > 0 &&
                m_tickIdx%qFloor(m_transmitInterval/(app()->TIMER_DELAY+0.0)) == 0 ) {
            packets << createPacket_SensorData(i);
        }
    }
    if( packets.count() ) {
        qDebug() << QDateTime::currentMSecsSinceEpoch();
        return createMessage(protocol,&packets);
    }
    else
        return QByteArray();
}

QByteArray ADC_communication::createPacket_SensorData(int index)
{
    const SensorVar *var  = m_sensorData.object(index);

    //    const quint8 byteCnt    = var->type() == STRING_VT ? var->ptrLen() : m_sensorData.object(index)->opt.m_byteCount;
    QByteArray packet;
    packet.append((quint8) m_sensorData.object(index)->opt.m_dataID);
    //    packet.append(byteCnt);
    packet.append((char) 0x00);

    int tmp_int         = 0;
    double tmp_double   = 0;
    QByteArray tmp_buff;

    switch( var->type() ) {
    case INT_VT:
        memcpy(&tmp_int,var->ptr(),sizeof (int));
        tmp_int *= (m_sensorData.object(index)->opt.m_factor*m_sensorData.object(index)->opt.m_unitDivider);
        break;
    case DOUBLE_VT:
        memcpy(&tmp_double,var->ptr(),sizeof (double));
        tmp_int = tmp_double/**var->opt.m_factor*/;
        break;
    case STRING_VT:
        if( !var->opt.m_dynamicVar.isNull() )
            tmp_buff    = var->opt.m_dynamicVar.toByteArray();
        else
            tmp_buff    = QByteArray::fromRawData((char*)var->ptr(),var->ptrLen());
        break;
    case BOOL_VT:
        tmp_int = var->opt.m_dynamicVar.toBool();
    default:
        break;

    }

    if( m_repeatitiveData )
        tmp_int = 0;

    packet.append(convertObjectTobyteArray<int>(tmp_int,sizeof(int),false));
    packet.append(convertObjectTobyteArray<int>(var->opt.m_factor,sizeof(int),false));

    //    if( var->type() == STRING_VT )
    //        packet.append(tmp_buff);
    //    else {
    //        if( byteCnt >= 4 )
    //            packet.append(convertObjectTobyteArray<int>(tmp_int,sizeof(int),false));
    //        else
    //            packet.append(convertObjectTobyteArray<int>(tmp_int,sizeof(int),false).left(byteCnt));
    //    }

    return packet;
}


