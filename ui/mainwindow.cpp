#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "communication/rs422_interface.h"
#include "communication/adc_communication.h"
#include "QButtonGroup"
#include <QtGlobal>
#include "qfonticon.h"
#include "simulatorrulemanagerwidget.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QSpinBox>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    QFont font;
    font.setFamily("Font Awesome 5 Free Solid");
    font.setPixelSize(14);
    ui->btn_refreshPort->setFont(font);
    ui->btn_refreshPort->setText("\uf2ea");
    on_btn_refreshPort_clicked();

    m_timer = new QTimer(this);
    connect(m_timer,&QTimer::timeout,this,[=](){loop(0,0);});
    // m_timer->start(500);
    m_timer->start(5000);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::loop(int delay, quint8 counter) {

    if( !m_interface->m_serialPause ) {
        ui->txt_sndMessages->clear();
        const QList<SendPacketInformation::Msg> *msgList  = &m_interface->statusInformation(0).m_sendPacketInfo.m_messages;
        int cnt = msgList->count();
        int fetchCnt = cnt;
        if( fetchCnt > 5 )
            fetchCnt = 5;
        for( int mIdx = 0 ; mIdx < fetchCnt ; mIdx++ )
            ui->txt_sndMessages->append(msgList->at(cnt-mIdx-1).m_message.toHex()+"\n");
    }
}

void MainWindow::setInterface(RS422_Interface *interface) {
    m_interface = interface;
    m_communication = qobject_cast<ADC_communication*>(interface);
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

    connect(m_interface,SIGNAL(serialConnectionStateChanged(bool)),this,SLOT(serialConnectionStateChanged(bool)));

    ui->table_data->setColumnWidth(0,50);
    ui->table_data->setColumnWidth(1,180);
    ui->table_data->setColumnWidth(2,60);
    ui->table_data->setColumnWidth(3,220);
    ui->table_data->setColumnWidth(4,60);


    for( int objIdx = 0 ; objIdx < m_communication->sensorData()->objectCount() ; objIdx++ ) {
        SensorVar* sVar   = (SensorVar*) m_communication->sensorData()->object(objIdx);
        QTableWidgetItem *itm_dataId    = new QTableWidgetItem;
        QTableWidgetItem *itm_name      = new QTableWidgetItem;

        itm_dataId->setText("0x"+QString::number(sVar->opt.m_dataID,16));
        itm_name->setText(sVar->m_name);

        int currRow = ui->table_data->rowCount();
        ui->table_data->insertRow(currRow);
        ui->table_data->setItem(currRow,0,itm_dataId);
        ui->table_data->setItem(currRow,1,itm_name);

        if( sVar->m_typeId != BOOL_VT ) {
            QSpinBox *spin_factor = new QSpinBox;
            spin_factor->setMinimum(0);
            spin_factor->setMaximum(100);
            spin_factor->setValue(sVar->opt.m_factor);
            connect(spin_factor,QOverload<int>::of(&QSpinBox::valueChanged),this,[=](int v) {
                sVar->opt.m_factor  = v;
            });
            ui->table_data->setCellWidget(currRow,2,spin_factor);
        }

        QWidget *widget_changeValue = new QWidget;
        QHBoxLayout *layout_changeValue = new QHBoxLayout;
        layout_changeValue->setContentsMargins(0,0,0,0);
        layout_changeValue->setSpacing(10);
        widget_changeValue->setLayout(layout_changeValue);
        QLabel *lbl_changeValue = new QLabel();
        lbl_changeValue->setText("Value: "+QString(sVar->m_typeId ==BOOL_VT?"OK":"0"));
        lbl_changeValue->setSizePolicy(QSizePolicy::Maximum,QSizePolicy::Maximum);
        lbl_changeValue->setMinimumWidth(70);
        QSlider *slider_changeValue = new QSlider(Qt::Horizontal);
        slider_changeValue->setMinimum(sVar->opt.m_defaultRange.first);
        slider_changeValue->setMaximum(sVar->opt.m_defaultRange.second*(sVar->m_typeId!=BOOL_VT?10:1));
        slider_changeValue->setSizePolicy(QSizePolicy::MinimumExpanding,QSizePolicy::MinimumExpanding);
        connect(slider_changeValue,&QSlider::valueChanged,this,[=](int v){
            QString vStr;
            if( sVar->m_typeId == BOOL_VT ) {
                vStr    = v == 0 ? "OK" : "ERROR";
                sVar->opt.m_dynamicVar.setValue<bool>(v);
            }
            else {
                vStr    = QString::number(v);
                sVar->opt.m_dynamicVar.setValue<double>(v);
            }
            lbl_changeValue->setText(QString("Value: %1").arg(vStr));
        });

        layout_changeValue->addWidget(lbl_changeValue);
        layout_changeValue->addWidget(slider_changeValue);
        ui->table_data->setCellWidget(currRow,3,widget_changeValue);

        QCheckBox *visibleCheckbox = new QCheckBox();
        visibleCheckbox->setMaximumWidth(30);
        visibleCheckbox->setChecked(sVar->m_visible);
        connect(visibleCheckbox,&QCheckBox::stateChanged,this,[=](int s){
            sVar->m_visible = s;
        });
        ui->table_data->setCellWidget(currRow,4,visibleCheckbox);



    }

}

