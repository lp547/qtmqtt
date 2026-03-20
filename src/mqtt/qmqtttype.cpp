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

#include "qmqtttype.h" // 对应头文件，实现 QMqttStringPair 及相关文档

QT_BEGIN_NAMESPACE // 进入 Qt 命名空间封装

/*!
    \class QMqttStringPair

    \inmodule QtMqtt
    \since 5.12

    \brief The QMqttStringPair class represents the string pair data type
    of the MQTT 5.0 standard.

    This data type is used to hold a name-value pair.

    中文说明：
    QMqttStringPair 可以把它理解为 MQTT 5 里的一个“字符串键值对”。
    最常见的用途是承载 user properties，也就是用户自定义属性中的单个 name/value 项。
*/

/*!
    \class QMqttUserProperties

    \inmodule QtMqtt
    \since 5.12

    \brief The QMqttUserProperties class represents a list of QMqttStringPair
    values which can be passed to the server.

    User properties allow a client to pass additional data to the server or
    other subscribers, which do not belong to the message payload.

    On the other hand it also provides a server the flexibility to provide
    further information to connected clients.

    The server might add additional user properties to the ones provided.
    However, the order of the provided properties is not changed during transfer.

    \note User properties are part of the MQTT 5.0 specification and
    cannot be used when using QtMqtt with an older protocol level. See
    QMqttClient::ProtocolVersion for more information.

    \sa QMqttAuthenticationProperties, QMqttConnectionProperties,
    QMqttLastWillProperties, QMqttPublishProperties, QMqttSubscriptionProperties,
    QMqttUnsubscriptionProperties, QMqttSubscription

    中文说明：
    QMqttUserProperties 本质上是一个 QMqttStringPair 列表。
    你可以把它想成“附加在 MQTT 报文上的一组自定义键值对”。
    它不属于消息正文 payload，而是协议层的额外元数据。
*/

/*!
    \namespace QMqtt
    \inmodule QtMqtt
    \since 5.12

    \brief Contains miscellaneous identifiers used throughout the Qt MQTT module.

    中文说明：
    QMqtt 命名空间里放的是 QtMqtt 模块里复用的基础类型和枚举，
    例如 PayloadFormatIndicator、MessageStatus、ReasonCode 等。
*/

/*!
    \enum QMqtt::PayloadFormatIndicator
    \since 5.12

    The payload format provides information on the content of a message.
    This can help other clients to handle the message faster.

    \value Unspecified
           The format is not specified.
    \value UTF8Encoded
           The payload of the message is formatted as UTF-8 Encoded
           Character Data.

    中文说明：
    这个枚举用于告诉接收方“payload 里面装的是什么格式的数据”。
    如果是 UTF8Encoded，表示消息体可以按 UTF-8 文本来解释；
    如果是 Unspecified，则通常只能把它当作原始字节流看待。
*/

/*!
    \enum QMqtt::MessageStatus
    \since 5.12

    This enum type specifies the available states of a message. Depending
    on the QoS and role of the client, different message statuses are
    expected.

    \value Unknown
           The message status is unknown.
    \value Published
           The client received a message for one of its subscriptions. This
           applies to QoS levels 1 and 2.
    \value Acknowledged
           A message has been acknowledged. This applies to QoS 1 and states
           that the message handling has been finished from the client side.
    \value Received
           A message has been received. This applies to QoS 2.
    \value Released
           A message has been released. This applies to QoS 2. For a publisher
           the message handling has been finished.
    \value Completed
           A message has been completed. This applies to QoS 2 and states
           that the message handling has been finished from the client side.

    中文说明：
    这是消息状态枚举，主要用于描述 QoS 1 和 QoS 2 下消息传输走到了哪一步。
    QoS 0 没有确认握手，所以通常不会经历完整的状态流转。
    对新手来说，可以把它理解为“协议层进度条”。
*/

