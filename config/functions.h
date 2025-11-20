#ifndef FUNCTIONS_GL_H
#define FUNCTIONS_GL_H

#include <QObject>
#include <string>

#define SET_BIT(x,i)    ((x) |= 1 << (i))
#define CLEAR_BIT(x,i)  ((x) &= ~(1 << (i)))
#define TOGGLE_BIT(x,i) ((x) ^= 1 << (i))
#define CHECK_BIT(x,i)  (((x) >> (i)) & 1)

#define betweenRange(x1,x2,val) ((x1<=val)&&(x2>=val))

#define VAR_TO_QSTRING(name) varToQString(#name)
/**
 * @brief
 *
 * @param name
 * @return QString
 */
inline QString varToQString(std::string name) {
    QString tmpName = QString::fromStdString(name);
    if( tmpName.indexOf("m_") == 0 )
        tmpName.remove(0,2);
    tmpName.replace("_"," ");
    return  tmpName;
}

template<typename OBJType>
/**
 * @brief
 *
 * @param obj
 * @param size
 * @param reverse
 * @return QByteArray
 */
inline QByteArray convertObjectTobyteArray(const OBJType obj,const quint16 size=0 , const bool reverse = false)
{
    QByteArray bt;
    bt.clear();
    char* ptr   = (char*)(&obj);
    quint16 tmpSize = sizeof(obj);
    if( size )
        tmpSize = size;

    if( reverse )
    {
        for( quint16 i = 0; i<tmpSize ; i++ )
            bt.append(*(ptr+(tmpSize-i-1)));
    }
    else
    {
        for( quint16 i = 0; i<tmpSize ; i++ )
            bt.append(*(ptr++));
    }
    return bt;
}

template<typename OBJType>
/**
 * @brief
 *
 * @param bt
 * @param obj
 * @param size
 * @param startIdx
 * @param reverse
 */
inline void convertByteArrayToOBject(const QByteArray &bt , OBJType &obj , const quint16 size=0, const quint16 startIdx=0  , bool reverse = false)
{
    quint16 tmpSize = sizeof(obj);
    if( size )
        tmpSize     = size;

    if( bt.length() < tmpSize + startIdx )
        return ;

    char* ptr       = (char*)(&obj);
    if( reverse )
    {
        for(quint16 i=0 ; i<tmpSize ; i++ )
            *(ptr++)    = bt.at(startIdx+tmpSize-i-1);
    }
    else
    {
        for(quint16 i=0 ; i<tmpSize ; i++ )
            *(ptr++)    = bt.at(startIdx+i);
    }
}

template<typename T>
/**
 * @brief
 *
 * @param bt
 * @return QString
 */
inline QString charToBin(const T bt) {
    QString s;
    for( unsigned int i = 0 ; i < sizeof (T)*8 ; i++ )
        s.append(CHECK_BIT(bt,i)?"1":"0");
    return s;
}

inline QByteArray beautifyMessage(const QByteArray &bt,quint16 fetchLen=0) {
    if( bt.length() < 8+fetchLen )
        return bt;
    const quint8 packetCnt  = (quint8) bt.at(fetchLen+8);
    QByteArray beautyMsg;
    beautyMsg.append(bt.mid(fetchLen,6).toHex());
    fetchLen    += 6;
    beautyMsg.append("  ");
    beautyMsg.append(bt.mid(fetchLen,2).toHex());
    fetchLen    += 2;
    beautyMsg.append("  ");
    beautyMsg.append(bt.mid(fetchLen,1).toHex());
    fetchLen    += 1;
    beautyMsg.append("  ");
    for( int i = 0 ; i < packetCnt ; i++ ) {
        const quint8 packLen    = bt.at(fetchLen+1);
        if( fetchLen+2+packLen > bt.length() )
            return bt;
        beautyMsg.append(bt.mid(fetchLen,1).toHex());
        beautyMsg.append("  ");
        beautyMsg.append(bt.mid(fetchLen+1,1).toHex());
        beautyMsg.append("  ");
        beautyMsg.append(bt.mid(fetchLen+2,1).toHex());
        beautyMsg.append("  ");
        beautyMsg.append(bt.mid(fetchLen+3,packLen).toHex());
        beautyMsg.append("  ");
        fetchLen    += (packLen+3);
    }
    beautyMsg.append(bt.mid(fetchLen,2).toHex());
    fetchLen    += 2;
    beautyMsg.append("  ");
    beautyMsg.append(bt.mid(fetchLen,1).toHex());
    fetchLen    += 1;
    if( bt.length() > fetchLen+1 )
        return beautyMsg+"  "+beautifyMessage(bt,fetchLen);
    return beautyMsg;
}

template<typename T, typename... U>
size_t getStdFuncAddress(std::function<T(U...)> f) {
    typedef T(fnType)(U...);
    fnType ** fnPointer = f.template target<fnType*>();
    return (size_t) *fnPointer;
}


#endif // FUNCTIONS_GL_H
