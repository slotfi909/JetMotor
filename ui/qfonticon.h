/*
MIT License

Copyright (c) 2017 Sacha Schutz

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#ifndef QFONTICON_H
#define QFONTICON_H

#include <QObject>
#include <QPainter>
#include <QIconEngine>
#include <QApplication>
#include <QtCore>
#include <QPalette>

class QFontIcon;
class QFontIconEngine;
#define FIcon(code) QFontIcon::icon(code)

/**
 * @brief
 *
 */
class QFontIconEngine : public QIconEngine
{
public:
    /**
     * @brief
     *
     */
    QFontIconEngine();
    /**
     * @brief
     *
     */
    ~QFontIconEngine();
    /**
     * @brief
     *
     * @param painter
     * @param rect
     * @param mode
     * @param state
     */
    virtual void paint(QPainter * painter, const QRect& rect, QIcon::Mode mode, QIcon::State state)Q_DECL_OVERRIDE ;
    /**
     * @brief
     *
     * @param size
     * @param mode
     * @param state
     * @return QPixmap
     */
    virtual QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state)Q_DECL_OVERRIDE;
    /**
     * @brief
     *
     * @param family
     */
    void setFontFamily(const QString& family);
    // define icon code using QChar or implicit using ushort ...
    /**
     * @brief
     *
     * @param letter
     */
    void setLetter(const QChar& letter);
    // You can set a base color. I don't advice. Keep system color
    /**
     * @brief
     *
     * @param baseColor
     */
    void setBaseColor(const QColor& baseColor);
    /**
     * @brief
     *
     * @return QIconEngine
     */
    virtual QIconEngine* clone() const;

private:
    QString mFontFamily; /**< TODO: describe */
    QChar mLetter; /**< TODO: describe */
    QColor mBaseColor; /**< TODO: describe */
};

/**
 * @brief
 *
 */
class QFontIcon : public QObject
{
    Q_OBJECT

public:
    // add Font. By default, the first one is used
    /**
     * @brief
     *
     * @param filename
     * @return bool
     */
    static bool addFont(const QString& filename);
    /**
     * @brief
     *
     * @return QFontIcon
     */
    static QFontIcon * instance();
    // main methods. Return icons from code
    /**
     * @brief
     *
     * @param code
     * @param baseColor
     * @param family
     * @return QIcon
     */
    static QIcon icon(const QChar& code, const QColor& baseColor = QColor(),const QString& family = QString());
    // return added fonts
    /**
     * @brief
     *
     * @return const QStringList
     */
    const QStringList& families() const;

protected:
    /**
     * @brief
     *
     * @param family
     */
    void addFamily(const QString& family);


private:
    /**
     * @brief
     *
     * @param parent
     */
    explicit QFontIcon(QObject *parent = 0);
    /**
     * @brief
     *
     */
    ~QFontIcon();
    static QFontIcon * mInstance; /**< TODO: describe */
    QStringList mfamilies; /**< TODO: describe */


};

#endif // QFONTICON_H
