#include "selectequipmentiddialog.h"
#include "ui_selectequipmentiddialog.h"
#include "application.h"
#include <core/database.h>
#include <core/arinc429_interface.h>
#include <QCheckBox>
#include <QSettings>

const QList<quint8> SelectEquipmentIDDialog::transmitDataIdList = QList<quint8>() << 0x9c << 0x9d << 0x9e << 0x9f << 0x1c << 0x1d;

SelectEquipmentIDDialog::SelectEquipmentIDDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SelectEquipmentIDDialog)
{
    ui->setupUi(this);
//    m_setting = new QSettings("sapa","adc_tester",this);
    m_setting = new QSettings("config.ini",QSettings::IniFormat);
    const QMap<quint16,Arinc429::ArincModuleInfo> *modules   = &Arinc429::ARINC429_Interface::instance()->db()->equipmentIds();
    foreach( auto mInfo , modules->values() ) {
        ui->combo_selecteEQId->addItem(mInfo.name,mInfo.eqId);
    }
}

SelectEquipmentIDDialog::~SelectEquipmentIDDialog()
{
    delete ui;
}

std::tuple<QList<quint8>,QList<quint8>> SelectEquipmentIDDialog::selectedDataId()
{
    QList<quint8> rsvDataIdList,trDataIdList;
    for( int rIdx = 0 ; rIdx < ui->table_rsv_fields->rowCount() ; rIdx++ ) {
        if( qobject_cast<QCheckBox*>(ui->table_rsv_fields->cellWidget(rIdx,0))->isChecked() ) {
            rsvDataIdList.append(ui->table_rsv_fields->item(rIdx,1)->data(Qt::UserRole+1).toUInt());
            m_setting->setValue(QString("select_%1_%2").arg(ui->combo_selecteEQId->currentData().toUInt()).arg(ui->table_rsv_fields->item(rIdx,1)->data(Qt::UserRole+1).toUInt()),true);
        }
    }

    for( int rIdx = 0 ; rIdx < ui->table_tr_fields->rowCount() ; rIdx++ ) {
        if( qobject_cast<QCheckBox*>(ui->table_tr_fields->cellWidget(rIdx,0))->isChecked() ) {
            trDataIdList.append(ui->table_tr_fields->item(rIdx,1)->data(Qt::UserRole+1).toUInt());
            m_setting->setValue(QString("select_%1_%2").arg(ui->combo_selecteEQId->currentData().toUInt()).arg(ui->table_tr_fields->item(rIdx,1)->data(Qt::UserRole+1).toUInt()),true);
        }
    }



    return std::make_tuple(rsvDataIdList,trDataIdList);
}

void SelectEquipmentIDDialog::on_combo_selecteEQId_currentIndexChanged(int index)
{
    Q_UNUSED(index)
    const QMap<quint8, Arinc429::FieldInfo_Pair> *fields  = &Arinc429::ARINC429_Interface::instance()->db()->getEquipmentFields(ui->combo_selecteEQId->currentData().toUInt());

    while(ui->table_rsv_fields->rowCount())
        ui->table_rsv_fields->removeRow(0);

    while(ui->table_tr_fields->rowCount())
        ui->table_tr_fields->removeRow(0);

    foreach( quint8 dataId,fields->keys() ) {

        QTableWidgetItem *name_itm      = new QTableWidgetItem(nullptr);
        name_itm->setText((*fields)[dataId].first.name);
        name_itm->setData(Qt::UserRole+1,dataId);
        bool isTRFields = transmitDataIdList.contains(dataId);
        bool isChecked  = m_setting->value(QString("select_%1_%2").arg(ui->combo_selecteEQId->currentData().toUInt()).arg(dataId),false).toBool();
        QCheckBox *mCheckBox    = new QCheckBox(QString("0x%1,   0O%2").arg(QString::number(dataId,16)).arg(QString::number(dataId,8)));
        mCheckBox->setChecked(isChecked);
        int rowIdx  = isTRFields ? ui->table_tr_fields->rowCount() : ui->table_rsv_fields->rowCount();
        if( isTRFields ) {
            ui->table_tr_fields->insertRow(rowIdx);
            ui->table_tr_fields->setCellWidget(rowIdx,0,mCheckBox);
            ui->table_tr_fields->setItem(rowIdx,1,name_itm);
        }
        else {
            ui->table_rsv_fields->insertRow(rowIdx);
            ui->table_rsv_fields->setCellWidget(rowIdx,0,mCheckBox);
            ui->table_rsv_fields->setItem(rowIdx,1,name_itm);
        }

    }
}

void SelectEquipmentIDDialog::on_check_stateChanged(int arg1)
{
    for( int rIdx = 0 ; rIdx < ui->table_rsv_fields->rowCount() ; rIdx++ ) {
        qobject_cast<QCheckBox*>(ui->table_rsv_fields->cellWidget(rIdx,0))->setChecked(arg1);
    }
}
