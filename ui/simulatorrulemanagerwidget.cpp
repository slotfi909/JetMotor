#include "simulatorrulemanagerwidget.h"
#include "ui_simulatorrulemanagerwidget.h"
#include "communication/simulatorrulemanager.h"
#include <QInputDialog>
#include <QDebug>
#include <QMessageBox>
#include "communication/rs422_interface.h"
#include "ui/qfonticon.h"
#include <QFileDialog>

SimulatorRuleManagerWidget::SimulatorRuleManagerWidget(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SimulatorRuleManagerWidget)
{
    ui->setupUi(this);
    ui->btn_addField->setIcon(QFontIcon::icon(0xf067,QColor("white")));
//    m_notifDialog   = new QMFNotification(0);
    for( int moduleIdx = 0 ; moduleIdx < Module::COUNT_AVM ; moduleIdx++ )
        ui->combo_rf_eqID->addItem(QString("%1 - 0x%2").arg(Module::MODULE_INFORMATION[moduleIdx].name)
                                   .arg(QString::number(Module::MODULE_INFORMATION[moduleIdx].defaultEqId,16)),QVariant(Module::MODULE_INFORMATION[moduleIdx].defaultEqId));
}

SimulatorRuleManagerWidget::~SimulatorRuleManagerWidget()
{
    delete ui;
}

bool SimulatorRuleManagerWidget::init(SimulatorRuleManager *simMGR, quint8 moduleID)
{
    m_moduleID      = moduleID;
    m_simMGR        = simMGR;
    m_rulesBackup   = m_simMGR->rules();
    m_varsBackup.clear();

    ui->lbl_filename->setText(QString("Open Filename : %1").arg(app()->getInterface(m_moduleID)->extraConfigFilename()));

    while(ui->table_rf_fields->rowCount())
        ui->table_rf_fields->removeRow(0);
    while(ui->table_dynamicFields->rowCount())
        ui->table_dynamicFields->removeRow(0);
    ui->stack_switchDyanmicFields->setCurrentIndex(0);
    ui->tabWidget->setCurrentIndex(0);
    ui->combo_gc_protocolType->setCurrentIndex(m_simMGR->protocol());

    for( int objIdx = 0 ; objIdx < m_simMGR->dataInterface()->objectCount() ; objIdx++ ) {
        const SensorDataInterface::Variable *obj    = m_simMGR->dataInterface()->object(objIdx);
        m_varsBackup.append(*obj);

        if( m_simMGR->dataInterface()->object(objIdx)->opt.m_type == SensorDataInterface::Variable::REQ_PERIODIC_VAR ||
                m_simMGR->dataInterface()->object(objIdx)->opt.m_type == SensorDataInterface::Variable::REQ_REPETIVIVE_VAR ) {
            addRowToRequestTable(obj->opt.m_equipmentID,obj->opt.m_dataID,obj->opt.m_type==SensorDataInterface::Variable::REQ_PERIODIC_VAR?1:0);
        }
    }

    updateFieldsTable();

    return true;
}

bool SimulatorRuleManagerWidget::initConfigFields(SimulatorRuleManager *simMGR, quint8 moduleID, int objIdx)
{
    m_moduleID      = moduleID;
    m_simMGR        = simMGR;
    m_rulesBackup   = m_simMGR->rules();
    m_varsBackup.clear();
    m_execFromConfigFields  = true;

    ui->stack_switchDyanmicFields->setCurrentIndex(1);
    ui->widget_controll->setEnabled(false);
    m_DF_currentObjectID  = objIdx;
    m_DF_currentRowSelected = -1;
    for( int objIdx = 0 ; objIdx < m_simMGR->dataInterface()->objectCount() ; objIdx++ ) {
        const SensorDataInterface::Variable *obj    = m_simMGR->dataInterface()->object(objIdx);
        m_varsBackup.append(*obj);
    }
    updateFieldSettingWidget(objIdx);
    updateRulesTable(objIdx);
    on_table_rules_cellClicked(0,0);
    ui->group_mainConfig->setEnabled(false);
    ui->group_displayConfig->setEnabled(false);
    ui->combo_gc_protocolType->setVisible(false);
    ui->label_11->setVisible(false);
    ui->label_15->setVisible(false);
    return true;
}

