#ifndef SELECTEQUIPMENTIDDIALOG_H
#define SELECTEQUIPMENTIDDIALOG_H

#include <QDialog>

namespace Ui {
class SelectEquipmentIDDialog;
}
class QSettings;

class SelectEquipmentIDDialog : public QDialog
{
    Q_OBJECT

public:
    static const QList<quint8> transmitDataIdList;

private:
    QSettings *m_setting;

public:
    explicit SelectEquipmentIDDialog(QWidget *parent = nullptr);
    ~SelectEquipmentIDDialog();
    std::tuple<QList<quint8>,QList<quint8>> selectedDataId(); // received,transmit

private slots:
    void on_combo_selecteEQId_currentIndexChanged(int index);

    void on_check_stateChanged(int arg1);

private:
    Ui::SelectEquipmentIDDialog *ui;
};

#endif // SELECTEQUIPMENTIDDIALOG_H
