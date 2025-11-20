#include "simulatorrulemanager.h"
#include "rs422_interface.h"
#include <QDebug>
#include <QSettings>
#include <QFile>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QDir>
#include <QtMath>


SensorDataInterface::SensorDataInterface(QString uniqueID_)
    : m_uniqueID(uniqueID_)
{

}

bool SensorDataInterface::generate(quint64 tickIdx, bool configFields)
{        
    return m_simulator->generate(tickIdx,configFields);
}

std::tuple<QStringList, QStringList> SensorDataInterface::editableFields()
{
    QStringList fnames,fnameType;
    for( quint8 oIdx = 0 ; oIdx < m_objects.count() ; oIdx++ ) {
        fnames.append(m_objects[oIdx].m_name);
        fnameType.append(m_objects[oIdx].m_typename);
    }
    return std::make_tuple(fnames,fnameType);
}

void SensorDataInterface::addForeignObject(quint16 eqId, quint8 dId, SensorVar::StoreType storeType, quint8 virtualId)
{
    if( storeType == SensorVar::SND_PERIODIC_VAR || storeType == SensorVar::SND_REPETIVIVE_VAR ) {
        for( int objIdx = 0 ; objIdx < objectCount() ; objIdx++ ) {
            if( m_objects[objIdx].opt.m_equipmentID == eqId && m_objects[objIdx].opt.m_dataID == dId
                    && ( object(objIdx)->opt.m_type == SensorVar::SND_PERIODIC_VAR || object(objIdx)->opt.m_type == SensorVar::SND_REPETIVIVE_VAR ) ) {
                m_objects[objIdx].opt.setVirtualId(virtualId,true);
                return ;
            }
        }
    }

    QVariant dynamicVar;
    if( dId >= 0x90 && dId <= 0x99 )
        dynamicVar  = QVariant::fromValue<QByteArray>("");
    else
        dynamicVar  = QVariant::fromValue<double>(0);
    SensorDataInterface::Variable var   = VAR_TO_INPUT(dynamicVar,SensorDataInterface::Variable::Option(dynamicVar));
    var.m_typeId        = dId >= 0x90 && dId <= 0x99 ? STRING_VT : DOUBLE_VT;
    var.m_ptr           = nullptr;
    QString s1,s2;
    bool v1,v2;
    quint16 mid1;
    std::tie(v1,s1,mid1)= app()->getModuleNameFromEquipmentID(eqId);
    std::tie(v2,s2)     = app()->getDataNameFromDataID(eqId,dId);
    var.m_name          = QString("%1:%2").arg(v1?s1:QString::number(eqId,16)).arg(v2?s2:QString::number(dId,16));
    var.opt.m_dataID    = dId;
    var.opt.m_type      = storeType;
    var.opt.m_equipmentID   = eqId;
    var.opt.setVirtualId(virtualId,true);
    addObject(var);
}

void SensorDataInterface::removeObject(quint8 idx)
{
    if( m_objects.count() <= idx )
        return ;

    const Variable *obj = object(idx);
    if( obj->opt.m_type == Variable::REQ_PERIODIC_VAR ||
            obj->opt.m_type == Variable::REQ_REPETIVIVE_VAR )
        m_tr_reqDataID_to_objIdx.remove(QPair<quint16,quint8>(object(idx)->opt.m_equipmentID,object(idx)->opt.m_dataID));

    if( obj->opt.m_type == Variable::SND_PERIODIC_VAR ||
            obj->opt.m_type == Variable::SND_REPETIVIVE_VAR )
        m_tr_sndDataID_to_objIdx.remove(QPair<quint16,quint8>(object(idx)->opt.m_equipmentID,object(idx)->opt.m_dataID));

    else if( obj->opt.m_type == Variable::StoreType::LOCAL_VAR )
        m_tr_dataID_to_ObjIdx.remove(obj->opt.m_dataID);

    //    if( idx >= fixedFieldCount() )
    //        m_dynamicFields.removeAt(idx);
    m_objects.removeAt(idx);
}