void SimulatorRuleManagerWidget::on_table_rules_cellClicked(int row, int column)
{
    Q_UNUSED(column);
    ui->lbl_sr_currentRow->setText(QString::number(row+1));
    if( ui->table_rules->rowCount() <= row )
        return ;

    const int objIdx   = ui->table_rules->item(row,0)->data(Qt::UserRole+1).toInt();
    const SimulatorRuleManager::RuleItem ruleItm = m_rulesBackup.value(objIdx).at(row);
    ui->combo_sr_ruleType->setCurrentIndex(ruleItm.m_type);
    on_combo_sr_ruleType_currentIndexChanged(ruleItm.m_type);

    if( ui->widget_sr_fixedVal->isVisible() ) {
        VariableType varType = m_varsBackup.at(objIdx).type();
        if( varType==VariableType::INT_VT  || varType==VariableType::QUINT16_VT)
            ui->spin_sr_fixedValue->setValue(ruleItm.m_fixedValue.toInt());
        else if( varType==VariableType::DOUBLE_VT )
            ui->dspin_sr_fixedValue->setValue(ruleItm.m_fixedValue.toDouble());
        else if( varType==VariableType::BOOL_VT )
            ui->check_sr_fixedValue->setChecked(ruleItm.m_fixedValue.toBool());
        else if( varType == VariableType::STRING_VT )
            ui->line_sr_fixedValue->setText(ruleItm.m_fixedValue.toString());
    }
    else {
        ui->spin_sr_fromRange->setValue(ruleItm.m_rangeValue.first);
        ui->spin_sr_toRange->setValue(ruleItm.m_rangeValue.second);
    }
    ui->spin_sr_tickCount->setValue(ruleItm.m_tickCount);
}

void SimulatorRuleManagerWidget::on_btn_sr_apply_clicked()
{
    const int objIdx        = m_DF_currentObjectID;
    const int currentRule   = ui->table_rules->currentRow();
    if( currentRule < 0 || currentRule >= ui->table_rules->rowCount() )
        return ;
    SimulatorRuleManager::RuleItem* rule    = &m_rulesBackup[objIdx][currentRule];
    rule->m_type   = (SimulatorRuleManager::RuleType) ui->combo_sr_ruleType->currentIndex();
    if( rule->m_type == SimulatorRuleManager::FIXED_VALUE_RT ) {
        VariableType varType = m_varsBackup.at(objIdx).type();
        if( varType == VariableType::INT_VT || varType == VariableType::QUINT16_VT )
            rule->m_fixedValue.setValue<int>(ui->spin_sr_fixedValue->value());
        else if( varType == VariableType::DOUBLE_VT )
            rule->m_fixedValue.setValue<double>(ui->dspin_sr_fixedValue->value());
        else if( varType == VariableType::BOOL_VT )
            rule->m_fixedValue.setValue<bool>(ui->check_sr_fixedValue->isChecked());
        else if( varType == VariableType::STRING_VT )
            rule->m_fixedValue.setValue<QByteArray>(ui->line_sr_fixedValue->text().toUtf8());
    }
    else {
        rule->m_rangeValue.first    = ui->spin_sr_fromRange->value();
        rule->m_rangeValue.second   = ui->spin_sr_toRange->value();
    }
    rule->m_tickCount   = ui->spin_sr_tickCount->value();
    updateRulesTable(objIdx);
}

void SimulatorRuleManagerWidget::on_btn_sr_add_clicked()
{
    const int objIdx        = m_DF_currentObjectID;
    QVariant fixedVal;
    QPair<int,int> rangeVal;
    if( ui->combo_sr_ruleType->currentIndex() == SimulatorRuleManager::FIXED_VALUE_RT ) {
        VariableType varType = m_varsBackup.at(objIdx).type();
        if( varType == VariableType::INT_VT || varType == VariableType::QUINT16_VT )
            fixedVal.setValue<int>(ui->spin_sr_fixedValue->value());
        else if( varType == VariableType::DOUBLE_VT )
            fixedVal.setValue<double>(ui->dspin_sr_fixedValue->value());
        else if( varType == VariableType::BOOL_VT )
            fixedVal.setValue<bool>(ui->check_sr_fixedValue->isChecked());
        else if( varType == VariableType::STRING_VT )
            fixedVal.setValue<QByteArray>(ui->line_sr_fixedValue->text().toUtf8());
    }
    else {
        rangeVal.first    = ui->spin_sr_fromRange->value();
        rangeVal.second   = ui->spin_sr_toRange->value();
    }

    SimulatorRuleManager::RuleItem rule((SimulatorRuleManager::RuleType) ui->combo_sr_ruleType->currentIndex()
                                        ,objIdx,fixedVal,rangeVal,ui->spin_sr_tickCount->value());

    m_rulesBackup[objIdx].append(rule);
    updateRulesTable(objIdx);
}

void SimulatorRuleManagerWidget::on_btn_sr_delete_clicked()
{
    const int objIdx        = m_DF_currentObjectID;
    if( ui->table_rules->currentRow() >= 0 && m_rulesBackup.contains(objIdx) && m_rulesBackup[objIdx].count() > ui->table_rules->currentRow() ) {
        m_rulesBackup[objIdx].removeAt(ui->table_rules->currentRow());
        updateRulesTable(objIdx);
    }
}

