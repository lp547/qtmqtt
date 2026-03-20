/****************************************************************************** // 文件头部注释块开始，用于版权与许可说明
** // 注释块内每行以 ** 开头，保持格式一致
** Copyright (C) 2017 The Qt Company Ltd. // 版权归属与年份
** Contact: https://www.qt.io/licensing/ // 版权/许可联系入口
** // 空行分隔段落
** This file is part of the QtMqtt module. // 说明此文件属于 QtMqtt 模块
** // 空行
** $QT_BEGIN_LICENSE:GPL$ // Qt 许可声明起始标记
** Commercial License Usage // 商业许可证使用说明标题
** Licensees holding valid commercial Qt licenses may use this file in // 说明商业许可证使用条件
** accordance with the commercial license agreement provided with the // 需遵循商业许可协议
** Software or, alternatively, in accordance with the terms contained in // 或遵循与 Qt 公司书面协议
** a written agreement between you and The Qt Company. For licensing terms // 指向许可条款说明
** and conditions see https://www.qt.io/terms-conditions. For further // 条款链接
** information use the contact form at https://www.qt.io/contact-us. // 联系表单链接
** // 空行
** GNU General Public License Usage // GPL 使用说明标题
** Alternatively, this file may be used under the terms of the GNU // 可选择在 GPL 下使用
** General Public License version 3 or (at your option) any later version // GPLv3 或更高版本
** approved by the KDE Free Qt Foundation. The licenses are as published by // KDE Free Qt Foundation 批准
** the Free Software Foundation and appearing in the file LICENSE.GPL3 // 许可证内容见 LICENSE.GPL3
** included in the packaging of this file. Please review the following // 提示阅读下方信息
** information to ensure the GNU General Public License requirements will // 确保满足 GPL 要求
** be met: https://www.gnu.org/licenses/gpl-3.0.html. // GPLv3 官方链接
** // 空行
** $QT_END_LICENSE$ // Qt 许可声明结束标记
** // 空行
******************************************************************************/ // 文件头部注释块结束

#ifndef QTQMQTTGLOBAL_H // 头文件保护：若未定义该宏则进入
#define QTQMQTTGLOBAL_H // 定义头文件保护宏，防止重复包含

#include <QtCore/qglobal.h> // 引入 Qt 全局定义（宏、类型、导出声明等）

QT_BEGIN_NAMESPACE // 进入 Qt 命名空间（通常是内部统一封装）

#ifndef QT_STATIC // 如果不是静态构建，而是动态库场景
#  if defined(QT_BUILD_MQTT_LIB) // 如果当前正在编译 QtMqtt 库本身
#    define Q_MQTT_EXPORT Q_DECL_EXPORT // 导出符号，供外部程序链接使用
#  else // 否则说明当前代码是在使用 QtMqtt 库
#    define Q_MQTT_EXPORT Q_DECL_IMPORT // 导入符号，从动态库中解析
#  endif // 结束 QT_BUILD_MQTT_LIB 条件分支
#else // 如果是静态构建
#  define Q_MQTT_EXPORT // 静态库不需要导出/导入修饰
#endif // 结束 QT_STATIC 条件分支

