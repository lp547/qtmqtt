/******************************************************************************
**
** Copyright (C) 2018 The Qt Company Ltd.
** Contact: https://www.qt.io/licensing/
**
** This file is part of the QtMqtt module.
**
** $QT_BEGIN_LICENSE:GPL$
** Commercial License Usage
** Licensees holding valid commercial Qt licenses may use this file in
** accordance with the commercial license agreement provided with the
** Software or, alternatively, in accordance with the terms contained in
** a written agreement between you and The Qt Company. For licensing terms
** and conditions see https://www.qt.io/terms-conditions. For further
** information use the contact form at https://www.qt.io/contact-us.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3 or (at your option) any later version
** approved by the KDE Free Qt Foundation. The licenses are as published by
** the Free Software Foundation and appearing in the file LICENSE.GPL3
** included in the packaging of this file. Please review the following
** information to ensure the GNU General Public License requirements will
** be met: https://www.gnu.org/licenses/gpl-3.0.html.
**
** $QT_END_LICENSE$
**
******************************************************************************/

#ifndef QMQTTTYPE_H
#define QMQTTTYPE_H

#include <QtMqtt/qmqttglobal.h> // 引入 QtMqtt 的全局类型、导出宏以及枚举定义

#include <QtCore/QDebug> // 调试输出支持，用于 operator<<
#include <QtCore/QPair> // Qt 的成对数据类型；本文件当前未直接使用，但属于原始依赖集合的一部分
#include <QtCore/QSharedDataPointer> // 隐式共享智能指针，用于写时复制
#include <QtCore/QString> // Qt 字符串类型
#include <QtCore/QVector> // 动态数组容器，QMqttUserProperties 直接继承自它

QT_BEGIN_NAMESPACE // 进入 Qt 命名空间封装

class QMqttStringPairData; // 前置声明内部共享数据类，减少头文件间耦合
class Q_MQTT_EXPORT QMqttStringPair
{
public:
    QMqttStringPair(); // 默认构造一个空的 name/value 字符串对
    QMqttStringPair(const QString &name, const QString &value); // 直接用给定的名称和值构造
    QMqttStringPair(const QMqttStringPair &); // 拷贝构造；底层共享数据，不会立刻深拷贝
    ~QMqttStringPair(); // 析构函数，默认释放共享数据引用

    QString name() const; // 读取当前键值对中的 name
    void setName(const QString &n); // 修改当前键值对中的 name

    QString value() const; // 读取当前键值对中的 value
    void setValue(const QString &v); // 修改当前键值对中的 value

    bool operator==(const QMqttStringPair &other) const; // 比较两个键值对是否完全相同
    bool operator!=(const QMqttStringPair &other) const; // 比较两个键值对是否不同
    QMqttStringPair &operator=(const QMqttStringPair &); // 赋值运算，同样采用共享数据语义
private:
    QSharedDataPointer<QMqttStringPairData> data; // 指向实际数据；Qt 会在写入时自动分离副本
};

#ifndef QT_NO_DEBUG_STREAM
Q_MQTT_EXPORT QDebug operator<<(QDebug d, const QMqttStringPair &s); // 允许 qDebug() 直接打印 QMqttStringPair
#endif

class Q_MQTT_EXPORT QMqttUserProperties : public QVector<QMqttStringPair>
{
public:
    // 该类型本身不增加新成员，只是为“用户属性列表”提供更明确的语义名字。
    // 也就是说，它本质上就是一个 QVector<QMqttStringPair>。
};

QT_END_NAMESPACE // 结束 Qt 命名空间封装

#endif // QMQTTTYPE_H