void SimulatorRuleManagerWidget::on_combo_sr_ruleType_currentIndexChanged(int index)
{
    ui->widget_sr_fixedVal->setVisible(index==SimulatorRuleManager::FIXED_VALUE_RT);
    ui->widget_sr_rangeVal->setVisible(index==SimulatorRuleManager::BETWEEN_RANGE_RT);
    if( index==SimulatorRuleManager::FIXED_VALUE_RT ) {
        VariableType varType = m_varsBackup.at(m_DF_currentObjectID).type();
        ui->spin_sr_fixedValue->setVisible(varType==VariableType::INT_VT||varType==VariableType::QUINT16_VT);
        ui->dspin_sr_fixedValue->setVisible(varType==VariableType::DOUBLE_VT);
        ui->line_sr_fixedValue->setVisible(varType==VariableType::STRING_VT);
        ui->check_sr_fixedValue->setVisible(varType==VariableType::BOOL_VT);
    }
}

void SimulatorRuleManagerWidget::updateRulesTable(int objectIdx)
{
    while( ui->table_rules->rowCount() )
        ui->table_rules->removeRow(0);
    if( objectIdx < 0 || objectIdx >= m_rulesBackup.count() )
        return ;

    QList<SimulatorRuleManager::RuleItem> rules    = m_rulesBackup.value(objectIdx);
    int tmp_int;
    double tmp_double;
    int rowCount    = ui->table_rules->rowCount();
    for( int ruleIdx = 0 ; ruleIdx < rules.count() ; ruleIdx++ ) {
        QTableWidgetItem *typeItm       = new QTableWidgetItem;
        QTableWidgetItem *fixedValItm   = new QTableWidgetItem;
        QTableWidgetItem *rangeValItm   = new QTableWidgetItem;
        QTableWidgetItem *tickCntItm    = new QTableWidgetItem;
        QTableWidgetItem *statusItm     = new QTableWidgetItem;
        VariableType varType = m_varsBackup.at(objectIdx).type();
        bool validData  = true;

        typeItm->setText(((SimulatorRuleManager::RuleItem)rules[ruleIdx]).typeToString());
        typeItm->setData(Qt::UserRole+1,objectIdx);
        if( rules[ruleIdx].m_type==SimulatorRuleManager::FIXED_VALUE_RT ) {
            if( varType == VariableType::INT_VT || varType == VariableType::QUINT16_VT ) {
                tmp_int = rules[ruleIdx].m_fixedValue.toInt();
                fixedValItm->setText(QString::number(tmp_int));
                if( !betweenRange(ui->spin_rangeFrom->value(),ui->spin_rangeTo->value(),tmp_int) )
                    validData   = false;
            }
            else if( varType == VariableType::BOOL_VT )
                fixedValItm->setText(rules[ruleIdx].m_fixedValue.toBool()?"true":"false");
            else if( varType == VariableType::DOUBLE_VT ) {
                tmp_double  = rules[ruleIdx].m_fixedValue.toDouble();
                fixedValItm->setText(QString::number(tmp_double,'.',3));
                if( !betweenRange(ui->spin_rangeFrom->value(),ui->spin_rangeTo->value(),tmp_double) )
                    validData   = false;
            }
            else if( varType == VariableType::STRING_VT ) {
                fixedValItm->setText(rules[ruleIdx].m_fixedValue.toByteArray());
            }
            rangeValItm->setText("---");
        }
        else {
            fixedValItm->setText("---");
            rangeValItm->setText(QString("From %1,To %2").arg(rules[ruleIdx].m_rangeValue.first).arg(rules[ruleIdx].m_rangeValue.second));
            if( !betweenRange(ui->spin_rangeFrom->value(),ui->spin_rangeTo->value(),rules[ruleIdx].m_rangeValue.first)
                    || !betweenRange(ui->spin_rangeFrom->value(),ui->spin_rangeTo->value(),rules[ruleIdx].m_rangeValue.second) )
                validData   = false;
        }
        tickCntItm->setText(QString::number(rules[ruleIdx].m_tickCount));

        statusItm->setText(validData?"Valid Range":"Invalid Range");
        statusItm->setBackground(QBrush(QColor(validData?"green":"red")));
        rowCount    = ui->table_rules->rowCount();
        ui->table_rules->insertRow(rowCount);
        ui->table_rules->setItem(rowCount,0,typeItm);
        ui->table_rules->setItem(rowCount,1,fixedValItm);
        ui->table_rules->setItem(rowCount,2,rangeValItm);
        ui->table_rules->setItem(rowCount,3,tickCntItm);
        ui->table_rules->setItem(rowCount,4,statusItm);

    }
}