/*!
    \enum QMqtt::ReasonCode
    \since 5.12

    This enum type specifies the available error codes.

    \value Success
           The specified action has succeeded.
    \value SubscriptionQoSLevel0
           A subscription with QoS level 0 has been created.
    \value SubscriptionQoSLevel1
           A subscription with QoS level 1 has been created.
    \value SubscriptionQoSLevel2
           A subscription with QoS level 2 has been created.
    \value NoMatchingSubscriber
           The message has been accepted by the server, but there are no
           subscribers to receive this message. A broker may send this
           reason code instead of \l Success.
    \value [since 5.15] NoSubscriptionExisted
           No matching Topic Filter is being used by the Client.
    \value [since 5.15] ContinueAuthentication
           Continue the authentication with another step.
    \value [since 5.15] ReAuthenticate
           Initiate a re-authentication.
    \value UnspecifiedError
           An unspecified error occurred.
    \value MalformedPacket
           The packet sent to the server is invalid.
    \value ProtocolError
           A protocol error has occurred. In most cases, this will cause
           the server to disconnect the client.
    \value ImplementationSpecificError
           The packet is valid, but the recipient rejects it.
    \value UnsupportedProtocolVersion
           The requested protocol version is not supported by the server.
    \value InvalidClientId
           The client ID is invalid.
    \value InvalidUserNameOrPassword
           The username or password specified is invalid.
    \value NotAuthorized
           The client is not authorized for the specified action.
    \value ServerNotAvailable
           The server to connect to is not available.
    \value ServerBusy
           The server to connect to is not available. The client is asked to
           try at a later time.
    \value ClientBanned
           The client has been banned from the server.
    \value InvalidAuthenticationMethod
           The authentication method specified is invalid.
    \value InvalidTopicFilter
           The topic filter specified is invalid.
    \value InvalidTopicName
           The topic name specified is invalid.
    \value MessageIdInUse
           The message ID used in the previous packet is already in use.
    \value MessageIdNotFound
           The message ID used in the previous packet has not been found.
    \value PacketTooLarge
           The packet received is too large. See also
           \l QMqttServerConnectionProperties::maximumPacketSize().
    \value QuotaExceeded
           An administratively imposed limit has been exceeded.
    \value InvalidPayloadFormat
           The payload format is invalid.
           See also \l QMqttPublishProperties::payloadFormatIndicator().
    \value RetainNotSupported
           The server does not support retained messages.
           See also \l QMqttServerConnectionProperties::retainAvailable().
    \value QoSNotSupported
           The QoS level requested is not supported.
           See also \l QMqttServerConnectionProperties::maximumQoS().
    \value UseAnotherServer
           The server the client tries to connect to is not available. See also
           \l QMqttServerConnectionProperties::serverReference().
    \value ServerMoved
           The server the client tries to connect to has moved to a new address.
           See also \l QMqttServerConnectionProperties::serverReference().
    \value SharedSubscriptionsNotSupported
           Shared subscriptions are not supported.
           See also \l QMqttServerConnectionProperties::sharedSubscriptionSupported().
    \value ExceededConnectionRate
           The connection rate limit has been exceeded.
    \value SubscriptionIdsNotSupported
           Subscription IDs are not supported.
           See also \l QMqttServerConnectionProperties::subscriptionIdentifierSupported().
    \value WildCardSubscriptionsNotSupported
           Subscriptions using wildcards are not supported by the server.
           See also \l QMqttServerConnectionProperties::wildcardSupported().

    Not all values are available in every use case. Especially, some servers
    will reject a reason code not suited for a specific command. See below
    table to highlight expected reason codes for specific actions.

    \table
    \header
        \li Reason Code
        \li Connect Properties
        \li Subscription Properties
        \li Message Properties
    \row
        \li Success
        \li X
        \li X
        \li X
    \row
        \li SubscriptionQoSLevel0
        \li
        \li X
        \li
    \row
        \li SubscriptionQoSLevel1
        \li
        \li X
        \li
    \row
        \li SubscriptionQoSLevel2
        \li
        \li X
        \li
    \row
        \li NoMatchingSubscriber
        \li
        \li
        \li X
    \row
        \li UnspecifiedError
        \li X
        \li X
        \li X
    \row
        \li MalformedPacket
        \li X
        \li
        \li
    \row
        \li ProtocolError
        \li X
        \li
        \li
    \row
        \li ImplementationSpecificError
        \li X
        \li X
        \li X
    \row
        \li UnsupportedProtocolVersion
        \li X
        \li
        \li
    \row
        \li InvalidClientId
        \li X
        \li
        \li
    \row
        \li InvalidUserNameOrPassword
        \li X
        \li
        \li
    \row
        \li NotAuthorized
        \li X
        \li X
        \li X
    \row
        \li ServerNotAvailable
        \li X
        \li
        \li
    \row
        \li ServerBusy
        \li X
        \li
        \li
    \row
        \li ClientBanned
        \li X
        \li
        \li
    \row
        \li InvalidAuthenticationMethod
        \li X
        \li
        \li
    \row
        \li InvalidTopicFilter
        \li
        \li X
        \li
    \row
        \li InvalidTopicName
        \li X
        \li
        \li X
    \row
        \li MessageIdInUse
        \li
        \li X
        \li X
    \row
        \li MessageIdNotFound
        \li
        \li
        \li X
    \row
        \li PacketTooLarge
        \li X
        \li
        \li
    \row
        \li QuotaExceeded
        \li X
        \li X
        \li X
    \row
        \li InvalidPayloadFormat
        \li X
        \li
        \li X
    \row
        \li RetainNotSupported
        \li X
        \li
        \li
    \row
        \li QoSNotSupported
        \li X
        \li
        \li
    \row
        \li UseAnotherServer
        \li X
        \li
        \li
    \row
        \li ServerMoved
        \li X
        \li
        \li
    \row
        \li SharedSubscriptionsNotSupported
        \li
        \li X
        \li
    \row
        \li ExceededConnectionRate
        \li X
        \li
        \li
    \row
        \li SubscriptionIdsNotSupported
        \li
        \li X
        \li
    \row
        \li WildCardSubscriptionsNotSupported
        \li
        \li X
        \li
    \endtable

    中文说明：
    ReasonCode 是 MQTT 5 中非常关键的一组“结果码/原因码”。
    它不仅能表示成功和失败，还能更细致地告诉你：
    是权限问题、主题名问题、配额问题，还是服务端根本不支持某个能力。
    另外，同一个数值在不同报文上下文里可能有不同解释，
    例如数值 0 既可能表示 Success，也可能在订阅结果中表示授予 QoS 0。
*/

