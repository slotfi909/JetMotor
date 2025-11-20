#ifndef SERIALSETTINGWIDGET_H
#define SERIALSETTINGWIDGET_H

#include <QDialog>
#include "application.h"

class QTableWidget;

namespace Ui {
class SerialSettingWidget;
}

/**
 * @brief
 *
 */
class SerialSettingWidget : public QDialog
{
    Q_OBJECT

public:

    explicit SerialSettingWidget(QWidget *parent = nullptr);
    ~SerialSettingWidget();
    const Module::SerialConfig getConfig() { return m_serialConfig; }
    bool arinc429();

    Module::ConnectionMode getConnectionMode();
    void setInterface(RS422_Interface *interface);

private slots:
    void on_buttonBox_accepted();
    void on_btn_refreshPort_clicked();
    void on_btn_interfaceSetting_clicked();

private:
    Ui::SerialSettingWidget *ui; /**< TODO: describe */
    Module::SerialConfig m_serialConfig; /**< TODO: describe */
    RS422_Interface *m_interface    = nullptr; /**< TODO: describe */
};

#endif // SERIALSETTINGWIDGET_H