void SimulatorRuleManagerWidget::updateFieldSettingWidget(int objectIdx)
{
    double tmp;
    const SensorVar *var    = m_varsBackup.count() <= objectIdx || objectIdx < 0 ? new VAR_TO_INPUT(tmp,SensorDataInterface::Variable::Option()) : &m_varsBackup.at(objectIdx);
    ui->line_dataID->setText(QString::number(var->opt.m_dataID,16).rightJustified(2,'0'));
    ui->line_fName->setText(var->m_name);
    ui->spin_byteCnt->setValue(var->opt.m_byteCount);
    int factorIdx   = log10(var->opt.m_factor);
    ui->combo_factor->setCurrentIndex(factorIdx);
    ui->spin_byteCnt->setValue(var->opt.m_byteCount);
    int trInterIdex = 0;
    while((var->opt.m_transmitInterval/(20*pow(2,trInterIdex)))>1)
        trInterIdex++;
    ui->combo_transmitInterval->setCurrentIndex(trInterIdex);
    ui->line_unitName->setText(var->opt.m_unitName);
    ui->spin_unitDivider->setValue(var->opt.m_unitDivider);
    ui->spin_rangeFrom->setValue(var->opt.m_defaultRange.first);
    ui->spin_rangeTo->setValue(var->opt.m_defaultRange.second);

    if( m_varsBackup.count() <= objectIdx || objectIdx < 0 )
        delete var;
}

void SimulatorRuleManagerWidget::addRowToRequestTable(quint16 eqId, quint8 dataId, quint8 protocol, int rowIdx)
{
    if( rowIdx >= ui->table_rf_fields->rowCount() || rowIdx < 0 ) {
        QTableWidgetItem *itm_eqID      = new QTableWidgetItem;
        QTableWidgetItem *itm_moduleName= new QTableWidgetItem;
        QTableWidgetItem *itm_dataID    = new QTableWidgetItem;
        QTableWidgetItem *itm_dataName  = new QTableWidgetItem;
        QTableWidgetItem *itm_protocol  = new QTableWidgetItem;

        itm_eqID->setText("0x"+QString::number(eqId,16).rightJustified(4,'0'));
        itm_eqID->setData(Qt::UserRole+1,eqId);
        bool v;
        QString s;
        quint16 mId;
        std::tie(v,s,mId) = app()->getModuleNameFromEquipmentID(eqId);
        itm_moduleName->setText(s);
        itm_dataID->setText("0x"+QString::number(dataId,16).rightJustified(2,'0'));
        itm_dataID->setData(Qt::UserRole+1,dataId);
        std::tie(v,s) = app()->getDataNameFromDataID(eqId,dataId);
        itm_dataName->setText(s);
        itm_protocol->setText(protocol==0?"Repetitive":"Periodic");
        itm_protocol->setData(Qt::UserRole+1,protocol);

        int rowCnt_tableRF  = ui->table_rf_fields->rowCount();
        ui->table_rf_fields->insertRow(rowCnt_tableRF);
        ui->table_rf_fields->setItem(rowCnt_tableRF,0,itm_eqID);
        ui->table_rf_fields->setItem(rowCnt_tableRF,1,itm_moduleName);
        ui->table_rf_fields->setItem(rowCnt_tableRF,2,itm_dataID);
        ui->table_rf_fields->setItem(rowCnt_tableRF,3,itm_dataName);
        ui->table_rf_fields->setItem(rowCnt_tableRF,4,itm_protocol);
    }
    else {
        ui->table_rf_fields->item(rowIdx,0)->setText("0x"+QString::number(eqId,16).rightJustified(4,'0'));
        ui->table_rf_fields->item(rowIdx,0)->setData(Qt::UserRole+1,eqId);
        QString s;
        bool v;
        quint16 mId;
        std::tie(v,s,mId)   = app()->getModuleNameFromEquipmentID(eqId);
        ui->table_rf_fields->item(rowIdx,1)->setText(s);
        ui->table_rf_fields->item(rowIdx,2)->setText("0x"+QString::number(dataId,16).rightJustified(2,'0'));
        ui->table_rf_fields->item(rowIdx,2)->setData(Qt::UserRole+1,dataId);
        std::tie(v,s)   = app()->getDataNameFromDataID(eqId,dataId);
        ui->table_rf_fields->item(rowIdx,3)->setText(s);
        ui->table_rf_fields->item(rowIdx,4)->setText(protocol==0?"Repetitive":"Periodic");
        ui->table_rf_fields->item(rowIdx,4)->setData(Qt::UserRole+1,protocol);
    }
}

