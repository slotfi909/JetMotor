#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "application.h"

class QTableWidget;
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void loop(int delay,quint8 counter);
    const Module::SerialConfig getConfig() { return m_serialConfig; }
    void setInterface(RS422_Interface *interface);
    void setConnectionState(Module::ConnectionMode state);

private slots:
    void on_btn_openPort_clicked();
    void on_btn_refreshPort_clicked();
    void serialConnectionStateChanged(bool);
    void on_btn_updateDataConf_clicked();
    void on_btn_stopStartSend_clicked();

    void on_combo_sendRatio_currentTextChanged(const QString &arg1);

private:
    Ui::MainWindow *ui;
    Module::SerialConfig m_serialConfig; /**< TODO: describe */
    RS422_Interface *m_interface    = nullptr; /**< TODO: describe */
    ADC_communication *m_communication = nullptr;
    QTimer *m_timer;
};
#endif // MAINWINDOW_H
