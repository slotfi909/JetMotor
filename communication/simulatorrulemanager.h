#ifndef SIMULATORRULEMANAGER_H
#define SIMULATORRULEMANAGER_H

#include <QVariant>
#include <QList>
#include <QPair>
#include <QJsonObject>
#include "config/structure.h"


#define SDATA_INTERFACE_INIT m_objects.clear(); __local__initObjects();  m_fixedFieldCount = m_objects.count(); __local__initSimulator(); __local__initSetting();
#define VAR_TO_INPUT(var,opt) SensorDataInterface::Variable{VAR_TO_QSTRING(var),QString::fromUtf8(typeid(var).name()),hashCodeToVarType(typeid(var).hash_code()),&var,opt,0,false,0,0,0,QPair<double,double>(0,0)}

class SimulatorRuleManager;
class QSettings;
class MessageParser;


/**
 * @brief
 *
 * @param hc
 * @return VariableType
 */
inline VariableType hashCodeToVarType(size_t hc) {
    if( typeid(int).hash_code() == hc )
        return INT_VT;
    else if( typeid(bool).hash_code() == hc )
        return BOOL_VT;
    else if( typeid(double).hash_code() == hc )
        return DOUBLE_VT;
    else if( typeid (QByteArray).hash_code() == hc )
        return STRING_VT;
    else if( typeid (quint16).hash_code() == hc )
        return QUINT16_VT;
    return UNKNOWN_VT;
}

/**
 * @brief
 *
 */
class SensorDataInterface {
    friend class SimulatorRuleManager;
    friend class Interface_ExtraConfig;

public:
    /**
     * @brief
     *
     */
    struct Variable {
    public:
        enum StoreType{LOCAL_VAR=0,REQ_PERIODIC_VAR,REQ_REPETIVIVE_VAR,SND_PERIODIC_VAR,SND_REPETIVIVE_VAR,COUNT_ST_VAR}; //REQ_ === software send request,SND_ === connected device request

        struct Option {
        public:
            Option(QPair<int,int> dr,quint8 dId,double uDiv,QString uName,int factor,quint8 byteCnt,quint16 tInterval,StoreType t,QVariant dynamicVar)
                : m_defaultRange(dr) , m_dataID(dId) , m_unitDivider(uDiv) , m_unitName(uName), m_factor(factor),m_byteCount(byteCnt)
                , m_transmitInterval(tInterval), m_type(t) , m_dynamicVar(dynamicVar) {
                m_rsvFrequency      = 0;
                m_rsvLastDateTime   = 0;
                m_equipmentID       = 0;
                m_ptr               = nullptr;
                m_virtualIDList     = 0;
            }

            Option() {
                m_rsvFrequency      = 0;
                m_rsvLastDateTime   = 0;
                m_equipmentID       = 0;
                clear();
            }

            Option(QVariant dynamicVar) : m_dynamicVar(dynamicVar) {
                m_rsvFrequency      = 0;
                m_rsvLastDateTime   = 0;
                m_equipmentID       = 0;
                clear();
            }

            QString typeToString() const {
                static const QStringList tStrings = QStringList() << "Local" << "Periodic-Request" << "Repetitive-Request" << "Periodic-Send" << "Repetitive-Send";
                if( m_type >= 0 && m_type < COUNT_ST_VAR )
                    return tStrings.at(m_type);
                return "Unknown";
            }

            void clear() {
                m_defaultRange.first    = 0;
                m_defaultRange.second   = 100;
                m_transmitInterval      = 20;
                m_dataID        = 0;
                m_unitDivider   = 0;
                m_equipmentID   = 0;
                m_byteCount     = 4;
                m_factor        = 0;
                m_type          = LOCAL_VAR;
                m_ptr           = nullptr;
                m_refObjIdx     = -1;
                m_virtualIDList = 0;
                m_isPhysicalOutput      = false;
                m_unitName.clear();
            }

            bool existsVirtualId(quint8 virId) const {
                if( virId < 8 )
                    return CHECK_BIT(m_virtualIDList,virId);
                return false;
            }

            void setVirtualId(quint8 virId,bool state) {
                if( virId < 8 ) {
                    if( state )
                        SET_BIT(m_virtualIDList,virId);
                    else
                        CLEAR_BIT(m_virtualIDList,virId);
                }
            }

            QPair<int,int> m_defaultRange;
            quint8 m_dataID;
            double m_unitDivider;
            QString m_unitName;
            int m_factor;
            quint8 m_byteCount;
            quint16 m_transmitInterval;
            quint16 m_rsvFrequency;
            quint64 m_rsvLastDateTime;
            StoreType m_type;
            QVariant m_dynamicVar;