void SimulatorRuleManagerWidget::updateFieldsTable()
{
    int checkRowIdx = 0;
    for( int objIdx = 0 ; objIdx < m_varsBackup.count() ; objIdx++ ) {
        const SensorDataInterface::Variable *obj    = &m_varsBackup[objIdx];
        if( obj->opt.m_type == SensorDataInterface::Variable::LOCAL_VAR && !obj->opt.m_isPhysicalOutput ) {
            int rowCnt  = ui->table_dynamicFields->rowCount();
            if( checkRowIdx >= rowCnt ) {
                QTableWidgetItem *twi_dataId    = new QTableWidgetItem;
                QTableWidgetItem *twi_name      = new QTableWidgetItem;
                twi_dataId->setText(QString("0x%1").arg(QString::number(obj->opt.m_dataID,16).rightJustified(2,'0')));
                twi_dataId->setData(Qt::UserRole+1,obj->opt.m_dataID);
                twi_name->setText(obj->m_name);

                QWidget *widgetLayout       = new QWidget();
                QHBoxLayout *actionLayout   = new QHBoxLayout;
                QPushButton *btn_modify     = new QPushButton("Modify");
                QPushButton *btn_remove     = new QPushButton("Remove");
                widgetLayout->setMaximumWidth(160);
                actionLayout->addSpacing(2);
                actionLayout->setMargin(0);
                btn_modify->setIcon(QFontIcon::icon(0xf304,QColor("white")));
                btn_remove->setIcon(QFontIcon::icon(0xf068,QColor("white")));
                btn_modify->setMinimumSize(QSize(75,28));
                btn_modify->setMaximumSize(btn_modify->minimumSize());
                btn_remove->setMinimumSize(btn_modify->minimumSize());
                btn_remove->setMaximumSize(btn_modify->minimumSize());
                btn_modify->setStyleSheet("QPushButton{border-radius:12;}");
                btn_remove->setStyleSheet("QPushButton{color: white; border-color: red;background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 rgba(255, 172, 172, 255), stop:1 rgba(255, 0, 0, 255));border-radius:12;}QPushButton:hover{background-color: rgb(255, 78, 81);}QPushButton:pressed{background-color:  qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 rgba(255, 0, 0, 255) , stop:1 rgba(255, 172, 172, 255));}");
                actionLayout->addWidget(btn_modify);
                actionLayout->addWidget(btn_remove);
                widgetLayout->setLayout(actionLayout);


                connect(btn_modify,&QPushButton::clicked,this,[=](bool checked){
                    Q_UNUSED(checked)
                    ui->stack_switchDyanmicFields->setCurrentIndex(1);
                    ui->widget_controll->setEnabled(false);
                    m_DF_currentObjectID  = objIdx;
                    m_DF_currentRowSelected = rowCnt;
                    updateFieldSettingWidget(objIdx);
                    updateRulesTable(objIdx);
                    on_table_rules_cellClicked(0,0);
                });

                connect(btn_remove,&QPushButton::clicked,this,[=](bool checked){
                    Q_UNUSED(checked)
                    ui->table_dynamicFields->hideRow(rowCnt);
                });

                ui->table_dynamicFields->insertRow(rowCnt);
                ui->table_dynamicFields->setItem(rowCnt,0,twi_name);
                ui->table_dynamicFields->setItem(rowCnt,1,twi_dataId);
                ui->table_dynamicFields->setCellWidget(rowCnt,2,widgetLayout);
            }
            else {
                ui->table_dynamicFields->item(checkRowIdx,0)->setText(obj->m_name);
                ui->table_dynamicFields->item(checkRowIdx,1)->setText(QString("0x%1").arg(QString::number(obj->opt.m_dataID,16).rightJustified(2,'0')));
                ui->table_dynamicFields->item(checkRowIdx,1)->setData(Qt::UserRole+1,obj->opt.m_dataID);
            }

            checkRowIdx ++;
        }
    }
}

quint8 SimulatorRuleManagerWidget::getDataIDFromUI()
{
    quint8 dataID    = 0;
    if( ui->line_dataID->text().length() == 2 )
        dataID  = (quint8) QByteArray::fromHex(ui->line_dataID->text().toUtf8()).at(0);
    return dataID;
}

