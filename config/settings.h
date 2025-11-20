#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include "structure.h"

class QSettings;

namespace CFG {
/**
 * @brief
 *
 */
struct Global {
    friend class Settings;

private:
    QSettings *m_saver; /**< TODO: describe */
    bool m_installLogFile   = false; /**< TODO: describe */
    QString m_logFileDir; /**< TODO: describe */

    /**
     * @brief
     *
     */
    void init();

public:
    /**
     * @brief
     *
     * @param state
     */
    void installLogFile(bool state);
    /**
     * @brief
     *
     * @return bool
     */
    bool isInstallLogFile();

    /**
     * @brief
     *
     * @param id
     * @param path
     */
    void setModule_externalConfig(quint8 id,QString path);
    /**
     * @brief
     *
     * @param id
     * @return QString
     */
    QString getModule_externalConfig(quint8 id);

    /**
     * @brief
     *
     * @param path
     */
    void setLogFileDirectory(QString path);
    /**
     * @brief
     *
     * @return QString
     */
    QString logFileDirectory();


};

struct Serial {
    friend class Settings;

private:
    QSettings *m_saver;

private:
    void init();

public:
    Module::SerialConfig getSerialConfig(Module::AV_Modules moduleIdx);
    void setSerialConfig(Module::AV_Modules moduleIdx, Module::SerialConfig cfg);


};

/**
 * @brief
 *
 */
class Settings {
private:
    bool m_init = false; /**< TODO: describe */

public:


public:
    Global global; /**< TODO: describe */
    Serial serial;


    /**
     * @brief
     *
     */
    void init();
};
}
#endif // SETTINGS_H