void SensorDataInterface::fieldUpdated(quint8 objIdx)
{
    if( m_objects.count() <= objIdx )
        return ;
    const qint64 cms   = QDateTime::currentMSecsSinceEpoch();
    if( m_objects[objIdx].opt.m_rsvLastDateTime == 0 )
        m_objects[objIdx].opt.m_rsvLastDateTime = cms;
    else if( cms-m_objects[objIdx].opt.m_rsvLastDateTime > 2 ) {
        m_objects[objIdx].opt.m_rsvFrequency    = cms-m_objects[objIdx].opt.m_rsvLastDateTime;
        m_objects[objIdx].opt.m_rsvLastDateTime = cms;
    }
}

void SensorDataInterface::fixedPropertyRefrence()
{
    for( quint8 fIdx = 0 ; fIdx < m_objects.count() ; fIdx++ ) {
        const bool isREQ_Var    =  m_objects[fIdx].opt.m_type == SensorVar::REQ_PERIODIC_VAR || m_objects[fIdx].opt.m_type == SensorVar::REQ_REPETIVIVE_VAR;
        if( isREQ_Var || m_objects[fIdx].opt.m_type == SensorVar::SND_PERIODIC_VAR || m_objects[fIdx].opt.m_type == SensorVar::SND_REPETIVIVE_VAR ) {
            SensorVar *var  = &m_objects[fIdx];
            QString s1,s2;
            bool v1,v2;
            quint16 mid1;
            std::tie(v1,s1,mid1)= app()->getModuleNameFromEquipmentID(var->opt.m_equipmentID);
            std::tie(v2,s2)     = app()->getDataNameFromDataID(var->opt.m_equipmentID,var->opt.m_dataID);

            var->m_name          = QString("%1:%2").arg(v1?s1:QString::number(var->opt.m_equipmentID,16)).arg(v2?s2:QString::number(var->opt.m_dataID,16));

            if( v1 && v2 ) {
                const quint8 sourceObjIdx                    = app()->getInterface(mid1).get()->simulatorRuleManager()->dataInterface()
                        ->findObjectIdxFromDataID(var->opt.m_dataID);
                const SensorDataInterface::Variable *refVar  = app()->getInterface(mid1).get()->simulatorRuleManager()->dataInterface()->object(sourceObjIdx);
                var->opt.m_unitDivider   = refVar->opt.m_unitDivider;
                var->opt.m_factor    = refVar->opt.m_factor;
                var->opt.m_unitName  = refVar->opt.m_unitName;
                var->opt.m_byteCount = refVar->opt.m_byteCount;
                var->opt.m_refObjIdx = sourceObjIdx;
                var->m_typeId        = refVar->m_typeId;
                var->m_typename      = refVar->m_typename;
                if( isREQ_Var )
                    var->opt.m_dynamicVar   = var->opt.m_dataID >= 0x90 && var->opt.m_dataID <= 0x99 ? QVariant::fromValue<QByteArray>("") : QVariant::fromValue<double>(0);
                else {
                    var->opt.m_ptr       = (void*) refVar->ptr();
                    using std::placeholders::_1;
                    var->opt.dc_signal  = std::bind( &RS422_Interface::fn_sensorDataModified, app()->getInterface(mid1).get(),_1);
                }
            }
            else {
                var->opt.m_unitDivider   = 1;
                var->opt.m_factor    = 1;
                var->opt.m_unitName  = "unknown";
                var->opt.m_byteCount = 4;
                var->opt.m_refObjIdx = -1;
                var->m_typeId        = var->opt.m_dataID >= 0x90 && var->opt.m_dataID <= 0x99 ? VariableType::STRING_VT : VariableType::DOUBLE_VT;
                var->m_typename      = var->m_typeId == VariableType::DOUBLE_VT ? "double" : typeid(QByteArray).name();
                var->opt.m_dynamicVar= var->opt.m_dataID >= 0x90 && var->opt.m_dataID <= 0x99 ? QVariant::fromValue<QByteArray>("") : QVariant::fromValue<double>(0);
                var->opt.m_ptr       = nullptr;
                var->opt.dc_signal   = nullptr;
            }
        }
    }
}

void SensorDataInterface::__local__initSimulator() {
    m_simulator = new SimulatorRuleManager(this);
}