void SimulatorRuleManagerWidget::on_btn_update_clicked()
{
    QString postfixName = QInputDialog::getText(this,"Save Config","please select idenfity name for saving rules",
                                                QLineEdit::Normal,app()->getInterface(m_moduleID).get()->extraConfigFilename());
    if( postfixName.length() ) {
        const bool simState = m_simMGR->isStarted();
        m_simMGR->stop();
        m_simMGR->clearRule();
        SensorDataInterface* data = m_simMGR->dataInterface();
        //    for( int i = data->objectCount()-1 ; i >= data->fixedFieldCount() ; i-- )
        //        data->removeObject(i);
        for( int i = data->objectCount()-1 ; i >= 0 ; i-- )
            if( data->object(i)->opt.m_type == SensorDataInterface::Variable::REQ_PERIODIC_VAR ||
                    data->object(i)->opt.m_type == SensorDataInterface::Variable::REQ_REPETIVIVE_VAR || data->object(i)->opt.m_type == SensorVar::LOCAL_VAR )
                data->removeObject(i);

        int rowIdx  = 0;
        for( int objIdx = 0 ; objIdx < m_varsBackup.count() ; objIdx++ ) {
            if( m_varsBackup.at(objIdx).opt.m_type == SensorVar::LOCAL_VAR ) {
                if( !ui->table_dynamicFields->isRowHidden(rowIdx) ) {
                    FieldParam_SDataInterface fieldValue;
                    fieldValue.label        = m_varsBackup.at(objIdx).m_name;
                    fieldValue.dataID       = m_varsBackup.at(objIdx).opt.m_dataID;
                    fieldValue.factor       = m_varsBackup.at(objIdx).opt.m_factor;
                    fieldValue.byteCnt      = m_varsBackup.at(objIdx).opt.m_byteCount;
                    fieldValue.rangeFrom    = m_varsBackup.at(objIdx).opt.m_defaultRange.first;
                    fieldValue.rangeTo      = m_varsBackup.at(objIdx).opt.m_defaultRange.second;
                    fieldValue.unitName     = m_varsBackup.at(objIdx).opt.m_unitName;
                    fieldValue.unitDiv      = m_varsBackup.at(objIdx).opt.m_unitDivider;
                    fieldValue.varType      = m_varsBackup.at(objIdx).type();
                    fieldValue.transmitInterval = m_varsBackup.at(objIdx).opt.m_transmitInterval;

                    if( fieldValue.factor == 0 )
                        fieldValue.factor   = 1;
                    if( fieldValue.transmitInterval == 0 )
                        fieldValue.transmitInterval = ui->combo_transmitInterval->itemText(0).toInt();
                    app()->getInterface(m_moduleID).get()->appendDynamicFieldFromObject(fieldValue);
                }
                rowIdx++;
            }
        }

        foreach( int objIdx , m_rulesBackup.keys() ) {
            for( int rIdx = 0 ; rIdx < m_rulesBackup[objIdx].count() ; rIdx++ ) {
                if( m_rulesBackup[objIdx][rIdx].m_type == SimulatorRuleManager::FIXED_VALUE_RT )
                    m_simMGR->setRule(objIdx,m_rulesBackup[objIdx][rIdx].m_fixedValue,m_rulesBackup[objIdx][rIdx].m_tickCount);
                else
                    m_simMGR->setRule(objIdx,m_rulesBackup[objIdx][rIdx].m_rangeValue,m_rulesBackup[objIdx][rIdx].m_tickCount);

            }
        }
        m_simMGR->setProtocol((MSGProtocolType) ui->combo_gc_protocolType->currentIndex());
        for( int idx = 0 ; idx < ui->table_rf_fields->rowCount() ; idx++ ) {
            const quint16 eqId  = ui->table_rf_fields->item(idx,0)->data(Qt::UserRole+1).toUInt();
            const quint8 dId    = ui->table_rf_fields->item(idx,2)->data(Qt::UserRole+1).toUInt();

            SensorVar::StoreType stype  = ui->table_rf_fields->item(idx,4)->data(Qt::UserRole+1).toInt() == 0 ?
                        SensorDataInterface::Variable::REQ_REPETIVIVE_VAR : SensorDataInterface::Variable::REQ_PERIODIC_VAR;
            data->addForeignObject(eqId,dId,stype);
        }
        data->commitObjects();
        data->fixedPropertyRefrence();


        app()->getInterface(m_moduleID).get()->setExtraConfigFilename(postfixName);
        app()->getInterface(m_moduleID).get()->saveConfigToFile(postfixName);

        if( simState )
            m_simMGR->start();
    }
    accept();
}

void SimulatorRuleManagerWidget::on_btn_clear_clicked()
{
    m_rulesBackup.clear();
    m_varsBackup.clear();
}

void SimulatorRuleManagerWidget::on_btn_load_clicked()
{
    bool ok = false;
    QString selectedRuleTitle   = QInputDialog::getItem(this,"Load Config","please select one of identify rules name from list",app()->getInterface(m_moduleID).get()->availableConfigFiles(),0,false,&ok);
    if( ok ) {
        ok  = app()->getInterface(m_moduleID).get()->loadConfigFromFile(selectedRuleTitle);
        if( ok ) {
//            m_notifDialog->setNotification("Load Config","simulator load from file successfully",QPixmap(":/image/res/images/extra/signal.png"),QtMFW::successed,3000);
            init(m_simMGR,m_moduleID);
        }
//        else
//            m_notifDialog->setNotification("Load Config","Failed to load selected config",QPixmap(":/image/res/images/extra/signal.png"),QtMFW::failed,3000);
    }
}

void SimulatorRuleManagerWidget::on_btn_rf_addDataID_clicked()
{
    bool comboEQID_changed  = false;
    if( ui->combo_rf_eqID->itemText(ui->combo_rf_eqID->currentIndex()) != ui->combo_rf_eqID->currentText() || ui->combo_rf_eqID->currentIndex() < 0 )
        comboEQID_changed   = true;
    const quint16 eqID  = comboEQID_changed ? ui->combo_rf_eqID->currentText().mid(2).toUtf8().toUInt(nullptr,16)
                                            : ui->combo_rf_eqID->currentData().toInt();
    const quint8 dataId = (quint8) QByteArray::fromHex(ui->line_rf_dataID->text().mid(2).toUtf8()).at(0);

    addRowToRequestTable(eqID,dataId,ui->combo_rf_protocolType->currentIndex(),-1);
}

