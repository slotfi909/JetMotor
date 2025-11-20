#ifndef MESSAGEPARSER_H
#define MESSAGEPARSER_H

#include <QDateTime>
#include <QObject>
#include "application.h"

/**
 * @brief
 *
 */
struct Packet {
    quint8 dataID   = 0; /**< TODO: describe */
    quint8 rsv      = 0; /**< TODO: describe */
    QByteArray data; /**< TODO: describe */
};

/**
 * @brief
 *
 */
struct SendPacketInformation {
    struct Msg {
        QByteArray m_message;
        QDateTime m_recordDate;
        bool m_finished;
        bool m_valid;

        void clear() {
            m_message.clear();
            m_valid     = false;
            m_finished  = false;
        }
    };

    quint64 m_totalCount    = 0; /**< TODO: describe */
    quint16 m_uploadPeriod  = 0; /**< TODO: describe */
    quint16 m_uploadRate    = 0; /**< TODO: describe */
    quint32 m_uploadBytesPerPeriod; /**< TODO: describe */
    QDateTime m_tmpDateTime; /**< TODO: describe */
    QList<Msg> m_messages;


    /**
     * @brief
     *
     */

    void clear() {
        m_totalCount = m_uploadPeriod   = 0;
        m_uploadBytesPerPeriod  = 0;
        m_uploadRate    = 0;
        m_messages.clear();
    }

    /**
     * @brief
     *
     * @param bt
     */
    void readyPacket(QByteArray &bt) {
        if( m_messages.count() >= 100 )
            m_messages.removeFirst();
        m_messages.append(Msg{bt,QDateTime::currentDateTime(),false,false});
        m_uploadBytesPerPeriod += bt.length();
        if( m_totalCount%10 == 0 )
            m_tmpDateTime   = QDateTime::currentDateTime();
        else if( m_totalCount%10 == 9 ) {
            const int millisDiff  = abs(QDateTime::currentDateTime().msecsTo(m_tmpDateTime));
            if( millisDiff > 0 ) {
                m_uploadPeriod      = millisDiff/10;
                m_uploadRate        = m_uploadBytesPerPeriod*1000/millisDiff;
            }
            else {
                m_uploadPeriod      = 0;
                m_uploadRate        = 0;
            }
            m_uploadBytesPerPeriod  = 0;
        }
        m_totalCount ++;
    }
};

/**
 * @brief
 *
 */
struct StatusInformation {
public:
    /**
     * @brief
     *
     */

    struct PacketHistory {
        quint64 m_messageId; /**< TODO: describe */
        quint8 m_protocolType; /**< TODO: describe */
        QByteArray m_message; /**< TODO: describe */
        QVector<Packet> m_packets; /**< TODO: describe */
        quint16 m_crc; /**< TODO: describe */
        quint16 m_rsvCRC; /**< TODO: describe */
        QDateTime m_recordDate; /**< TODO: describe */

        /**
         * @brief
         *
         */
        void clear() {
            m_message.clear();
            m_packets.clear();
            m_crc           = 0;
            m_rsvCRC        = 0;
            m_protocolType  = 0;
            m_messageId     = 0;
        }
    };

public:
    quint64 m_messageCount; /**< TODO: describe */
    quint64 m_invalidMessageCount; /**< TODO: describe */
    quint16 m_downloadPeriod; /**< TODO: describe */
    SendPacketInformation m_sendPacketInfo; /**< TODO: describe */
    QVector<PacketHistory> m_validPacketHistory,m_invalidPacketHistory; /**< TODO: describe */
    QList<SendPacketInformation::Msg> m_rsvMessages;
    QVector<QPair<QDateTime,Packet>> m_configPacketHistory; /**< TODO: describe */
    QDateTime m_LastInvalidPacketTime   = QDateTime::currentDateTime(); /**< TODO: describe */
    QDateTime m_lastPacketTime          = QDateTime::currentDateTime(); /**< TODO: describe */
    QDateTime m_tmpDatetime             = QDateTime::currentDateTime(); /**< TODO: describe */

    /**
     * @brief
     *
     */
    StatusInformation() {
        clear();
    }

    /**
     * @brief
     *
     */
    void clear() {
        m_messageCount   = m_invalidMessageCount = m_downloadPeriod = 0;
        m_LastInvalidPacketTime = m_LastInvalidPacketTime = QDateTime::currentDateTime();
        m_tmpDatetime   = QDateTime::currentDateTime();
        m_validPacketHistory.clear();
        m_invalidPacketHistory.clear();
        m_configPacketHistory.clear();
        m_sendPacketInfo.clear();
        m_rsvMessages.clear();
    }

    void clearSendMessage() {
        m_sendPacketInfo.clear();
    }

    void clearValidPackets() {
        m_validPacketHistory.clear();
    }

    void clearInvalidPackets() {
        m_invalidPacketHistory.clear();
    }

    void clearConfigPackets() {
        m_configPacketHistory.clear();
    }

    void clearReceivedMessages() {
        m_rsvMessages.clear();
    }
};


/**
 * @brief
 *
 */