void SensorDataInterface::__local__initSetting()
{
    m_tr_dataID_to_ObjIdx.clear();
    m_tr_reqDataID_to_objIdx.clear();
    m_tr_sndDataID_to_objIdx.clear();

    for( quint8 fIdx = 0 ; fIdx < m_objects.count() ; fIdx++ ) {
        m_objects[fIdx].opt.m_rsvFrequency      = 0;
        m_objects[fIdx].opt.m_rsvLastDateTime   = 0;
        if( m_objects[fIdx].opt.m_type == Variable::LOCAL_VAR )
            m_tr_dataID_to_ObjIdx.insert(m_objects[fIdx].opt.m_dataID,fIdx);
        else if( m_objects[fIdx].opt.m_type == Variable::REQ_PERIODIC_VAR || m_objects[fIdx].opt.m_type == Variable::REQ_REPETIVIVE_VAR )
            m_tr_reqDataID_to_objIdx.insert(QPair<quint16,quint8>(m_objects[fIdx].opt.m_equipmentID,m_objects[fIdx].opt.m_dataID),fIdx);
        else if( m_objects[fIdx].opt.m_type == Variable::SND_PERIODIC_VAR || m_objects[fIdx].opt.m_type == Variable::SND_REPETIVIVE_VAR )
            m_tr_sndDataID_to_objIdx.insert(QPair<quint16,quint8>(m_objects[fIdx].opt.m_equipmentID,m_objects[fIdx].opt.m_dataID),fIdx);
    }
}

SimulatorRuleManager::SimulatorRuleManager(SensorDataInterface *parent)
    : data(parent) {

}

void SimulatorRuleManager::init()
{
    m_genConfig.clear();
    m_varConfig.clear();
    m_tickIdx   = 0;

    for( quint8 oIdx = 0 ; oIdx < data->m_objects.length() ; oIdx++ ) {
        m_genConfig.insert(oIdx,GeneratorConfig());

        QPair<int,int> defRange = data->object(oIdx)->opt.m_defaultRange;
        m_varConfig.insert(oIdx,VariableConfig{oIdx,defRange});

        if( !m_rules.contains(oIdx) )
            m_rules.insert(oIdx,QList<RuleItem>());
        if( m_rules.value(oIdx).isEmpty() ) {
            VariableType vType  = data->object(oIdx)->type();
            if( vType == VariableType::INT_VT ) {
                setRule(oIdx,QVariant::fromValue<int>(defRange.first),100);
                setRule(oIdx,defRange,200);
            }
            else if( vType == VariableType::QUINT16_VT ) {
                setRule(oIdx,QVariant::fromValue<quint16>(defRange.first),100);
                setRule(oIdx,defRange,200);
            }
            else if( vType == VariableType::DOUBLE_VT ) {
                setRule(oIdx,QVariant::fromValue<double>(defRange.first),100);
                setRule(oIdx,defRange,200);
            }
            else if( vType == VariableType::BOOL_VT ) {
                setRule(oIdx,QVariant::fromValue<bool>(true),100);
                setRule(oIdx,QVariant::fromValue<bool>(false),100);
            }
        }
    }
}