void SimulatorRuleManagerWidget::on_table_rf_fields_cellClicked(int row, int column)
{
    Q_UNUSED(column);
    m_RF_currentRowSelected = row;
    if( row >= 0 ) {
        const quint16 eqID  = ui->table_rf_fields->item(row,0)->text().toUtf8().toUInt(nullptr,16);
        bool eqFound        = false;
        for( int idx = 0 ; idx < ui->combo_rf_eqID->count() ; idx++ ) {
            if( ui->combo_rf_eqID->itemData(idx) == eqID ) {
                ui->combo_rf_eqID->setCurrentIndex(idx);
                eqFound = true;
                break;
            }
        }

        if( !eqFound )
            ui->combo_rf_eqID->setCurrentText(ui->table_rf_fields->item(row,0)->text());
        ui->line_rf_dataID->setText(ui->table_rf_fields->item(row,2)->text());
        ui->combo_rf_protocolType->setCurrentIndex(ui->table_rf_fields->item(row,4)->data(Qt::UserRole+1).toInt());
    }
}

void SimulatorRuleManagerWidget::on_btn_rf_modifyDataID_clicked()
{
    bool comboEQID_changed  = false;
    if( ui->combo_rf_eqID->itemText(ui->combo_rf_eqID->currentIndex()) != ui->combo_rf_eqID->currentText() || ui->combo_rf_eqID->currentIndex() < 0 )
        comboEQID_changed   = true;
    const quint16 eqID  = comboEQID_changed ? ui->combo_rf_eqID->currentText().mid(2).toUtf8().toUInt(nullptr,16)
                                            : ui->combo_rf_eqID->currentData().toInt();
    const quint8 dataId = (quint8) QByteArray::fromHex(ui->line_rf_dataID->text().mid(2).toUtf8()).at(0);

    if( m_RF_currentRowSelected >= 0 )
        addRowToRequestTable(eqID,dataId,ui->combo_rf_protocolType->currentIndex(),m_RF_currentRowSelected);
//    else
//        m_notifDialog->setNotification("Modify Request Data","Item not selected",QPixmap(":/image/res/images/extra/signal.png"),QtMFW::failed,2000);

}

void SimulatorRuleManagerWidget::on_table_rf_fields_itemSelectionChanged()
{
    if( ui->table_rf_fields->selectedItems().count() <= 0 )
        m_RF_currentRowSelected = -1;
    on_table_rf_fields_cellClicked(m_RF_currentRowSelected,0);
}

void SimulatorRuleManagerWidget::on_btn_rf_rmDataID_clicked()
{
    if( ui->table_rf_fields->rowCount() > m_RF_currentRowSelected && m_RF_currentRowSelected >= 0 )
        ui->table_rf_fields->removeRow(m_RF_currentRowSelected);
}


void SimulatorRuleManagerWidget::on_btn_addField_clicked()
{
    SensorVar var;
    var.opt         = SensorVar::Option();
    var.m_typeId    = VariableType::DOUBLE_VT;
    m_varsBackup.append(var);
    m_DF_currentObjectID    = m_varsBackup.count()-1;
    m_DF_currentRowSelected = ui->table_dynamicFields->rowCount();
    updateFieldSettingWidget(m_DF_currentObjectID);
    updateRulesTable(m_DF_currentObjectID);
    on_table_rules_cellClicked(0,0);
    ui->combo_sr_ruleType->setCurrentIndex(0);
    on_combo_sr_ruleType_currentIndexChanged(0);
    ui->stack_switchDyanmicFields->setCurrentIndex(1);
    ui->widget_controll->setEnabled(false);
}