            /* for requested Data && send Data from other modules */
            quint16 m_equipmentID;
            void* m_ptr;
            int m_refObjIdx;
            std::function<void(int)> dc_signal;
            quint8 strDataLen;

            /* for send Data from other modules */
            quint8 m_virtualIDList;

            /* for ahrs config fields */
            bool m_isPhysicalOutput = false;

        };

    public:
        QString m_name; /**< TODO: describe */
        QString m_typename; /**< TODO: describe */
        VariableType m_typeId; /**< TODO: describe */
        void* m_ptr; /**< TODO: describe */
        Option opt;
        float m_arincData;
        bool m_visible;
        quint32 m_SSMErrCnt;
        quint32 m_invalidArincRngCnt;
        quint32 m_invalidSerialRngCnt;
        QPair<double,double> m_arincRange;

        inline const void* ptr() const {
            if( opt.m_type == StoreType::REQ_PERIODIC_VAR || opt.m_type == StoreType::REQ_REPETIVIVE_VAR
                    || opt.m_type == StoreType::SND_PERIODIC_VAR || opt.m_type == StoreType::SND_REPETIVIVE_VAR ) {
                if( opt.m_ptr )
                    return opt.m_ptr;
            }
            if( !opt.m_dynamicVar.isNull() )
                return opt.m_dynamicVar.data();
            return m_ptr;
        }

        inline quint8 ptrLen() const {
            if( opt.m_type == StoreType::REQ_PERIODIC_VAR || opt.m_type == StoreType::REQ_REPETIVIVE_VAR
                    || opt.m_type == StoreType::SND_PERIODIC_VAR || opt.m_type == StoreType::SND_REPETIVIVE_VAR ) {
                if( opt.m_ptr && m_typeId == VariableType::STRING_VT )
                    return opt.strDataLen;
                else if( opt.m_ptr ) {
                    return opt.m_byteCount;
                }
            }
            if( !opt.m_dynamicVar.isNull() && m_typeId == VariableType::STRING_VT )
                return opt.m_dynamicVar.toByteArray().length();
            return opt.strDataLen;
        }

        /**
         * @brief
         *
         * @return VariableType
         */
        VariableType type() const { return m_typeId; }
    };
    //    QList<QPair<quint16,quint8>> periodicRequestData,repetitiveRequestData; /**< TODO: describe */
    //    QMap<quint8,quint8> periodicRSVDataIdIndex,repetitiveRSVDataIDIndex; //dataid,index
    //    QList<int> periodicRSVData,repetitiveRSVData;
    MSGProtocolType dataProtocolType  = UNKNOWN_PT; /**< TODO: describe */
public:
    /**
     * @brief
     *
     * @param uniqueID_
     */
    SensorDataInterface( QString uniqueID_ );
    /**
     * @brief
     *
     * @param tickIdx
     * @return bool
     */
    bool generate(quint64 tickIdx,bool configFields=false);
    /**
     * @brief
     *
     * @return std::tuple<QStringList, QStringList>
     */
    std::tuple<QStringList,QStringList> editableFields();
    void addForeignObject(quint16 eqId, quint8 dId, Variable::StoreType storeType,quint8 virtualId=0);
    /**
     * @brief
     *
     * @return SimulatorRuleManager
     */
    SimulatorRuleManager* simulator() { return m_simulator; }
    /**
     * @brief
     *
     * @return quint8
     */
    quint8 objectCount() const { return m_objects.count(); }
    quint8 localObjectCount() { return m_tr_dataID_to_ObjIdx.count(); }
    /**
     * @brief
     *
     * @param idx
     * @return const Variable
     */
    const Variable* object(quint8 idx) const { return &m_objects[idx]; }
    void removeObject(quint8 idx);
    /**
     * @brief
     *
     * @return QString
     */
    QString uniqueID() { return m_uniqueID; }