bool SimulatorRuleManager::generate(quint64 tickIdx, bool configFields)
{
    if( !m_start )
        return false;

    m_tickIdx = tickIdx;

    void *ptr;
    int var_int=0;
    quint16 var_u16=0;
    bool var_bool=false;
    double var_double=0;
    RuleItem *tmp_ruleItm;
    bool mDataChanged   = false;
    bool mValidLoop     = false;

    for( quint8 oIdx = 0 ; oIdx < data->m_objects.count() ; oIdx++ ) {
        if( data->m_objects[oIdx].opt.m_type != SensorDataInterface::Variable::LOCAL_VAR )
            continue;
        if( configFields && !data->m_objects[oIdx].opt.m_isPhysicalOutput )
            continue;
        if( m_genConfig[oIdx].m_rulesEdited )
            __local__initRules();
        if( !m_genConfig[oIdx].m_valid )
            continue;

        if( qFloor(data->object(oIdx)->opt.m_transmitInterval/(Application::TIMER_DELAY+0.0)) <=0 ||
                m_tickIdx%qFloor(data->object(oIdx)->opt.m_transmitInterval/(Application::TIMER_DELAY+0.0)) != 0 ) {
            mValidLoop  = true;
            continue;
        }

        mDataChanged    = true;
        tmp_ruleItm = &m_rules[oIdx][m_genConfig[oIdx].m_currentRule];
        data->fieldUpdated(oIdx);
        ptr = (void*) data->m_objects[oIdx].ptr();
        switch( data->m_objects[oIdx].type() ) {
        case VariableType::INT_VT:
            if( tmp_ruleItm->m_type == RuleType::FIXED_VALUE_RT )
                var_int = tmp_ruleItm->m_fixedValue.toInt();
            else
                var_int = tmp_ruleItm->m_rangeValue.first+tmp_ruleItm->m_stepValue*m_genConfig[oIdx].m_currentRuleTickIdx;
            memcpy(ptr,&var_int,sizeof (int));
            break;
        case VariableType::QUINT16_VT:
            if( tmp_ruleItm->m_type == RuleType::FIXED_VALUE_RT )
                var_u16 = tmp_ruleItm->m_fixedValue.toInt();
            else
                var_u16 = tmp_ruleItm->m_rangeValue.first+tmp_ruleItm->m_stepValue*m_genConfig[oIdx].m_currentRuleTickIdx;
            memcpy(ptr,&var_u16,sizeof (quint16));
            break;
        case VariableType::BOOL_VT:
            if( tmp_ruleItm->m_type == RuleType::FIXED_VALUE_RT )
                var_bool = tmp_ruleItm->m_fixedValue.toBool();
            memcpy(ptr,&var_bool,sizeof (bool));
            break;
        case VariableType::DOUBLE_VT:
            if( tmp_ruleItm->m_type == RuleType::FIXED_VALUE_RT )
                var_double = tmp_ruleItm->m_fixedValue.toDouble();
            else
                var_double = tmp_ruleItm->m_rangeValue.first+tmp_ruleItm->m_stepValue*m_genConfig[oIdx].m_currentRuleTickIdx;
            memcpy(ptr,&var_double,sizeof (double));
            break;
        case VariableType::STRING_VT:
            if( tmp_ruleItm->m_type == RuleType::FIXED_VALUE_RT ) {
                if( !data->m_objects[oIdx].opt.m_dynamicVar.isNull() )
                    data->m_objects[oIdx].opt.m_dynamicVar.setValue<QByteArray>(tmp_ruleItm->m_fixedValue.toByteArray());
                else
                    memcpy(ptr,tmp_ruleItm->m_fixedValue.toByteArray().data(),tmp_ruleItm->m_fixedValue.toByteArray().length());

            }
            break;
        case VariableType::UNKNOWN_VT:
        case VariableType::COUNT_VT:
            break;
        }

        if( ++m_genConfig[oIdx].m_currentTickIdx >= m_genConfig[oIdx].m_maxTickCnt ) {
            m_genConfig[oIdx].m_currentTickIdx= 0;
            m_genConfig[oIdx].m_currentRule   = 0;
            m_genConfig[oIdx].m_currentRuleTickIdx    = 0;
        }
        else {
            m_genConfig[oIdx].m_currentRuleTickIdx ++;
            if( tmp_ruleItm->m_tickCount <= m_genConfig[oIdx].m_currentRuleTickIdx ) {
                m_genConfig[oIdx].m_currentRule ++;
                m_genConfig[oIdx].m_currentRuleTickIdx  = 0;
            }
        }
    }
    if( mValidLoop )
        return true;
    return mDataChanged;
}

void SimulatorRuleManager::setValueRange(const QMap<quint8,QPair<int,int>> &range)
{
    foreach( quint8 objIdx , range.keys() ) {
        if( m_varConfig.contains(objIdx) )
            m_varConfig[objIdx].m_range = range.value(objIdx);
        else {
            VariableConfig vc;
            vc.m_objectIdx  = objIdx;
            vc.m_range      = range.value(objIdx);
            m_varConfig.insert(objIdx,vc);
        }
    }
}