class QMqttStringPairData : public QSharedData // 真实数据存储体，配合 QSharedDataPointer 实现隐式共享
{
public:
    QMqttStringPairData() = default; // 默认构造，name 和 value 都为空字符串
    QMqttStringPairData(const QString &name, const QString &value); // 用指定内容初始化共享数据

    bool operator==(const QMqttStringPairData &rhs) const; // 比较两个共享数据对象中的字段是否相等
    QString m_name; // 键名
    QString m_value; // 键值
};

QMqttStringPairData::QMqttStringPairData(const QString &name, const QString &value)
    : m_name(name) // 初始化 name
    , m_value(value) // 初始化 value
{
}

bool QMqttStringPairData::operator==(const QMqttStringPairData &rhs) const
{
    return m_name == rhs.m_name && m_value == rhs.m_value; // 两个字段都相同才认为两个键值对数据相等
}

QMqttStringPair::QMqttStringPair()
    : data(new QMqttStringPairData) // 为默认对象分配一个空的共享数据块
{

}

QMqttStringPair::QMqttStringPair(const QString &name, const QString &value)
    : data(new QMqttStringPairData(name, value)) // 直接构造一个带初始 name/value 的共享数据块
{
}

QMqttStringPair::QMqttStringPair(const QMqttStringPair &) = default; // 拷贝时共享底层数据，按 Qt 隐式共享规则工作

QMqttStringPair::~QMqttStringPair() = default; // 释放当前对象持有的数据引用

/*!
    Returns the name of the string pair.

    中文说明：
    这是一个简单的 getter，返回当前键值对中的 name 部分。
*/
QString QMqttStringPair::name() const
{
    return data->m_name; // 从共享数据中读取 name
}

/*!
    Sets the name to \a n.

    中文说明：
    修改键值对中的 name。如果该对象和别的实例共享数据，
    Qt 会在这里自动执行“写时复制”，避免互相影响。
*/
void QMqttStringPair::setName(const QString &n)
{
    data->m_name = n; // 写入新的 name
}

/*!
    Returns the value of the string pair.

    中文说明：
    这是另一个 getter，返回当前键值对中的 value 部分。
*/
QString QMqttStringPair::value() const
{
    return data->m_value; // 从共享数据中读取 value
}

/*!
    Sets the value to \a v.

    中文说明：
    修改键值对中的 value，底层同样依赖 QSharedDataPointer 处理写时复制。
*/
void QMqttStringPair::setValue(const QString &v)
{
    data->m_value = v; // 写入新的 value
}

/*!
    Returns \c true if this instance matches \a other.

    中文说明：
    这里比较的是“内容是否相等”，而不是“是否指向同一块内存”。
    也就是说，只要 name 和 value 一样，就返回 true。
*/
bool QMqttStringPair::operator==(const QMqttStringPair &other) const
{
    return *data.constData() == *other.data.constData(); // 委托给共享数据对象做字段级比较
}

/*!
    Returns \c true if this instance does not match \a other.

    中文说明：
    这是 != 运算符，直接基于 == 的结果取反，避免重复实现一套比较逻辑。
*/
bool QMqttStringPair::operator!=(const QMqttStringPair &other) const
{
    return !operator==(other); // 与 == 保持严格互补
}

QMqttStringPair &QMqttStringPair::operator=(const QMqttStringPair &rhs)
{
    if (this != &rhs) // 先排除自赋值，避免做无意义操作
        data.operator=(rhs.data); // 共享对方的数据指针，仍然是隐式共享语义
    return *this; // 返回自身，支持链式赋值
}

#ifndef QT_NO_DEBUG_STREAM
QDebug operator<<(QDebug d, const QMqttStringPair &s)
{
    QDebugStateSaver saver(d); // 保存 QDebug 原始格式状态，防止污染调用方的输出设置
    d.nospace() << "QMqttStringPair(" << s.name() << " : " << s.value() << ')'; // 输出形如 QMqttStringPair(key : value)
    return d; // 返回调试流，保持 QDebug 链式调用习惯
}
#endif

QT_END_NAMESPACE // 结束 Qt 命名空间封装