    /**
     * @brief
     *
     * @param objIdx
     */
    void fieldUpdated(quint8 objIdx);
    /**
     * @brief
     *
     * @param var
     */
    void addObject(Variable var) { m_objects.append(var); }
    /**
     * @brief
     *
     */
    void commitObjects() { __local__initSetting(); }
    void fixedPropertyRefrence();
    /**
     * @brief
     *
     * @return quint16
     */
    quint16 fixedFieldCount() const { return m_fixedFieldCount; }
    quint8 findObjectIdxFromDataID(quint8 dIdx) const { if( m_tr_dataID_to_ObjIdx.contains(dIdx) ) return m_tr_dataID_to_ObjIdx.value(dIdx); return 0xff; }
    quint8 findRequestObjectIdxFromDID_EQID(quint16 eqID,quint8 dIdx) {
        QList<QPair<quint16,quint8>> kk = m_tr_reqDataID_to_objIdx.keys();
        for( int i = 0 ; i < m_tr_reqDataID_to_objIdx.count() ; i++ ) {
            if( kk.at(i).second == dIdx )
                return m_tr_reqDataID_to_objIdx.value(kk.at(i));
        }
        return 0xff;
//        if( m_tr_reqDataID_to_objIdx.contains(QPair<quint16,quint8>(eqID,dIdx)) )
//            return m_tr_reqDataID_to_objIdx.value(QPair<quint16,quint8>(eqID,dIdx));
//        return 0xff;
    }

protected:
    /**
     * @brief
     *
     */
    virtual void __local__initObjects() = 0;
    /**
     * @brief
     *
     */
    void __local__initSimulator();
    /**
     * @brief
     *
     */
    void __local__initSetting();



protected:
    QList<Variable> m_objects; /**< TODO: describe */
    SimulatorRuleManager *m_simulator = nullptr; /**< TODO: describe */
    //    QList<QPair<int,int>> *m_defaultRangeAddr; /**< TODO: describe */
    //    QList<quint8> *m_fieldDID; /**< TODO: describe */
    //    QList<double> *m_fieldUnitDivider; /**< TODO: describe */
    //    QList<QString> *m_fieldUnitName; /**< TODO: describe */
    //    QList<quint16> *m_fieldFactor; /**< TODO: describe */
    //    QList<quint16> *m_fieldTransmitInterval; /**< TODO: describe */
    //    QList<quint16> m_receivedFieldFrequency; /**< TODO: describe */
    //    QList<quint64> m_receivedFieldLastDateTime; /**< TODO: describe */
    quint16 m_fixedFieldCount   = 0; /**< TODO: describe */
    QMap<quint8,quint8> m_tr_dataID_to_ObjIdx; /** TODO: describe */ //dataId,objectIdx
    QMap<QPair<quint16,quint8>,quint8> m_tr_reqDataID_to_objIdx; //QPair<quint16,quint8>(equipmentId,dataId),quint8=objectIdx
    QMap<QPair<quint16,quint8>,quint8> m_tr_sndDataID_to_objIdx; //QPair<quint16,quint8>(equipmentId,dataId),quint8=objectIdx

private:
    QString m_uniqueID; /**< TODO: describe */
};

/**
 * @brief
 *
 */
class SimulatorRuleManager {
    friend class SensorDataInterface;

    /**
     * @brief
     *
     */
    struct GeneratorConfig {
    public:
        bool m_rulesEdited; /**< TODO: describe */
        bool m_valid; /**< TODO: describe */
        quint64 m_maxTickCnt; /**< TODO: describe */
        quint64 m_currentTickIdx; /**< TODO: describe */
        quint8 m_currentRule; /**< TODO: describe */
        quint64 m_currentRuleTickIdx; /**< TODO: describe */

        /**
         * @brief
         *
         */
        GeneratorConfig() {
            clear();
        }

        /**
         * @brief
         *
         */
        void clear() {
            m_rulesEdited   = true;
            m_valid         = false;
            m_currentTickIdx = m_maxTickCnt = m_currentRule = m_currentRuleTickIdx = 0;
        }
    };

public:
    /**
     * @brief
     *
     */
    struct VariableConfig {
        quint8 m_objectIdx; /**< TODO: describe */
        QPair<int,int> m_range; /**< TODO: describe */

        /**
         * @brief
         *
         * @return QJsonObject
         */
        QJsonObject toObject();
        /**
         * @brief
         *
         * @param jObj
         */
        void fromObject(QJsonObject jObj);
    };

    /**
     * @brief
     *
     */
    enum RuleType { FIXED_VALUE_RT=0 , BETWEEN_RANGE_RT };
    /**
     * @brief
     *
     */
    struct RuleItem {
        RuleType m_type; /**< TODO: describe */
        quint8 m_varIdx; /**< TODO: describe */
        QVariant m_fixedValue; /**< TODO: describe */
        QPair<int,int> m_rangeValue; /**< TODO: describe */
        quint64 m_tickCount; /**< TODO: describe */

        //---begin config---//
        double m_stepValue; /**< TODO: describe */
        bool m_valid; /**< TODO: describe */


        //---end config---//

        /**
         * @brief
         *
         * @param type
         * @param varIdx
         * @param fixedValue
         * @param QPair<int
         * @param rangeValue
         * @param tickCount
         */
        RuleItem(RuleType type,quint8 varIdx,QVariant fixedValue,QPair<int,int> rangeValue,quint64 tickCount)
            : m_type(type),m_varIdx(varIdx),m_fixedValue(fixedValue),m_rangeValue(rangeValue),m_tickCount(tickCount) {
            init();
        }