bool SimulatorRuleManager::loadFromJsonObject(QJsonObject rootJObj)
{
    clearRule();
    m_rules.clear();
    m_varConfig.clear();
    m_tickIdx   = 0;

    //    if( !rootJObj.contains("varConfig") || !rootJObj.contains("rules") )
    //        return false;

    m_protocol  = (MSGProtocolType) rootJObj.value("protocol").toInt();
    QJsonArray varCFGJArr   = rootJObj.value("varConfig").toArray();
    for( quint8 objIdx = 0 ; objIdx < varCFGJArr.count() ; objIdx++ ) {
        QJsonObject varJOBj = varCFGJArr.at(objIdx).toObject();
        const quint8 objKey = varJOBj.value("objIdx").toInt();
        VariableConfig vConf;
        vConf.fromObject(varJOBj);
        m_varConfig.insert(objKey,vConf);
    }

    QJsonArray rulesJArr    = rootJObj.value("rules").toArray();
    for( quint8 objIdx = 0 ; objIdx < rulesJArr.count() ; objIdx++ ) {
        QJsonObject ruleObj = rulesJArr.at(objIdx).toObject();
        const quint8 objKey = ruleObj.value("objIdx").toInt();
        QJsonArray itmsJArr = ruleObj.value("items").toArray();
        m_rules.insert(objKey,QList<RuleItem>());
        for( int itmIdx = 0 ; itmIdx < itmsJArr.count() ; itmIdx++ ) {
            RuleItem ruleItem;
            ruleItem.fromObject(itmsJArr.at(itmIdx).toObject());
            m_rules[objKey].append(ruleItem);
        }
    }

    //    for( int i = data->objectCount()-1 ; i >= 0 ; i-- )
    //        if( data->object(i)->opt.m_type == SensorDataInterface::Variable::REQ_PERIODIC_VAR ||
    //                data->object(i)->opt.m_type == SensorDataInterface::Variable::REQ_REPETIVIVE_VAR )
    //            data->removeObject(i);

    //    QJsonObject rqFObj      = rootJObj.value("requestFields").toObject();
    //    QJsonArray rqFieldsJArr = rqFObj.value("periodic").toArray();
    //    for( quint16 rqFIdx = 0 ; rqFIdx < rqFieldsJArr.count() ; rqFIdx++ ) {
    //        QJsonObject rqField = rqFieldsJArr.at(rqFIdx).toObject();

    ////        data->m_dynamicFields.append(QVariant::fromValue<int>(0));
    //        QVariant dynamicVar = QVariant::fromValue<int>(0);
    //        SensorDataInterface::Variable var   = VAR_TO_INPUT(dynamicVar,SensorDataInterface::Variable::Option(dynamicVar));
    //        var.m_typeId        = INT_VT;
    //        var.opt.m_dataID    = rqField.value("dataID").toInt();
    //        var.opt.m_type      = SensorDataInterface::Variable::REQ_PERIODIC_VAR;
    //        var.opt.m_equipmentID   = rqField.value("eqID").toInt();
    //        var.m_name          = QString("0x%1,0x%2").arg(QString::number(var.opt.m_equipmentID,16)).arg(QString::number(var.opt.m_dataID,16));
    //        data->addObject(var);
    //    }

    //    rqFieldsJArr = rqFObj.value("repetitive").toArray();
    //    for( quint16 rqFIdx = 0 ; rqFIdx < rqFieldsJArr.count() ; rqFIdx++ ) {
    //        QJsonObject rqField = rqFieldsJArr.at(rqFIdx).toObject();

    ////        data->m_dynamicFields.append(QVariant::fromValue<int>(0));
    //        QVariant dynamicVar = QVariant::fromValue<int>(0);
    //        SensorDataInterface::Variable var   = VAR_TO_INPUT(dynamicVar,SensorDataInterface::Variable::Option(dynamicVar));
    //        var.m_typeId        = INT_VT;
    //        var.opt.m_dataID    = rqField.value("dataID").toInt();
    //        var.opt.m_type      = SensorDataInterface::Variable::REQ_REPETIVIVE_VAR;
    //        var.opt.m_equipmentID   = rqField.value("eqID").toInt();
    //        var.m_name          = QString("0x%1,0x%2").arg(QString::number(var.opt.m_equipmentID,16)).arg(QString::number(var.opt.m_dataID,16));
    //        data->addObject(var);
    //    }
    //    data->commitObjects();

    return true;

}

