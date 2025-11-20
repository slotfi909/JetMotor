#include "settings.h"
#include "application.h"
#include <QSettings>

using namespace CFG;


void Settings::init()
{
    if( !m_init ) {
        m_init          = true;
        global.init();
        serial.init();
    }
}

void Global::init()
{
    m_saver  = new QSettings(QString("%1/settings.ini").arg(app()->path().basePath),QSettings::IniFormat);
    m_installLogFile    = m_saver->value("install_log_file",false).toBool();
    m_logFileDir        = m_saver->value("log_file_directory","").toString();
}

void Global::installLogFile(bool state)
{
    m_saver->setValue("install_log_file",state);
    m_saver->sync();
    m_installLogFile    = state;
}

bool Global::isInstallLogFile()
{
    return m_installLogFile;
}

void Global::setModule_externalConfig(quint8 id, QString path)
{
    m_saver->setValue(QString("module_extConfig_%1").arg(id),path);
    m_saver->sync();
}

QString Global::getModule_externalConfig(quint8 id)
{
    return m_saver->value(QString("module_extConfig_%1").arg(id),"").toString();
}

void Global::setLogFileDirectory(QString path)
{
    if( path.length() && path.right(1) != "/" )
        path.append("/");
    m_saver->setValue("log_file_directory",path);
    m_saver->sync();
    m_logFileDir    = path;
}

QString Global::logFileDirectory()
{
    return m_logFileDir;
}

void Serial::init()
{
    m_saver  = new QSettings(app()->path().defaultSerialConfig,QSettings::IniFormat);
}

Module::SerialConfig Serial::getSerialConfig(Module::AV_Modules moduleIdx)
{
    Module::SerialConfig sConfig;
    sConfig.portName    = m_saver->value(QString("portName_%1").arg(moduleIdx),"").toString();
    sConfig.baudRate    = m_saver->value(QString("baudRate_%1").arg(moduleIdx),115200).toInt();
    sConfig.dataBits    = m_saver->value(QString("dataBits_%1").arg(moduleIdx),8).toInt();
    sConfig.flowControl = m_saver->value(QString("flowControl_%1").arg(moduleIdx),0).toInt();
    sConfig.parity      = m_saver->value(QString("parity_%1").arg(moduleIdx),2).toInt();
    sConfig.stopBit     = m_saver->value(QString("stopBit_%1").arg(moduleIdx),0).toInt();
    sConfig.connMode    = (Module::ConnectionMode) m_saver->value(QString("connectionMode_%1").arg(moduleIdx),0).toInt();
    return sConfig;
}

void Serial::setSerialConfig(Module::AV_Modules moduleIdx, Module::SerialConfig cfg)
{
    m_saver->setValue(QString("portName_%1").arg(moduleIdx),cfg.portName);
    m_saver->setValue(QString("baudRate_%1").arg(moduleIdx),cfg.baudRate);
    m_saver->setValue(QString("dataBits_%1").arg(moduleIdx),cfg.dataBits);
    m_saver->setValue(QString("flowControl_%1").arg(moduleIdx),cfg.flowControl);
    m_saver->setValue(QString("parity_%1").arg(moduleIdx),cfg.parity);
    m_saver->setValue(QString("stopBit_%1").arg(moduleIdx),cfg.stopBit);
    m_saver->setValue(QString("connectionMode_%1").arg(moduleIdx),cfg.connMode);
}