        /**
         * @brief
         *
         */
        RuleItem() {
            m_valid = false;
        }

        /**
         * @brief
         *
         * @return QString
         */
        QString typeToString() {
            return m_type == FIXED_VALUE_RT ? "Fixed Value" : "Range Value";
        }

        /**
         * @brief
         *
         * @param jObj
         */
        void fromObject(QJsonObject jObj);
        /**
         * @brief
         *
         * @return QJsonObject
         */
        QJsonObject toObject();

    private:
        /**
         * @brief
         *
         */
        void init() {
            if( m_tickCount == 0 ) {
                m_valid = false;
                return ;
            }

            m_valid = true;
            if( m_type == BETWEEN_RANGE_RT ) {
                m_stepValue = qAbs(m_rangeValue.first-m_rangeValue.second) / (0.0+m_tickCount);
            }
        }
    };

public:
    /**
     * @brief
     *
     * @param parent
     */
    SimulatorRuleManager( SensorDataInterface *parent);
    /**
     * @brief
     *
     */
    void init();
    /**
     * @brief
     *
     * @param tickIdx
     * @return bool
     */
    bool generate(quint64 tickIdx,bool configFields);
    /**
     * @brief
     *
     * @param QList<QPair<int
     * @param range
     */
    void setValueRange(const QMap<quint8,QPair<int,int>> &range);
    /**
     * @brief
     *
     * @param objectIdx
     * @return QPair<int, int>
     */
    QPair<int,int> rangeValue(quint8 objectIdx) { if( m_varConfig.contains(objectIdx) ) return m_varConfig[objectIdx].m_range; return QPair<int,int>(0,0); }
    /**
     * @brief
     *
     * @return QList<QPair<int, int> >
     */
    QMap<quint8,QPair<int,int>> rangeValue() {
        QMap<quint8,QPair<int,int>> rng;
        foreach( quint8 objIdx,m_varConfig.keys()) rng.insert(objIdx,m_varConfig.value(objIdx).m_range);
        return rng;
    }

    /**
     * @brief
     *
     * @return MSGProtocolType
     */
    MSGProtocolType protocol() { return m_protocol; }
    /**
     * @brief
     *
     * @param p
     */
    void setProtocol(MSGProtocolType p) { m_protocol = p; }
    /**
     * @brief
     *
     * @param path
     * @return bool
     */
    bool loadFromJsonObject(QJsonObject rootJObj);
    /**
     * @brief
     *
     * @param postFixPath
     * @return bool
     */
    QJsonObject exportConfig();
    /**
     * @brief
     *
     * @return bool
     */
    bool isStarted() { return m_start; }
    /**
     * @brief
     *
     */
    void stop() { m_start = false; }
    /**
     * @brief
     *
     */
    void start() { m_start = true; }

    /**
     * @brief
     *
     * @param varIdx
     * @param fixedValue
     * @param tickCnt
     * @return bool
     */
    bool setRule(quint8 varIdx,QVariant fixedValue,quint64 tickCnt);
    /**
     * @brief
     *
     * @param varIdx
     * @param QPair<int
     * @param rangeValue
     * @param tickCnt
     * @return bool
     */
    bool setRule(quint8 varIdx,QPair<int,int> rangeValue,quint64 tickCnt);
    /**
     * @brief
     *
     * @param objectIdx
     * @return const QList<RuleItem>
     */
    const QList<RuleItem>& objectRules(quint8 objectIdx) { return m_rules[objectIdx]; }
    /**
     * @brief
     *
     * @return QMap<quint8, QList<RuleItem> >
     */
    QMap<quint8,QList<RuleItem>> rules() { return m_rules; }
    /**
     * @brief
     *
     */
    void clearRule(int objIdx=-1);
    /**
     * @brief
     *
     * @return SensorDataInterface
     */
    SensorDataInterface* dataInterface() const { return data; }

private:
    /**
     * @brief
     *
     */
    void __local__initRules();

protected:
    MSGProtocolType m_protocol  = MSGProtocolType::PROTOCOL_2_PT; /**< TODO: describe */

private:
    quint64 m_tickIdx   = 0; /**< TODO: describe */
    SensorDataInterface *data; /**< TODO: describe */
    QMap<quint8,VariableConfig> m_varConfig; /**< TODO: describe */
    QMap<quint8,QList<RuleItem>> m_rules; /**< TODO: describe */ // quint8=objIdx
    QMap<quint8,GeneratorConfig> m_genConfig; /**< TODO: describe */ //quint8=objIdx
    bool m_start    = true; /**< TODO: describe */

};

/**
 * @brief
 *
 */
typedef SensorDataInterface::Variable SensorVar;

#endif // SIMULATORRULEMANAGER_H