QJsonObject SimulatorRuleManager::exportConfig()
{
    QJsonObject rootJObj;
    QJsonArray varCFGJArr;

    rootJObj["protocol"]    = m_protocol;

    foreach( quint8 objIdx , m_varConfig.keys() )
        varCFGJArr.append(m_varConfig[objIdx].toObject());
    rootJObj["varConfig"]   = varCFGJArr;

    QJsonArray rulesJArr;
    foreach( quint8 objIdx , m_rules.keys() ) {
        QJsonArray tmpJArr;
        for( int rIdx = 0 ; rIdx < m_rules[objIdx].count() ; rIdx++ )
            tmpJArr.append(m_rules[objIdx][rIdx].toObject());
        QJsonObject tmpJObj;
        tmpJObj["objIdx"]   = objIdx;
        tmpJObj["items"]    = tmpJArr;
        rulesJArr.append(tmpJObj);
    }
    rootJObj["rules"]   = rulesJArr;
    return rootJObj;
}

bool SimulatorRuleManager::setRule(quint8 varIdx, QVariant fixedValue,quint64 tickCnt) {
    m_genConfig[varIdx].m_rulesEdited    = true;
    RuleItem ri(RuleType::FIXED_VALUE_RT,varIdx,fixedValue,QPair<int,int>(),tickCnt);
    if( ri.m_valid )
        m_rules[varIdx].append(ri);
    else
        return false;
    return true;
}

bool SimulatorRuleManager::setRule(quint8 varIdx, QPair<int, int> rangeValue, quint64 tickCnt) {
    m_genConfig[varIdx].m_rulesEdited   = true;
    RuleItem ri(RuleType::BETWEEN_RANGE_RT,varIdx,0,rangeValue,tickCnt);
    if( ri.m_valid )
        m_rules[varIdx].append(ri);
    else
        return false;
    return true;
}

void SimulatorRuleManager::clearRule(int objIdx) {
    if( objIdx >= 0 ) {
        m_rules[objIdx].clear();
        m_genConfig[objIdx].clear();
    }
    else {
        foreach( quint8 sObjIdx , m_rules.keys() ) {
            m_rules[sObjIdx].clear();
            m_genConfig[sObjIdx].clear();
        }
    }
}

void SimulatorRuleManager::__local__initRules()
{
    for( quint8 oIdx = 0 ; oIdx < m_genConfig.count() ; oIdx++ ) {
        if( !m_genConfig[oIdx].m_rulesEdited )
            continue;
        m_genConfig[oIdx].clear();
        m_genConfig[oIdx].m_rulesEdited    = false;
        if( m_rules[oIdx].count() ) {
            m_genConfig[oIdx].m_valid = true;
            for( quint8 rIdx = 0 ; rIdx < m_rules[oIdx].count() ; rIdx++ ) {
                m_genConfig[oIdx].m_maxTickCnt += m_rules[oIdx][rIdx].m_tickCount;
            }
        }
        else
            m_genConfig[oIdx].m_valid = false;
    }
}

QJsonObject SimulatorRuleManager::VariableConfig::toObject() {
    QJsonObject jObj;
    jObj["range"]   = QJsonObject{{"from",m_range.first},{"to",m_range.second}};
    jObj["objIdx"]  = m_objectIdx;
    return jObj;
}

void SimulatorRuleManager::VariableConfig::fromObject(QJsonObject jObj) {
    m_objectIdx     = jObj["objIdx"].toInt(-1);
    if( jObj.contains("range") ) {
        m_range.first   = jObj["range"].toObject().value("from").toInt();
        m_range.second  = jObj["range"].toObject().value("to").toInt();
    }
}

void SimulatorRuleManager::RuleItem::fromObject(QJsonObject jObj)
{
    m_type      = (RuleType) jObj.value("type").toInt();
    m_varIdx    = jObj.value("objIdx").toInt();
    m_fixedValue= jObj.value("fixedVal").toVariant();
    m_rangeValue.first  = jObj.value("rangeVal").toObject().value("from").toInt();
    m_rangeValue.second = jObj.value("rangeVal").toObject().value("to").toInt();
    m_tickCount = jObj.value("tickCnt").toVariant().toULongLong();
    init();
}

QJsonObject SimulatorRuleManager::RuleItem::toObject()
{
    QJsonObject jObj;
    jObj["type"]    = m_type;
    jObj["objIdx"]  = m_varIdx;
    jObj["fixedVal"]= QJsonValue::fromVariant(m_fixedValue);
    jObj["rangeVal"]= QJsonObject{{"from",m_rangeValue.first},{"to",m_rangeValue.second}};
    jObj["tickCnt"] = QJsonValue::fromVariant(QVariant::fromValue<quint64>(m_tickCount));
    return jObj;
}