void SimulatorRuleManagerWidget::on_btn_updateFieldSetting_clicked()
{

    if( m_execFromConfigFields ) {
        const bool simState = m_simMGR->isStarted();
        m_simMGR->stop();

        m_simMGR->clearRule(m_DF_currentObjectID);
        for( int rIdx = 0 ; rIdx < m_rulesBackup[m_DF_currentObjectID].count() ; rIdx++ ) {
            if( m_rulesBackup[m_DF_currentObjectID][rIdx].m_type == SimulatorRuleManager::FIXED_VALUE_RT )
                m_simMGR->setRule(m_DF_currentObjectID,m_rulesBackup[m_DF_currentObjectID][rIdx].m_fixedValue,m_rulesBackup[m_DF_currentObjectID][rIdx].m_tickCount);
            else
                m_simMGR->setRule(m_DF_currentObjectID,m_rulesBackup[m_DF_currentObjectID][rIdx].m_rangeValue,m_rulesBackup[m_DF_currentObjectID][rIdx].m_tickCount);

        }

        QString postfixName = app()->getInterface(m_moduleID).get()->extraConfigFilename();
        if( postfixName.length() )
            app()->getInterface(m_moduleID).get()->saveConfigToFile(postfixName);

        if( simState )
            m_simMGR->start();
        accept();
    }
    else {
        SensorVar* var  = &m_varsBackup[m_DF_currentObjectID];
        var->m_name     = ui->line_fName->text();
        var->opt.m_type = SensorVar::LOCAL_VAR;
        var->opt.m_dataID           = getDataIDFromUI();
        var->m_typeId               = var->opt.m_dataID >= 0x90 && var->opt.m_dataID <= 0x99 ? VariableType::STRING_VT : var->m_typeId;
        var->m_typename             = var->m_typeId == VariableType::STRING_VT ? typeid (QByteArray).name() : typeid (double).name();
        var->opt.m_byteCount        = ui->spin_byteCnt->value();
        var->opt.m_factor           = ui->combo_factor->currentText().toInt();
        var->opt.m_byteCount        = ui->spin_byteCnt->value();
        var->opt.m_transmitInterval = ui->combo_transmitInterval->currentText().toInt();
        var->opt.m_unitName         = ui->line_unitName->text();
        var->opt.m_unitDivider      = ui->spin_unitDivider->value();
        var->opt.m_defaultRange.first   = ui->spin_rangeFrom->value();
        var->opt.m_defaultRange.second  = ui->spin_rangeTo->value();
        if( var->opt.m_factor == 0 )
            var->opt.m_factor   = 1;
        if( var->opt.m_transmitInterval == 0 )
            var->opt.m_transmitInterval = ui->combo_transmitInterval->itemText(0).toInt();
        ui->stack_switchDyanmicFields->setCurrentIndex(0);
        ui->widget_controll->setEnabled(true);
        updateFieldsTable();
    }
}

void SimulatorRuleManagerWidget::on_btn_cancelSavingField_clicked()
{
    if( m_execFromConfigFields )
        reject();
    else {
        ui->widget_controll->setEnabled(true);
        ui->stack_switchDyanmicFields->setCurrentIndex(0);
        updateFieldsTable();
        if( m_varsBackup[m_DF_currentObjectID].m_name.length() <= 0 )
            ui->table_dynamicFields->hideRow(m_DF_currentRowSelected);
    }
}

void SimulatorRuleManagerWidget::on_btn_import_clicked()
{
    QString importFilename  = QFileDialog::getOpenFileName(this,"Module Setting","","Config (*.json);;");
    if( importFilename.length() ) {
        QFile mFile;
        QFileInfo mFInfo(importFilename);
        QString sourceFname = mFInfo.fileName();
        sourceFname = sourceFname.left(sourceFname.length()-5);
        QString destFname   = sourceFname;
        QStringList avFiles = app()->getInterface(m_moduleID)->availableConfigFiles();
        int cnt = 1;
        while(avFiles.contains(destFname))
            destFname   = QString("%1 (%2)").arg(sourceFname).arg(cnt++);

        QString newDest = QString("%1%2/%3.json").arg(app()->path().interfaceSensorDataPath).arg(m_simMGR->dataInterface()->uniqueID()).arg(destFname);
        bool ok = mFile.copy(importFilename,newDest);
        if( ok ) {
//            m_notifDialog->setNotification("Import Configuration",QString("import configuration with name %1 success.").arg(destFname),QPixmap(":/image/res/images/extra/signal.png"),QtMFW::successed,2000);

            ok  = app()->getInterface(m_moduleID).get()->loadConfigFromFile(newDest);
            if( ok ) {
                init(m_simMGR,m_moduleID);
            }
        }
//        else
//            m_notifDialog->setNotification("Import Configuration",QString("import configuration fail.").arg(destFname),QPixmap(":/image/res/images/extra/signal.png"),QtMFW::failed,2000);
    }
}

void SimulatorRuleManagerWidget::on_btn_export_clicked()
{
    QString exportFilename  = QFileDialog::getSaveFileName(this,"Export Configuration","","Config (*.json);;");
    if( exportFilename.length() ) {
        QFile mFile;
        QString sourcePath  = QString("%1%2/%3.json").arg(app()->path().interfaceSensorDataPath).arg(m_simMGR->dataInterface()->uniqueID())
                .arg(app()->getInterface(m_moduleID).get()->extraConfigFilename());
        bool ok = mFile.copy(sourcePath,exportFilename);
//        if( ok )
//            m_notifDialog->setNotification("Export Configuration",QString("Export configuration success."),QPixmap(":/image/res/images/extra/signal.png"),QtMFW::successed,2000);
//        else
//            m_notifDialog->setNotification("Export Configuration",QString("Export configuration fail."),QPixmap(":/image/res/images/extra/signal.png"),QtMFW::failed,2000);

    }
}

void SimulatorRuleManagerWidget::on_tabWidget_currentChanged(int index)
{
    if( index == 1 && !ui->widget_controll->isEnabled() )
        ui->tabWidget->setCurrentIndex(0);
}
