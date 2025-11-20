#include "serialsettingwidget.h"
#include "ui_serialsettingwidget.h"
#include "communication/rs422_interface.h"
#include "QButtonGroup"
#include <QtGlobal>
#include "qfonticon.h"
#include "simulatorrulemanagerwidget.h"
#include <QFileDialog>

SerialSettingWidget::SerialSettingWidget(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SerialSettingWidget)
{
    ui->setupUi(this);
    QFont font;
    font.setFamily("Font Awesome 5 Free Solid");
    font.setPixelSize(14);
    ui->btn_refreshPort->setFont(font);
    ui->btn_refreshPort->setText("\uf2ea");
    ui->btn_interfaceSetting->setIcon(QFontIcon::icon(0xf013,QColor("white")));
//    ui->btn_loadExtConfig->setIcon(QFontIcon::icon(0xf067,QColor("white")));

    ui->groupBox_2->setVisible(false);
    on_btn_refreshPort_clicked();
}

SerialSettingWidget::~SerialSettingWidget()
{
    delete ui;
}

bool SerialSettingWidget::arinc429()
{
    return ui->check_arinc429->isChecked();
}

Module::ConnectionMode SerialSettingWidget::getConnectionMode()
{
    return  ui->check_serial->isChecked() ? Module::PHYSICAL_CONNECTED_MCM : Module::DISCONNECTED_MCM;
}

void SerialSettingWidget::setInterface(RS422_Interface *interface) {
    m_interface = interface;
    ui->line_extConfigTitle->setText(m_interface->extraConfigFilename());
    m_serialConfig  = app()->settings()->serial.getSerialConfig((Module::AV_Modules) m_interface->moduleId());
    for( int idx = 0 ; idx < ui->combo_comPort->count() ; idx++ ) {
        if( ui->combo_comPort->itemText(idx) == m_serialConfig.portName )
            ui->combo_comPort->setCurrentIndex(idx);
    }

    for( int idx = 0 ; idx < ui->combo_baudRate->count() ; idx++ ) {
        if( ui->combo_baudRate->itemText(idx).toUInt() == m_serialConfig.baudRate )
            ui->combo_baudRate->setCurrentIndex(idx);
    }

    ui->combo_parity->setCurrentIndex(m_serialConfig.parity);
    ui->combo_stopBits->setCurrentIndex(m_serialConfig.stopBit);
    ui->combo_dataBits->setCurrentIndex(m_serialConfig.dataBits-5);
    ui->combo_flowControl->setCurrentIndex(m_serialConfig.flowControl);
    ui->check_serial->setChecked(m_serialConfig.connMode==Module::DISCONNECTED_MCM?false:true);
//    ui->group_serialConfig->setEnabled(m_serialConfig.connMode==Module::DISCONNECTED_MCM?false:true);

}

void SerialSettingWidget::on_buttonBox_accepted()
{
    m_serialConfig.portName = ui->combo_comPort->currentText();
    m_serialConfig.parity   = ui->combo_parity->currentIndex();
    m_serialConfig.stopBit  = ui->combo_stopBits->currentIndex();
    m_serialConfig.baudRate = ui->combo_baudRate->currentText().toInt();
    m_serialConfig.dataBits = ui->combo_dataBits->currentIndex()+5;
    m_serialConfig.flowControl  = ui->combo_flowControl->currentIndex();
    m_serialConfig.connMode = getConnectionMode();
    app()->settings()->serial.setSerialConfig((Module::AV_Modules) m_interface->moduleId(),m_serialConfig);
}

void SerialSettingWidget::on_btn_refreshPort_clicked()
{
    ui->combo_comPort->clear();
    const QStringList avPorts   = RS422_Interface::availablePorts();
    int currComIdx  = -1;
    foreach( QString pName , avPorts ) {
        ui->combo_comPort->addItem(pName);
        if( m_serialConfig.portName == pName )
            currComIdx  = ui->combo_comPort->count()-1;
    }

    if( currComIdx >= 0 )
        ui->combo_comPort->setCurrentIndex(currComIdx);
}

void SerialSettingWidget::on_btn_interfaceSetting_clicked()
{
    m_interface->reloadConfig_lastFile();
    SimulatorRuleManagerWidget simulatorMGRWidget(this);
    simulatorMGRWidget.init(m_interface->simulatorRuleManager(),m_interface->moduleId());
    if( simulatorMGRWidget.exec() == QDialog::Accepted ) {

    }
    ui->line_extConfigTitle->setText(m_interface->extraConfigFilename());
}