namespace QMqtt // 定义 QMqtt 命名空间，避免与其他模块名字冲突
{ // 命名空间开始
enum class PayloadFormatIndicator : quint8 { // MQTT 5 负载格式指示器，底层类型为 8 位无符号整数
    Unspecified = 0, // 未指定负载格式，通常表示二进制或调用方不关心编码
    UTF8Encoded = 1 // 指示负载内容是 UTF-8 编码文本
}; // PayloadFormatIndicator 枚举结束

enum class MessageStatus : quint8 { // MQTT 消息在传输流程中的状态，底层类型为 8 位无符号整数
    Unknown = 0, // 初始或未知状态
    Published, // 消息已发布出去   快递已经到站点了
    Acknowledged, // 对端已确认收到相应阶段的数据   对方签收确认了
    Received, // 消息已被接收   站点先登记“我收到了”
    Released, // QoS 2 流程中，已进入 release 阶段    开始进入下一步交接
    Completed // 整个消息交互流程已完成    整个签收流程彻底结束
}; // MessageStatus 枚举结束

// ReasonCode 用于表达 MQTT 5 中“这次操作的结果是什么、为什么是这个结果”。
// 它的含义依赖上下文：同一个数值在不同报文里可能表示不同业务结果。
// 例如十进制 0 在普通结果场景通常表示 Success，但在 SUBACK 中表示授予 QoS 0。
// 一般 0x00 到 0x19 更偏向成功、授予等级或流程控制，0x80 以上多为错误、限制或能力不支持。
enum class ReasonCode : quint16 { // MQTT 5 原因码；代码里用 16 位无符号整数承载，协议中的值通常是单字节
    Success = 0, // 十进制 0：通用成功，表示连接、订阅、取消订阅或消息确认等动作正常完成
    SubscriptionQoSLevel0 = 0, // 十进制 0：仅在订阅结果场景中使用，表示服务端接受订阅并授予该主题过滤器 QoS 0
    SubscriptionQoSLevel1 = 0x01, // 十进制 1：仅在订阅结果场景中使用，表示服务端接受订阅并授予 QoS 1
    SubscriptionQoSLevel2 = 0x02, // 十进制 2：仅在订阅结果场景中使用，表示服务端接受订阅并授予 QoS 2
    NoMatchingSubscriber = 0x10, // 十进制 16：消息被服务端接受了，但当前没有任何订阅者能匹配到这条消息
    NoSubscriptionExisted = 0x11, // 十进制 17：客户端请求取消或处理某个订阅时，对应的订阅原本就不存在
    ContinueAuthentication = 0x18, // 十进制 24：增强认证流程尚未完成，通信双方需要继续后续认证步骤
    ReAuthenticate = 0x19, // 十进制 25：要求重新认证，表示当前连接需要再次进行身份验证
    UnspecifiedError = 0x80, // 十进制 128：通用失败，但对端没有提供更具体的失败原因
    MalformedPacket = 0x81, // 十进制 129：报文格式非法，例如字段长度、结构或编码不符合 MQTT 要求
    ProtocolError = 0x82, // 十进制 130：发生协议错误，表示报文违反 MQTT 规范，很多情况下会导致连接被关闭
    ImplementationSpecificError = 0x83, // 十进制 131：从协议上看不一定错误，但接收方基于自身实现策略拒绝该操作
    UnsupportedProtocolVersion = 0x84, // 十进制 132：请求使用的 MQTT 协议版本不被服务端支持
    InvalidClientId = 0x85, // 十进制 133：客户端标识 Client ID 非法，可能为空、重复或不符合 broker 规则
    InvalidUserNameOrPassword = 0x86, // 十进制 134：用户名或密码无效，通常是认证信息填写错误
    NotAuthorized = 0x87, // 十进制 135：当前客户端没有权限执行该操作，例如无权连接、发布或订阅某个主题
    ServerNotAvailable = 0x88, // 十进制 136：服务端当前不可用，客户端此时无法完成连接或目标操作
    ServerBusy = 0x89, // 十进制 137：服务端繁忙，通常表示临时性拒绝，稍后重试可能成功
    ClientBanned = 0x8A, // 十进制 138：客户端被服务端封禁，不是临时错误，而是策略性拒绝
    InvalidAuthenticationMethod = 0x8C, // 十进制 140：指定的认证方法非法或服务端根本不支持这种认证方式
    InvalidTopicFilter = 0x8F, // 十进制 143：主题过滤器非法，通常出现在订阅/取消订阅时，例如通配符写法不合法
    InvalidTopicName = 0x90, // 十进制 144：主题名称非法，常见于发布消息时主题名不符合 MQTT 规范
    MessageIdInUse = 0x91, // 十进制 145：报文标识符已被占用，说明当前使用的 packet identifier 与现有流程冲突
    MessageIdNotFound = 0x92, // 十进制 146：找不到指定的报文标识符，说明对端不知道你引用的是哪条消息流程
    PacketTooLarge = 0x95, // 十进制 149：报文过大，超过连接协商或服务端配置所允许的最大报文尺寸
    QuotaExceeded = 0x97, // 十进制 151：超出配额限制，例如连接数、消息数、会话资源或管理策略额度已用尽
    InvalidPayloadFormat = 0x99, // 十进制 153：负载格式无效，例如声明为 UTF-8 文本，但实际内容与声明不匹配
    RetainNotSupported = 0x9A, // 十进制 154：对端不支持保留消息 retain 特性，因此不能按请求方式存储该消息
    QoSNotSupported = 0x9B, // 十进制 155：请求的 QoS 等级不被支持，例如服务端最大只允许更低的 QoS
    UseAnotherServer = 0x9C, // 十进制 156：建议客户端改连另一台服务器，当前服务器只是引导入口或临时不可用
    ServerMoved = 0x9D, // 十进制 157：服务已经迁移到新的服务器地址，客户端应切换到服务端提供的新地址
    SharedSubscriptionsNotSupported = 0x9E, // 十进制 158：服务端不支持共享订阅，因此类似 $share 的订阅请求会被拒绝
    ExceededConnectionRate = 0x9F, // 十进制 159：连接建立过于频繁，超过了服务端配置的连接速率限制
    SubscriptionIdsNotSupported = 0xA1, // 十进制 161：服务端不支持 Subscription Identifier，因此相关属性不能使用
    WildCardSubscriptionsNotSupported = 0xA2 // 十进制 162：服务端不支持通配符订阅，包含 + 或 # 的主题过滤器会被拒绝
}; // ReasonCode 枚举结束
} // QMqtt 命名空间结束
QT_END_NAMESPACE // 结束 Qt 命名空间封装

#endif //QTQMQTTGLOBAL_H // 头文件保护结束
