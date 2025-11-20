#ifndef SIMULATORRULEMANAGERWIDGET_H
#define SIMULATORRULEMANAGERWIDGET_H

#include <QDialog>
#include "communication/simulatorrulemanager.h"

class SimulatorRuleManager;
class QMFNotification;

namespace Ui {
class SimulatorRuleManagerWidget;
}

/**
 * @brief
 *
 */
class SimulatorRuleManagerWidget : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief
     *
     * @param parent
     */
    explicit SimulatorRuleManagerWidget(QWidget *parent = nullptr);
    /**
     * @brief
     *
     */
    ~SimulatorRuleManagerWidget();
    /**
     * @brief
     *
     * @param simulatorManager
     * @return bool
     */
    bool init(SimulatorRuleManager *simulatorManager,quint8 moduleID);
    bool initConfigFields(SimulatorRuleManager *simulatorManager,quint8 moduleID,int objIdx);

private slots:
    /**
     * @brief
     *
     * @param row
     * @param column
     */
    void on_table_rules_cellClicked(int row, int column);
    /**
     * @brief
     *
     */
    void on_btn_sr_apply_clicked();
    /**
     * @brief
     *
     */
    void on_btn_sr_add_clicked();
    /**
     * @brief
     *
     * @param index
     */
    void on_combo_sr_ruleType_currentIndexChanged(int index);
    /**
     * @brief
     *
     */
    void on_btn_sr_delete_clicked();
    /**
     * @brief
     *
     */
    void on_btn_update_clicked();
    /**
     * @brief
     *
     */
    void on_btn_clear_clicked();

    /**
     * @brief
     *
     */
    void on_btn_load_clicked();
    void on_btn_rf_addDataID_clicked();
    void on_table_rf_fields_cellClicked(int row, int column);
    void on_btn_rf_modifyDataID_clicked();
    void on_table_rf_fields_itemSelectionChanged();
    void on_btn_rf_rmDataID_clicked();
    void on_btn_addField_clicked();
    void on_btn_updateFieldSetting_clicked();
    void on_btn_cancelSavingField_clicked();
    void on_btn_import_clicked();
    void on_btn_export_clicked();
    void on_tabWidget_currentChanged(int index);

private:
    /**
     * @brief
     *
     * @param objectIdx
     */
    void updateRulesTable(int objectIdx);
    void updateFieldSettingWidget(int objectIdx);
    void addRowToRequestTable(quint16 eqId,quint8 dataId,quint8 protocol,int rowIdx=-1);
    void updateFieldsTable();
    quint8 getDataIDFromUI();

private:
    Ui::SimulatorRuleManagerWidget *ui; /**< TODO: describe */
    QMap<quint8,QList<SimulatorRuleManager::RuleItem>> m_rulesBackup; /**< TODO: describe */
    QList<SensorVar> m_varsBackup;
    QMFNotification *m_notifDialog; /**< TODO: describe */
    SimulatorRuleManager *m_simMGR  = nullptr; /**< TODO: describe */
    int m_RF_currentRowSelected     = -1; /**< TODO: describe */
    int m_DF_currentObjectID        = -1;
    int m_DF_currentRowSelected     = -1;
    quint8 m_moduleID               = -1;
    bool m_execFromConfigFields     = false;

};

#endif // SIMULATORRULEMANAGERWIDGET_H
