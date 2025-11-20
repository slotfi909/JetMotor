#ifndef STRUCTURE_H
#define STRUCTURE_H

#include "functions.h"
#include <QDebug>
#include <QPointF>

#define app_version 1,21018,0

#pragma once

class RS422_Interface;

namespace Module {

/**
 * @brief
 *
 */
enum AV_Modules {
    JETMOTOR_AVM=0,COUNT_AVM
};


struct ModuleInformation {
public:
    quint8 id;
    QString name;
    quint16 defaultEqId;
    quint8 virtualCount;
};

static const QList<ModuleInformation> MODULE_INFORMATION = {
    ModuleInformation{JETMOTOR_AVM,"JETMOTOR",0x0006,0},
};

static const quint8 MAX_VIRTUAL_COUNT   = 2;

enum ConnectionMode { DISCONNECTED_MCM=0 , PHYSICAL_CONNECTED_MCM , SIMULATOR_CONNECTED_MCM};
static const char* const ConnectionMode_toString[3] = { "Disconnected" , "Physical" ,"Simulator"}; /**< TODO: describe */

/**
 * @brief
 *
 */
struct SerialConfig {
    QString portName; /**< TODO: describe */
    quint32 baudRate    = 115200; /**< TODO: describe */
    quint8 dataBits     = 8; /**< TODO: describe */
    qint8 flowControl   = 0; /**< TODO: describe */
    qint8 parity        = 2; /**< TODO: describe */
    qint8 stopBit       = 0; /**< TODO: describe */
    ConnectionMode connMode = ConnectionMode::DISCONNECTED_MCM;
    bool waitForInit    = false;
};

}

/**
 * @brief
 *
 */
enum MSGProtocolType { PROTOCOL_1_PT=0 , PROTOCOL_2_PT , UNKNOWN_PT };
static const QStringList PROTOCOL_TYPE_TO_STRING = QStringList() << "Protocol (1)" << "Protocol (2)" << "Unknown Protocol"; /**< TODO: describe */

/**
 * @brief
 *
 */
struct DataConnection {
    RS422_Interface* m_source       = nullptr; /**< TODO: describe */
    RS422_Interface* m_destination  = nullptr; /**< TODO: describe */
    quint16 m_sourceEquipmentID     = 0x0000; /**< TODO: describe */
    quint8 m_sourceDataID           = 0x00; /**< TODO: describe */
    quint8 m_sourceDataIDIndex      = 0x00; /**< TODO: describe */
};
enum VariableType : quint8 {INT_VT=0x00,BOOL_VT=0x01,DOUBLE_VT=0x02,STRING_VT=0x03,QUINT16_VT,COUNT_VT,UNKNOWN_VT=0xff/*,QUINT8_VT=0x8A8636AF*/};
static const char* const VariableType_toString[COUNT_VT] = { "int" , "bool","double","quint16"};

struct FieldParam_SDataInterface {
    QString label; /**< TODO: describe */
    quint8 dataID; /**< TODO: describe */
    int factor; /**< TODO: describe */
    double unitDiv; /**< TODO: describe */
    QString unitName; /**< TODO: describe */
    double rangeFrom; /**< TODO: describe */
    double rangeTo; /**< TODO: describe */
    int transmitInterval; /**< TODO: describe */
    quint8 varType; /**< TODO: describe */
    quint8 byteCnt;
};


#endif // STRUCTURE_H