class MessageParser : public QObject {
    Q_OBJECT

public:
    static const quint16 BUFFER_SIZE = 1000; /**< TODO: describe */
    static const QByteArray HEADER[2]; /**< TODO: describe */
    static const char FOOTER = 0x55; /**< TODO: describe */
    /**
     * @brief
     *
     */
    enum MessageState {HEADER_S=0,TOTAL_BYTE_S,PACKET_COUNT_S,PACKET_DATA_S,CHECKSUM_S,FOOTER_S};

protected:
    QVector<Packet> m_packets; /**< TODO: describe */
    QList<QDateTime> m_lastPacketTime_P1; /**< TODO: describe */
    QList<bool> m_waitForRSVNack;
    Module::ModuleInformation m_moduleInformation;

public:
    /**
     * @brief
     *
     * @param parent
     */
    explicit MessageParser(QObject *parent,Module::ModuleInformation moduleInfo) :
        QObject(parent) , m_moduleInformation(moduleInfo) {
        for( quint8 i = 0 ; i < m_moduleInformation.virtualCount ; i++ ) {
            m_waitForRSVNack.append(false);
            m_lastPacketTime_P1.append(QDateTime::currentDateTime());
        }
        m_incommingBuffer.reserve(BUFFER_SIZE);
    }

    /**
     * @brief
     *
     * @param data
     */
    inline void append(QByteArray &data) {
        m_incommingBuffer.append(data);
        parser();
    }
    /**
     * @brief
     *
     */
    void clear() {
        m_incommingBuffer.clear();
        m_packets.clear();
        for( quint8 virtIdx = 0 ; virtIdx < m_moduleInformation.virtualCount ; virtIdx++ )
            m_statusInformation[virtIdx].clear();
        m_msgState     = HEADER_S;
    }

    /**
     * @brief
     *
     * @param pIdx
     * @return QString
     */
    static QString protocolName(quint8 pIdx) {
        if( pIdx <= UNKNOWN_PT )
            return PROTOCOL_TYPE_TO_STRING[pIdx];
        return PROTOCOL_TYPE_TO_STRING[UNKNOWN_PT];
    }

    const Module::ModuleInformation* moduleInformation() const { return &m_moduleInformation; }
    /**
     * @brief
     *
     * @return const StatusInformation
     */
    const StatusInformation& statusInformation(quint8 virtIdx) { return m_statusInformation[virtIdx]; }
    void clearStatusInfor_sendMessage() { for(quint8 virtIdx=0;virtIdx<m_moduleInformation.virtualCount;virtIdx++) m_statusInformation[virtIdx].clearSendMessage(); }
    void clearStatusInfor_validPackets() { for(quint8 virtIdx=0;virtIdx<m_moduleInformation.virtualCount;virtIdx++) m_statusInformation[virtIdx].clearValidPackets(); }
    void clearStatusInfor_invalidPackets() { for(quint8 virtIdx=0;virtIdx<m_moduleInformation.virtualCount;virtIdx++) m_statusInformation[virtIdx].clearInvalidPackets(); }
    void clearStatusInfor_configPackets() { for(quint8 virtIdx=0;virtIdx<m_moduleInformation.virtualCount;virtIdx++) m_statusInformation[virtIdx].clearConfigPackets(); }
    void clearStatusInfor_receivedMessage() { for(quint8 virtIdx=0;virtIdx<m_moduleInformation.virtualCount;virtIdx++) m_statusInformation[virtIdx].clearReceivedMessages(); }

signals:
    /**
     * @brief
     *
     */
    void newPacketReceived();
    /**
     * @brief
     *
     */
    void sensorDataModified();
    void requestCloseEvent();

protected:
    /**
     * @brief
     *
     */
    virtual void parsePackets() = 0;
    /**
     * @brief
     *
     */
    virtual void parseConfigPackets() = 0;
    /**
     * @brief
     *
     * @return MSGProtocolType
     */
    MSGProtocolType protocolType() { return m_protocolType; }


private:
    /**
     * @brief
     *
     */
    void parser();

protected:
    StatusInformation m_statusInformation[Module::MAX_VIRTUAL_COUNT]; /**< TODO: describe */
    quint8 m_currentRSVMessage_virtualId = 0;

private:
    QByteArray m_incommingBuffer; /**< TODO: describe */
    MessageState m_msgState     = HEADER_S; /**< TODO: describe */
    quint16 m_msgTotalBytes     = 0; /**< TODO: describe */
    quint8 m_msgPacketCount     = 0; /**< TODO: describe */
    quint16 m_msgCalcCheckSum   = 0; /**< TODO: describe */
    quint16 m_msgCheckSum       = 0; /**< TODO: describe */
    MSGProtocolType m_protocolType = UNKNOWN_PT; /**< TODO: describe */
    StatusInformation::PacketHistory m_currentPacketHistory; /**< TODO: describe */
    QDateTime m_currentDateTime; /**< TODO: describe */
    SendPacketInformation::Msg tmp_currentMessageHist;
};


#endif // MESSAGEPARSER_H
