#include "messageparser.h"
#include "config/structure.h"
#include <QDebug>

const QByteArray MessageParser::HEADER[2] = {QByteArrayLiteral("\xa5\xa5\xa5\xa5")
                                             ,QByteArrayLiteral("\xa5\xa5\xa5\xa5")};


void MessageParser::parser()
{
    int buffLen = m_incommingBuffer.length();
    while( m_incommingBuffer.length() ) {
        switch (m_msgState) {
        case MessageParser::HEADER_S:
            if( buffLen < 6 )
                return ;
            if( m_incommingBuffer.indexOf(HEADER[PROTOCOL_1_PT]) == 0 ||
                    m_incommingBuffer.indexOf(HEADER[PROTOCOL_2_PT]) == 0 ) {
                m_protocolType  = m_incommingBuffer.at(0) == HEADER[PROTOCOL_1_PT].at(0) ? PROTOCOL_1_PT : PROTOCOL_2_PT;
                if( m_protocolType == PROTOCOL_1_PT ) {
                    //                    m_lastPacketTime_P1 = QDateTime::currentDateTime();
                    if( m_moduleInformation.virtualCount == 1 )
                        m_waitForRSVNack[0] = false;
                }

                if( m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.count() > 100 )
                    m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.removeFirst();

                if( m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.count() && !m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.last().m_finished )
                    m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.last().m_finished = true;

                tmp_currentMessageHist  = SendPacketInformation::Msg{QByteArray(),QDateTime(),false,false};
                tmp_currentMessageHist.m_message.append(m_incommingBuffer.left(HEADER[m_protocolType].length()));
                //                m_statusInformation.m_rsvMessages.append(SendPacketInformation::Msg{QByteArray(),QDateTime(),false,false});
                //                m_statusInformation.m_rsvMessages.last().m_message.append(m_incommingBuffer.left(HEADER[m_protocolType].length()));
                m_incommingBuffer.remove(0,HEADER[m_protocolType].length());
                m_msgState  = MessageParser::TOTAL_BYTE_S;
                buffLen -= HEADER[m_protocolType].length();
                m_packets.clear();
                m_msgCalcCheckSum    = 0;
                m_currentPacketHistory.clear();
                m_currentPacketHistory.m_protocolType   = m_protocolType;
            }
            else {
                if( m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.count() > 100 )
                    m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.removeFirst();

                if( !m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.count() || m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.last().m_finished ) {
                    m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.append(SendPacketInformation::Msg{QByteArray(),QDateTime::currentDateTime(),false,false});
                }
                m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.last().m_message.append(m_incommingBuffer.at(0));
                m_incommingBuffer.remove(0,1);
                buffLen -= 1;
            }
            break;
        case MessageParser::TOTAL_BYTE_S:
            if( buffLen >= 2 ) {
                m_currentPacketHistory.m_message.append(m_incommingBuffer.left(2));
                //                m_statusInformation.m_rsvMessages.last().m_message.append(m_incommingBuffer.left(2));
                tmp_currentMessageHist.m_message.append(m_incommingBuffer.left(2));
                convertByteArrayToOBject<quint16>(m_incommingBuffer,m_msgTotalBytes,sizeof(quint16),0,false);
                m_msgCalcCheckSum += (quint8) m_incommingBuffer.at(0) + (quint8) m_incommingBuffer.at(1);
                buffLen -= 2;
                m_incommingBuffer.remove(0,2);
                m_msgState  = MessageParser::PACKET_COUNT_S;
            }
            else
                return ;
            break;
        case MessageParser::PACKET_COUNT_S:
            if( buffLen ) {
                m_currentPacketHistory.m_message.append(m_incommingBuffer.left(1));
                //                m_statusInformation.m_rsvMessages.last().m_message.append(m_incommingBuffer.at(0));
                tmp_currentMessageHist.m_message.append(m_incommingBuffer.at(0));
                m_msgPacketCount = m_incommingBuffer.at(0);
                m_msgCalcCheckSum    += m_msgPacketCount;
                buffLen -= 1;
                m_incommingBuffer.remove(0,1);
                m_msgState  = MessageParser::PACKET_DATA_S;
            }
            break;
        case MessageParser::PACKET_DATA_S:
            if( buffLen < m_msgTotalBytes )
                return ;
            else {
                Packet packet;
                quint8 pDataLen = 0;
                for( quint16 dIdx = 0 ; dIdx < m_msgTotalBytes-3 ; dIdx++ )
                    m_msgCalcCheckSum    += (quint8) m_incommingBuffer.at(dIdx);

                m_currentPacketHistory.m_crc    = m_msgCalcCheckSum;
                //                m_statusInformation.m_rsvMessages.last().m_message.append(m_incommingBuffer.left(m_msgTotalBytes));
                //                m_statusInformation.m_rsvMessages.last().m_recordDate   = QDateTime::currentDateTime();
                //                m_statusInformation.m_rsvMessages.last().m_finished     = true;
                //                m_statusInformation.m_rsvMessages.last().m_valid        = true;

                tmp_currentMessageHist.m_message.append(m_incommingBuffer.left(m_msgTotalBytes));
                tmp_currentMessageHist.m_recordDate   = QDateTime::currentDateTime();
                tmp_currentMessageHist.m_finished     = true;
                tmp_currentMessageHist.m_valid        = true;

                m_currentPacketHistory.m_message.append(m_incommingBuffer.left(m_msgTotalBytes));
                //                if( m_incommingBuffer.right(2) == QByteArrayLiteral("\x03\x55") )
                //                    qDebug() << "bale";

                //                if( m_statusInformation.m_rsvMessages.last().m_message.right(2) == QByteArrayLiteral("\x03\x55") )
                //                    qDebug() << "bale2";
                m_currentDateTime   = QDateTime::currentDateTime();
                m_currentPacketHistory.m_recordDate = m_currentDateTime;
                bool mHasConfigPacket   = false;

                convertByteArrayToOBject<quint16>(m_incommingBuffer,m_msgCheckSum,sizeof(quint16),m_msgTotalBytes-3,false);
                m_currentPacketHistory.m_rsvCRC     = m_msgCheckSum;
                if( m_msgCheckSum == m_msgCalcCheckSum ) {
                    for( quint8 pIdx = 0 ; pIdx < m_msgPacketCount ; pIdx++ ) {
                        packet.dataID   = (quint8) m_incommingBuffer.at(0);
                        pDataLen        = (quint8) m_incommingBuffer.at(1);
                        packet.rsv      = (quint8) m_incommingBuffer.at(2);
                        packet.data     = m_incommingBuffer.mid(3,pDataLen);

                        m_incommingBuffer.remove(0,pDataLen+3);
                        if( ( packet.dataID == 0xFA && packet.rsv == 0xFA ) ||
                                ( packet.dataID == 0xFB && packet.rsv == 0xFB ) || packet.dataID == 0xFF ) {
                            mHasConfigPacket    = true;
                            //                                                        m_statusInformation.m_configPacketHistory.append(QPair<QDateTime,Packet>(QDateTime::currentDateTime(),packet));
                        }
                        m_packets.append(packet);
                        m_currentPacketHistory.m_packets.append(packet);
                    }


                    m_currentRSVMessage_virtualId   = 0;
                    if( mHasConfigPacket )
                        parseConfigPackets();

                    m_currentPacketHistory.m_messageId  = m_statusInformation[m_currentRSVMessage_virtualId].m_messageCount + 1 ;
                    if( m_statusInformation[m_currentRSVMessage_virtualId].m_validPacketHistory.count() > 10 )
                        m_statusInformation[m_currentRSVMessage_virtualId].m_validPacketHistory.removeFirst();
                    m_statusInformation[m_currentRSVMessage_virtualId].m_validPacketHistory.append(m_currentPacketHistory);
                    for( int pIdx = 0 ; pIdx < m_packets.count() ; pIdx++ ) {
                        if( ( m_packets.at(pIdx).dataID == 0xFA && m_packets.at(pIdx).rsv == 0xFA ) ||
                                ( m_packets.at(pIdx).dataID == 0xFB && m_packets.at(pIdx).rsv == 0xFB ) || m_packets.at(pIdx).dataID == 0xFF ) {
                            m_statusInformation[m_currentRSVMessage_virtualId].m_configPacketHistory.append(QPair<QDateTime,Packet>(QDateTime::currentDateTime(),m_packets.at(pIdx)));
                        }
                    }

                    parsePackets();
                    emit newPacketReceived();

                }
                else {
                    m_incommingBuffer.remove(0,m_msgTotalBytes);
                    buffLen -= m_msgTotalBytes;
                    m_statusInformation[0].m_invalidMessageCount ++;
                    m_statusInformation[0].m_LastInvalidPacketTime = m_currentDateTime;

                    m_currentPacketHistory.m_messageId  = m_statusInformation[0].m_messageCount + 1 ;
                    m_statusInformation[0].m_invalidPacketHistory.append(m_currentPacketHistory);
                    if( m_statusInformation[0].m_invalidPacketHistory.count() > 10 )
                        m_statusInformation[0].m_invalidPacketHistory.removeFirst();
                    if( m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.count() > 10 )
                        for( int ii = m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.count()-10 ; ii < m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.count() ; ii++ )
                            qDebug() << "last messages" << m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages[ii].m_message.toHex();
                    qDebug() << m_msgCheckSum << m_msgCalcCheckSum << tmp_currentMessageHist.m_message.toHex();
//                    emit requestCloseEvent();
                }
                if( m_statusInformation[0].m_messageCount%10 == 0 )
                    m_statusInformation[0].m_tmpDatetime   =m_currentDateTime;
                else if( m_statusInformation[0].m_messageCount%10 == 9 ) {
                    const int millisDiff  = abs(m_currentDateTime.msecsTo(m_statusInformation[0].m_tmpDatetime));
                    if( millisDiff > 0 )
                        m_statusInformation[0].m_downloadPeriod    = millisDiff/10;
                }
                m_statusInformation[m_currentRSVMessage_virtualId].m_rsvMessages.append(tmp_currentMessageHist);
                tmp_currentMessageHist.clear();

                m_statusInformation[0].m_messageCount ++;

                if( m_statusInformation[0].m_messageCount%3 == 0 )
                    m_statusInformation[0].m_lastPacketTime    = m_currentDateTime;

                m_msgState  = MessageParser::HEADER_S;
                m_incommingBuffer.remove(0,3);
                buffLen -= m_msgTotalBytes;


            }
            break;
        default:
            m_msgState  = MessageParser::HEADER_S;
            break;

        }
    }
}
