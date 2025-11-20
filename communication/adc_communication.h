#ifndef ADC_COMMUNICATION_H
#define ADC_COMMUNICATION_H

#include "rs422_interface.h"
#include "simulatorrulemanager.h"


class QFile;

class ADC_communication : public RS422_Interface
{
    Q_OBJECT
    friend class ARINC429_Interface;
    friend class MainWindow;

public:

#pragma pack(1)
    /**
     * @brief
     *
     */
    struct SensorData : public SensorDataInterface {

        double oilPresure;
        double oilTemperature;
        double fuelFlow;
        double fuel;
        double EGT;
        double TORQUE;
        double indicatedPower;
        double frictionalPower;
        double thermalEfficiency;
        double airFuelRatio;
        double motorSpeed;
        double outputAirSpeed;
        double vibration;
        double bodyTemp;
        double airTemp;
        bool oilPressureSensorError;
        bool oilTemperatureSensorError;
        bool fuelFlowSensorError;
        bool fuelSensorError;
        bool EGTSensorError;
        bool TORQUESensorError;
        bool indicatedPowerSensorError;
        bool frictionalPowerSensorError;
        bool thermalEfficiencySensorError;
        bool airFuelRatioSensorError;
        bool motorSpeedSensorError;
        bool outputAirSpeedSensorError;
        bool vibrationSensorError;
        bool bodyTempSensorError;
        bool airTempSensorError;

        SensorData() : SensorDataInterface("JETMOTOR") {
            SDATA_INTERFACE_INIT;
        }

        virtual void __local__initObjects() override {
            m_objects << VAR_TO_INPUT(oilPresure,SensorDataInterface::Variable::Option(QPair<int,int>(0,1000),0x01,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(oilTemperature,SensorDataInterface::Variable::Option(QPair<int,int>(0,400),0x02,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(fuelFlow,SensorDataInterface::Variable::Option(QPair<int,int>(0,800),0x03,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(fuel,SensorDataInterface::Variable::Option(QPair<int,int>(0,800),0x04,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(EGT,SensorDataInterface::Variable::Option(QPair<int,int>(0,400),0x05,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(TORQUE,SensorDataInterface::Variable::Option(QPair<int,int>(0,400),0x06,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(indicatedPower,SensorDataInterface::Variable::Option(QPair<int,int>(0,400),0x07,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(frictionalPower,SensorDataInterface::Variable::Option(QPair<int,int>(0,400),0x08,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(thermalEfficiency,SensorDataInterface::Variable::Option(QPair<int,int>(0,100),0x09,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(airFuelRatio,SensorDataInterface::Variable::Option(QPair<int,int>(0,20),0x0a,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(motorSpeed,SensorDataInterface::Variable::Option(QPair<int,int>(0,1000),0x0b,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(outputAirSpeed,SensorDataInterface::Variable::Option(QPair<int,int>(0,1000),0x0c,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(vibration,SensorDataInterface::Variable::Option(QPair<int,int>(0,100),0x0d,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(bodyTemp,SensorDataInterface::Variable::Option(QPair<int,int>(0,400),0x0e,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(airTemp,SensorDataInterface::Variable::Option(QPair<int,int>(0,400),0x0f,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<double>(0)));
            m_objects << VAR_TO_INPUT(oilPressureSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x11,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(oilTemperatureSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x12,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(fuelFlowSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x13,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(fuelSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x14,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(EGTSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x15,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(TORQUESensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x16,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(indicatedPowerSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x17,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(frictionalPowerSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x18,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(thermalEfficiencySensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x19,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(airFuelRatioSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x1a,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(motorSpeedSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x1b,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(outputAirSpeedSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x1c,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(vibrationSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x1d,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(bodyTempSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x1e,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
            m_objects << VAR_TO_INPUT(airTempSensorError,SensorDataInterface::Variable::Option(QPair<int,int>(0,1),0x1f,1,"°",1,4,20,SensorDataInterface::Variable::LOCAL_VAR,QVariant::fromValue<bool>(0)));
        }
    };
#pragma pack()






public:
    /**
     * @brief
     *
     * @param parent
     * @param moduleID
     */
    explicit ADC_communication(QObject *parent,quint8 moduleID);
    /**
     * @brief
     *
     * @param delay
     */
    void loop(const quint16 delay);
    /**
     * @brief
     *
     * @return SimulatorRuleManager
     */
    SimulatorRuleManager *simulatorRuleManager() override { return m_sensorData.simulator(); }
    /**
     * @brief
     *
     * @return const SensorData
     */
    const SensorData* sensorData() const { return &m_sensorData; }

private:
    /**
     * @brief
     *
     */
    void parsePackets() override;
    /**
     * @brief
     *
     */
    void preOpenInit() override;
    /**
     * @brief
     *
     */
    void afterOpenInit() override;
    void afterClosePort() override;
    /**
     * @brief
     *
     * @return QByteArray
     */
    QByteArray createMessage_currentState(MSGProtocolType protocol);
    /**
     * @brief
     *
     * @param index
     * @return QByteArray
     */
    QByteArray createPacket_SensorData(int index);

signals:
    void logEvent(QString);


private:
    int m_loopIdx   = 0;
    SensorData  m_sensorData; /**< TODO: describe */
    int m_transmitInterval = 10000;


    QTimer     *m_timer; /**< TODO: describe */
    quint16     m_tickIdx   = 0; /**< TODO: describe */
    quint16     m_sampleGenTickIdx  = 0;
};

#endif // ADC_COMMUNICATION_H