void MainWindow::serialConnectionStateChanged(bool status)
{
    if( status )
        setConnectionState(m_interface->connectionMode());
    else {
        setConnectionState(Module::DISCONNECTED_MCM);
        if( m_interface->portConfig().connMode != Module::DISCONNECTED_MCM )
            QMessageBox::critical(this,"Serial Error",m_interface->lastError());
    }
}

void MainWindow::on_btn_openPort_clicked()
{
    if( m_interface->isOpen() ) {
        m_interface->close();
        ui->btn_openPort->setText("Open");
        ui->btn_stopStartSend->setText("Start");
    }
    else {
        m_serialConfig.portName = ui->combo_comPort->currentText();
        m_serialConfig.parity   = ui->combo_parity->currentIndex();
        m_serialConfig.stopBit  = ui->combo_stopBits->currentIndex();
        m_serialConfig.baudRate = ui->combo_baudRate->currentText().toInt();
        m_serialConfig.dataBits = 8;
        m_serialConfig.flowControl  = 0;
        m_serialConfig.connMode = Module::ConnectionMode::SIMULATOR_CONNECTED_MCM;
        m_interface->m_serialPause  = true;
        app()->settings()->serial.setSerialConfig((Module::AV_Modules) m_interface->moduleId(),m_serialConfig);
        m_interface->setPortConfig(m_serialConfig);
        ui->btn_stopStartSend->setText("Start");
        ui->btn_openPort->setText("Close");
    }
}

void MainWindow::on_btn_refreshPort_clicked()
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


void MainWindow::setConnectionState(Module::ConnectionMode state)
{
    ui->lbl_connBlink->setStyleSheet(QString("border-radius: 6px;background-color: %1;").arg(state==Module::DISCONNECTED_MCM?"red":"green"));
}

void MainWindow::on_btn_updateDataConf_clicked()
{
    static int transmitIntervals[5] = {20,50,100, 5000, 10000};
    m_communication->m_transmitInterval = transmitIntervals[ui->combo_sendRatio->currentIndex()];
    m_communication->m_injectFaltData   = ui->check_injectFaltData->isChecked();
    m_communication->m_repeatitiveData  = ui->check_repeatitiveData->isChecked();
}

void MainWindow::on_btn_stopStartSend_clicked()
{
    m_communication->m_serialPause      = !m_communication->m_serialPause;
    if( !m_communication->isOpen() )
        m_communication->m_serialPause  = true;
    ui->btn_stopStartSend->setText(m_communication->m_serialPause?"Start":"Stop");
}

void MainWindow::on_combo_sendRatio_currentTextChanged(const QString &arg1)
{
    // delete later
}

