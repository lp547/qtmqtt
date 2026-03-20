# QtMqtt 技术架构与设计说明

## 1. 架构总览

QtMqtt 的整体架构是一个很典型的 Qt 模块式客户端库架构。它的最上层是给应用开发者直接使用的公共 API，例如 `QMqttClient`、`QMqttSubscription`、`QMqttMessage` 和一组 MQTT 5 属性类；中间层是 `QMqttClientPrivate` 与 `QMqttConnection` 组成的会话与协议控制层；最底层则是 `QIODevice`、`QTcpSocket` 或 `QSslSocket` 等实际传输层。`examples/` 展示如何使用这套 API，`tests/` 则验证协议行为是否符合标准。

## 2. 分层设计

| 层次 | 代表对象 | 主要职责 |
| --- | --- | --- |
| 应用调用层 | `QMqttClient`、`QMqttSubscription`、`QMqttMessage` | 暴露 Qt 风格 API、信号与属性，供业务代码直接调用 |
| 协议会话层 | `QMqttClientPrivate`、`QMqttConnection` | 管理连接状态、报文发送与接收、ACK 流程、订阅表、待确认消息表 |
| 编解码层 | `QMqttControlPacket`、属性读写函数 | 负责 MQTT 二进制报文的序列化、反序列化和属性编码 |
| 传输层 | `QIODevice`、`QTcpSocket`、`QSslSocket`、示例里的 `WebSocketIODevice` | 承载字节流，向 Broker 发送或接收原始数据 |
| 说明与验证层 | `doc/`、`examples/`、`tests/` | 提供官方文档、演示用法、自动化验证 |

## 3. 关键模块职责

### 3.1 `QMqttClient`

`QMqttClient` 是整个模块的统一入口，也是最重要的公共类。它负责收集连接参数、暴露发布和订阅接口、对外发送状态信号，并把协议细节隐藏在私有实现里。新手可以把它理解为“一个 MQTT 客户端会话对象”。

### 3.2 `QMqttClientPrivate`

`QMqttClientPrivate` 是 `QMqttClient` 的私有数据与会话上下文，保存主机、端口、客户端 ID、协议版本、用户名密码、遗嘱设置、连接属性、服务端返回属性等信息。它本身不负责解析协议，但负责把高层状态和 `QMqttConnection` 的执行结果统一起来。

### 3.3 `QMqttConnection`

`QMqttConnection` 是最关键的内部实现类，可以把它看成“MQTT 协议引擎”。它负责建立或接管底层传输、组装和解析 MQTT 控制报文、维护订阅与消息状态表、实现自动 keep-alive，以及处理 MQTT 5 的属性和 Topic Alias。

### 3.4 `QMqttControlPacket`

`QMqttControlPacket` 是控制报文的轻量打包器。它不关心业务语义，只关心“头字节是什么、负载怎么按 MQTT 规则编码、剩余长度怎么写成变长整数”。这使得协议引擎可以专注于时序和状态，而把二进制拼包细节下沉到独立类里。

### 3.5 主题与消息对象

`QMqttTopicName`、`QMqttTopicFilter`、`QMqttMessage`、`QMqttSubscription` 共同构成“消息域模型”。其中 `QMqttTopicName` 表示发布主题，`QMqttTopicFilter` 表示订阅过滤器，`QMqttMessage` 表示收到的一条消息，`QMqttSubscription` 表示一个活跃订阅对象。这组对象让模块从“字节流库”提升成了“领域对象库”。

## 4. 整体流程图

```mermaid
flowchart TD
    A["应用代码创建 QMqttClient"] --> B["设置主机、端口、ClientId、协议版本、认证信息"]
    B --> C["connectToHost()"]
    C --> D["QMqttClientPrivate 调用 QMqttConnection"]
    D --> E["确保底层传输可用(QIODevice/TcpSocket/SslSocket)"]
    E --> F["发送 CONNECT"]
    F --> G["Broker 返回 CONNACK/AUTH"]
    G --> H["连接成功后进入 Connected"]
    H --> I["应用调用 publish()/subscribe()/unsubscribe()"]
    I --> J["QMqttConnection 编码控制报文并写入传输层"]
    J --> K["Broker 返回 ACK 或推送 PUBLISH"]
    K --> L["QMqttConnection 解析报文并更新内部状态"]
    L --> M["通过信号把状态和消息回调给应用"]
```

## 5. 连接建立时序图

```mermaid
sequenceDiagram
    participant App as 应用
    participant Client as QMqttClient
    participant Private as QMqttClientPrivate
    participant Conn as QMqttConnection
    participant Transport as QTcpSocket/QSslSocket/QIODevice
    participant Broker as MQTT Broker

    App->>Client: connectToHost()
    Client->>Private: 检查状态与配置
    Private->>Conn: ensureTransport()
    Conn->>Transport: 创建或接管传输层
    Private->>Conn: ensureTransportOpen()
    Transport->>Broker: 建立 TCP/TLS 连接
    Conn->>Broker: 发送 CONNECT
    Broker-->>Conn: CONNACK 或 AUTH
    Conn->>Private: 更新服务端属性/状态
    Private->>Client: setState(Connected)
    Client-->>App: connected()
```

## 6. 发布与订阅时序图

```mermaid
sequenceDiagram
    participant PubApp as 发布方应用
    participant PubClient as QMqttClient
    participant Conn as QMqttConnection
    participant Broker as MQTT Broker
    participant SubClient as 订阅方 QMqttClient
    participant Sub as QMqttSubscription

    PubApp->>PubClient: publish(topic, payload, qos)
    PubClient->>Conn: sendControlPublish(...)
    Conn->>Broker: PUBLISH
    alt QoS 1
        Broker-->>Conn: PUBACK
        Conn-->>PubClient: messageStatusChanged(Acknowledged)
        Conn-->>PubClient: messageSent(id)
    else QoS 2
        Broker-->>Conn: PUBREC
        Conn->>Broker: PUBREL
        Broker-->>Conn: PUBCOMP
        Conn-->>PubClient: messageStatusChanged(Received/Completed)
        Conn-->>PubClient: messageSent(id)
    else QoS 0
        Note over PubClient,Broker: 无确认链路
    end

    Broker-->>SubClient: PUBLISH
    SubClient-->>Sub: messageReceived(QMqttMessage)
    SubClient-->>SubClient: messageReceived(payload, topic)
```

## 7. 数据流图

```mermaid
flowchart LR
    A["应用层参数<br/>topic/payload/qos/properties"] --> B["QMqttClient 公共 API"]
    B --> C["QMqttConnection 协议层"]
    C --> D["QMqttControlPacket 编码"]
    D --> E["QIODevice/QTcpSocket/QSslSocket"]
    E --> F["Broker"]
    F --> E2["底层字节流"]
    E2 --> C2["QMqttConnection 解析缓冲区"]
    C2 --> G["QMqttMessage / QMqttSubscription / 状态信号"]
    G --> H["应用层槽函数或 QML"]
```

## 8. 类图

```mermaid
classDiagram
    class QMqttClient {
        +setHostname(QString)
        +setPort(quint16)
        +connectToHost()
        +disconnectFromHost()
        +publish(...)
        +subscribe(...)
        +unsubscribe(...)
    }
    class QMqttClientPrivate {
        +m_hostname
        +m_port
        +m_connection
        +m_clientId
        +setStateAndError(...)
    }
    class QMqttConnection {
        +setTransport(...)
        +ensureTransport(...)
        +sendControlConnect()
        +sendControlPublish(...)
        +sendControlSubscribe(...)
        +processData()
    }
    class QMqttControlPacket {
        +setHeader(quint8)
        +append(...)
        +serialize()
    }
    class QMqttSubscription {
        +state()
        +topic()
        +qos()
        +unsubscribe()
    }
    class QMqttMessage {
        +topic()
        +payload()
        +id()
        +qos()
        +publishProperties()
    }
    class QMqttTopicName
    class QMqttTopicFilter
    class QMqttPublishProperties
    class QMqttConnectionProperties
    class QMqttAuthenticationProperties

    QMqttClient --> QMqttClientPrivate
    QMqttClientPrivate --> QMqttConnection
    QMqttConnection --> QMqttControlPacket
    QMqttConnection --> QMqttSubscription
    QMqttConnection --> QMqttMessage
    QMqttMessage --> QMqttPublishProperties
    QMqttSubscription --> QMqttTopicFilter
    QMqttMessage --> QMqttTopicName
```

## 9. 状态图

```mermaid
stateDiagram-v2
    [*] --> Disconnected
    Disconnected --> Connecting: QMqttClient::connectToHost()
    Connecting --> Connected: CONNACK 成功
    Connecting --> Disconnected: 传输失败/协议失败/用户取消
    Connected --> Disconnected: disconnectFromHost()/Socket 关闭/协议违规

    state "QMqttConnection::InternalConnectionState" as Internal {
        [*] --> BrokerDisconnected
        BrokerDisconnected --> BrokerConnecting
        BrokerConnecting --> BrokerWaitForConnectAck
        BrokerWaitForConnectAck --> BrokerConnected
        BrokerConnected --> BrokerDisconnected
    }
```

## 10. 关键数据结构

| 名称 | 类型 | 所在位置 | 作用 |
| --- | --- | --- | --- |
| `m_activeSubscriptions` | `QHash<QMqttTopicFilter, QMqttSubscription *>` | `QMqttConnection` | 保存当前活跃订阅，收到消息时遍历匹配并分发 |
| `m_pendingSubscriptionAck` | `QHash<quint16, QMqttSubscription *>` | `QMqttConnection` | 保存等待 `SUBACK` 的订阅请求 |
| `m_pendingUnsubscriptions` | `QHash<quint16, QMqttSubscription *>` | `QMqttConnection` | 保存等待 `UNSUBACK` 的取消订阅请求 |
| `m_pendingMessages` | `QHash<quint16, QSharedPointer<QMqttControlPacket>>` | `QMqttConnection` | 跟踪 QoS 1/2 已发送但尚未完成确认的消息 |
| `m_pendingReleaseMessages` | `QHash<quint16, QSharedPointer<QMqttControlPacket>>` | `QMqttConnection` | 跟踪 QoS 2 进入 `PUBREL` 阶段的消息 |
| `m_readBuffer` | `QByteArray` | `QMqttConnection` | 缓存从底层传输收到的原始字节流 |
| `m_readPosition` | `int` | `QMqttConnection` | 记录当前解析位置 |
| `m_missingData` | `qint64` | `QMqttConnection` | 记录当前控制报文还差多少字节才能完整解析 |
| `m_receiveAliases` | `QVector<QMqttTopicName>` | `QMqttConnection` | 保存服务端发来的 Topic Alias 到真实主题名映射 |
| `m_publishAliases` | `QVector<QMqttTopicName>` | `QMqttConnection` | 保存客户端发送侧的 Topic Alias 映射 |
| `m_pingTimer` | `QBasicTimer` | `QMqttConnection` | 自动 keep-alive 定时器 |
| `m_pingTimeout` | `int` | `QMqttConnection` | 记录未响应 ping 的累计情况，用于判断连接异常 |

## 11. 关键算法与流程设计

### 11.1 CONNECT 报文组装

`QMqttConnection::sendControlConnect()` 会先写入协议名和协议版本，再根据客户端配置设置 connect flags，例如 clean session、will、username、password。随后写入 keep-alive 值；如果是 MQTT 5.0，还会继续写连接属性。最后再写 payload，包括客户端 ID、遗嘱主题/消息、用户名和密码。这个函数的关键点是顺序必须严格符合 MQTT 标准，否则 Broker 会直接拒绝连接。

### 11.2 可变字节整数解析

MQTT 的 Remaining Length 采用 Variable Byte Integer 编码。发送时 `QMqttControlPacket::serializePayload()` 和 `appendRawVariableInteger()` 会循环做 `% 128` 与 `/ 128`，并用最高位表示“后面还有字节”；接收时 `QMqttConnection::readVariableByteInteger()` 则按相反方向逐字节解析。这个算法的价值在于能够用 1 到 4 个字节表达不同大小的报文体长度。

### 11.3 QoS 1 / QoS 2 确认链路

QoS 1 的算法相对简单：发送 `PUBLISH` 后把消息放进 `m_pendingMessages`，等收到 `PUBACK` 再删除并发出 `messageSent()`。QoS 2 更复杂：先收到 `PUBREC`，把消息转移到 `m_pendingReleaseMessages`，再发送 `PUBREL`，最后收到 `PUBCOMP` 才算完成。这个设计依赖两个哈希表分阶段追踪消息状态，是整个模块里最典型的可靠传输状态机。

### 11.4 SUBSCRIBE / UNSUBSCRIBE 生命周期

订阅时模块会先创建 `QMqttSubscription` 对象，把状态设为 `SubscriptionPending`，然后以 packet identifier 为键放进 `m_pendingSubscriptionAck`。收到 `SUBACK` 后，再根据 Reason Code 判断是成功、降级 QoS 还是失败。如果成功，就把订阅稳定保存在 `m_activeSubscriptions` 中。取消订阅走相同思路，只是待确认表变成 `m_pendingUnsubscriptions`，确认报文变成 `UNSUBACK`。

### 11.5 Topic Filter 匹配算法

`QMqttTopicFilter::match()` 先做合法性检查，再按三种情况处理：完全相等、`#` 多级通配、`+` 单级通配。带 `#` 时直接比较前缀；带 `+` 时会把过滤器和主题分别按 `/` 切分成 level 数组，并逐级比较，只有 `+` 位置允许跳过。这套实现不复杂，但正是 MQTT 订阅模型能工作的基础。

### 11.6 Topic Alias 机制

MQTT 5.0 中，重复发送长主题会浪费带宽，因此 QtMqtt 用 `m_publishAliases` 和 `m_receiveAliases` 实现主题别名缓存。发送时，如果用户显式指定 alias 或自动映射命中，就可以只发送 alias 而省略主题字符串；接收时，如果收到的是空主题加 alias，客户端就会从 `m_receiveAliases` 恢复出真实主题。这个设计用空间换网络带宽，对遥测场景很有价值。

### 11.7 自动/手动 Keep Alive

自动模式下，`QMqttConnection::timerEvent()` 会定时触发 `sendControlPingRequest()`；手动模式下，应用必须自己调用 `requestPing()`。这两个模式共用同一套底层 ping 发送逻辑，但只有自动模式会接管时钟。测试证明如果手动模式下超时不发 ping，Broker 会主动断开连接。

### 11.8 MQTT 5 属性读写

MQTT 5 把很多元数据做成了可选属性，QtMqtt 的实现策略是“公共属性类负责持有值，`QMqttConnection` 负责读写二进制表示”。例如 `writeConnectProperties()`、`writePublishProperties()`、`readConnackProperties()`、`readPublishProperties()` 等函数会在网络边界把对象转换成报文字节流，或把报文还原成对象。这样公共 API 比较干净，协议层也有集中入口。

## 12. 公共 API 接口说明

### 12.1 `QMqttClient`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `QMqttClient(QObject *parent = nullptr)` | `QMqttClient` | `parent` | 对象实例 | 创建 MQTT 客户端对象 | 构造时会创建私有对象并绑定 `QMqttConnection` |
| `setTransport(QIODevice *device, TransportType transport)` | `QMqttClient` | 自定义传输对象、传输类型 | 无 | 接管外部传输层 | 只能在 `Disconnected` 状态下调用 |
| `transport() const` | `QMqttClient` | 无 | `QIODevice *` | 返回当前传输对象 | 可能是外部传入，也可能是内部创建 |
| `subscribe(const QMqttTopicFilter &topic, quint8 qos = 0)` | `QMqttClient` | `topic`、`qos` | `QMqttSubscription *` | 以 MQTT 3/基础方式创建订阅 | 仅 `Connected` 状态下成功 |
| `subscribe(const QMqttTopicFilter &topic, const QMqttSubscriptionProperties &properties, quint8 qos = 0)` | `QMqttClient` | `topic`、`properties`、`qos` | `QMqttSubscription *` | 以 MQTT 5 属性创建订阅 | 非 MQTT 5 时属性不会传给 Broker |
| `unsubscribe(const QMqttTopicFilter &topic)` | `QMqttClient` | `topic` | 无 | 取消订阅 | 走默认取消订阅属性 |
| `unsubscribe(const QMqttTopicFilter &topic, const QMqttUnsubscriptionProperties &properties)` | `QMqttClient` | `topic`、`properties` | 无 | 取消订阅并附加用户属性 | MQTT 5 时属性有效 |
| `publish(const QMqttTopicName &topic, const QByteArray &message = QByteArray(), quint8 qos = 0, bool retain = false)` | `QMqttClient` | `topic`、`message`、`qos`、`retain` | `qint32` | 发布消息 | 返回消息 ID；失败时返回 `-1` |
| `publish(const QMqttTopicName &topic, const QMqttPublishProperties &properties, const QByteArray &message = QByteArray(), quint8 qos = 0, bool retain = false)` | `QMqttClient` | `topic`、`properties`、`message`、`qos`、`retain` | `qint32` | 发布带 MQTT 5 属性的消息 | QoS 必须为 `0~2`，且必须已连接 |
| `requestPing()` | `QMqttClient` | 无 | `bool` | 手动发送 ping 请求 | 自动 keep-alive 开启时会拒绝手动调用 |
| `connectToHost()` | `QMqttClient` | 无 | 无 | 发起普通连接 | 如果已连接或正在连接会直接返回 |
| `connectToHostEncrypted(const QString &sslPeerName)` | `QMqttClient` | `sslPeerName` | 无 | 旧版 TLS 连接接口 | 已废弃 |
| `connectToHostEncrypted(const QSslConfiguration &conf)` | `QMqttClient` | `conf` | 无 | 使用指定 TLS 配置发起连接 | 需要 Qt 启用 SSL |
| `disconnectFromHost()` | `QMqttClient` | 无 | 无 | 主动断开连接 | 连接中会直接关闭底层传输 |
| `hostname() const / setHostname(const QString &hostname)` | `QMqttClient` | 主机名 | `QString` / 无 | 读写 Broker 主机 | 只能在未连接时修改 |
| `port() const / setPort(quint16 port)` | `QMqttClient` | 端口 | `quint16` / 无 | 读写 Broker 端口 | 只能在未连接时修改 |
| `clientId() const / setClientId(const QString &clientId)` | `QMqttClient` | 客户端 ID | `QString` / 无 | 读写客户端标识 | 未设置时会自动生成；连接中不可改 |
| `keepAlive() const / setKeepAlive(quint16 keepAlive)` | `QMqttClient` | 秒数 | `quint16` / 无 | 读写保活间隔 | 连接中不可改 |
| `protocolVersion() const / setProtocolVersion(ProtocolVersion protocolVersion)` | `QMqttClient` | 协议版本 | `ProtocolVersion` / 无 | 读写 MQTT 协议版本 | 仅接受 3、4、5 对应值 |
| `state() const / setState(ClientState state)` | `QMqttClient` | 客户端状态 | `ClientState` / 无 | 获取或内部更新状态 | `setState()` 同时会发出 `connected()` / `disconnected()` |
| `error() const / setError(ClientError error)` | `QMqttClient` | 错误码 | `ClientError` / 无 | 获取或内部更新错误 | 通常由协议层驱动 |
| `username() const / setUsername(const QString &username)` | `QMqttClient` | 用户名 | `QString` / 无 | 读写用户名 | 连接中不可改 |
| `password() const / setPassword(const QString &password)` | `QMqttClient` | 密码 | `QString` / 无 | 读写密码 | 连接中不可改 |
| `cleanSession() const / setCleanSession(bool cleanSession)` | `QMqttClient` | 会话标志 | `bool` / 无 | 控制是否使用干净会话 | 连接中不可改 |
| `willTopic() const / setWillTopic(const QString &willTopic)` | `QMqttClient` | 遗嘱主题 | `QString` / 无 | 配置遗嘱主题 | 连接前设置 |
| `willMessage() const / setWillMessage(const QByteArray &willMessage)` | `QMqttClient` | 遗嘱消息 | `QByteArray` / 无 | 配置遗嘱消息体 | 连接前设置 |
| `willQoS() const / setWillQoS(quint8 willQoS)` | `QMqttClient` | 遗嘱 QoS | `quint8` / 无 | 配置遗嘱 QoS | 连接前设置 |
| `willRetain() const / setWillRetain(bool willRetain)` | `QMqttClient` | retain 标志 | `bool` / 无 | 配置遗嘱是否保留 | 连接前设置 |
| `autoKeepAlive() const / setAutoKeepAlive(bool autoKeepAlive)` | `QMqttClient` | 自动保活标志 | `bool` / 无 | 读写自动保活模式 | 连接中不可改 |
| `setConnectionProperties(const QMqttConnectionProperties &prop) / connectionProperties() const` | `QMqttClient` | 连接属性对象 | 无 / `QMqttConnectionProperties` | 设置或获取客户端要发送的 MQTT 5 连接属性 | 只在 MQTT 5 有意义 |
| `setLastWillProperties(const QMqttLastWillProperties &prop) / lastWillProperties() const` | `QMqttClient` | 遗嘱属性对象 | 无 / `QMqttLastWillProperties` | 设置或获取遗嘱扩展属性 | 只在 MQTT 5 有意义 |
| `serverConnectionProperties() const` | `QMqttClient` | 无 | `QMqttServerConnectionProperties` | 获取 Broker 在 `CONNACK` 中返回的属性 | 连接建立或失败后可用于诊断 |
| `authenticate(const QMqttAuthenticationProperties &prop)` | `QMqttClient` | 认证属性 | 无 | 响应或发起 MQTT 5 增强认证 | 仅 MQTT 5 且不能处于断开状态 |
| `connected()`、`disconnected()`、`messageReceived(...)`、`messageStatusChanged(...)`、`messageSent(...)`、`pingResponseReceived()`、`brokerSessionRestored()`、`authenticationRequested(...)`、`authenticationFinished(...)` | `QMqttClient` | 对应信号参数 | 信号 | 向应用层发布连接、收发与认证事件 | 由协议层触发 |

### 12.2 `QMqttSubscription`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `~QMqttSubscription()` | `QMqttSubscription` | 无 | 无 | 销毁订阅对象 | 若仍处于已订阅状态，会自动触发取消订阅 |
| `state() const` | `QMqttSubscription` | 无 | `SubscriptionState` | 返回订阅状态 | 状态由 `SUBACK/UNSUBACK` 更新 |
| `topic() const` | `QMqttSubscription` | 无 | `QMqttTopicFilter` | 返回当前订阅主题过滤器 | 共享订阅时内部可能保存剥离后的真实过滤器 |
| `qos() const` | `QMqttSubscription` | 无 | `quint8` | 返回订阅 QoS | Broker 可能降级 QoS |
| `reason() const` | `QMqttSubscription` | 无 | `QString` | 返回订阅原因字符串 | 主要用于 MQTT 5 |
| `reasonCode() const` | `QMqttSubscription` | 无 | `QMqtt::ReasonCode` | 返回订阅结果码 | 成功时也会用它表达最终 QoS |
| `userProperties() const` | `QMqttSubscription` | 无 | `QMqttUserProperties` | 返回服务端随订阅结果附带的用户属性 | MQTT 5 有效 |
| `isSharedSubscription() const` | `QMqttSubscription` | 无 | `bool` | 判断是否共享订阅 | 依赖主题过滤器格式 |
| `sharedSubscriptionName() const` | `QMqttSubscription` | 无 | `QString` | 返回共享订阅组名 | MQTT 5 才有意义 |
| `unsubscribe()` | `QMqttSubscription` | 无 | 无 | 通过所属 `QMqttClient` 取消当前订阅 | 对共享实例有影响 |
| `stateChanged(...)`、`qosChanged(quint8)`、`messageReceived(QMqttMessage)` | `QMqttSubscription` | 对应信号参数 | 信号 | 对外通知订阅状态变化和收到消息 | `qosChanged` 只在 Broker 回落 QoS 时触发 |

### 12.3 `QMqttMessage`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `QMqttMessage()`、`QMqttMessage(const QMqttMessage &other)`、`operator=(const QMqttMessage &other)`、`~QMqttMessage()` | `QMqttMessage` | 复制源对象等 | 对象实例 / 引用 | 创建、复制和管理消息值对象 | 由模块内部创建并通过信号传给用户 |
| `operator==(const QMqttMessage &other) const`、`operator!=(const QMqttMessage &other) const` | `QMqttMessage` | 比较对象 | `bool` | 判断两个消息值是否相等 | 值语义比较 |
| `payload() const` | `QMqttMessage` | 无 | `const QByteArray &` | 返回消息体 | 可能包含二进制和 `\0` |
| `qos() const` | `QMqttMessage` | 无 | `quint8` | 返回消息 QoS | 由 Broker 发送的实际消息决定 |
| `id() const` | `QMqttMessage` | 无 | `quint16` | 返回消息标识 | 仅 QoS>0 时通常有值 |
| `topic() const` | `QMqttMessage` | 无 | `QMqttTopicName` | 返回实际匹配到的主题名 | 不含通配符 |
| `duplicate() const` | `QMqttMessage` | 无 | `bool` | 标记是否为重发消息 | QoS 1/2 可能为真 |
| `retain() const` | `QMqttMessage` | 无 | `bool` | 标记是否为保留消息 | 新订阅者首次收到的状态消息常见 |
| `publishProperties() const` | `QMqttMessage` | 无 | `QMqttPublishProperties` | 返回消息附带的发布属性 | MQTT 5 有效 |

### 12.4 `QMqttAuthenticationProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `QMqttAuthenticationProperties()`、拷贝构造、赋值、析构 | `QMqttAuthenticationProperties` | 属性值对象 | 对象实例 | 认证属性值类型 | MQTT 5 使用 |
| `authenticationMethod() const / setAuthenticationMethod(const QString &method)` | `QMqttAuthenticationProperties` | `method` | `QString` / 无 | 读写认证方法名 | 例如增强认证方法 |
| `authenticationData() const / setAuthenticationData(const QByteArray &adata)` | `QMqttAuthenticationProperties` | `adata` | `QByteArray` / 无 | 读写认证数据 | 通常依赖认证方法 |
| `reason() const / setReason(const QString &r)` | `QMqttAuthenticationProperties` | `r` | `QString` / 无 | 读写认证过程原因字符串 | 主要用于诊断 |
| `userProperties() const / setUserProperties(const QMqttUserProperties &user)` | `QMqttAuthenticationProperties` | 用户属性列表 | `QMqttUserProperties` / 无 | 读写附加用户属性 | MQTT 5 使用 |

### 12.5 `QMqttLastWillProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| 构造、拷贝、赋值、析构 | `QMqttLastWillProperties` | 属性值对象 | 对象实例 | 承载遗嘱扩展属性 | MQTT 5 使用 |
| `willDelayInterval() const / setWillDelayInterval(quint32 delay)` | `QMqttLastWillProperties` | `delay` | `quint32` / 无 | 设置遗嘱延迟发送秒数 | 连接前设置 |
| `payloadFormatIndicator() const / setPayloadFormatIndicator(QMqtt::PayloadFormatIndicator p)` | `QMqttLastWillProperties` | 格式枚举 | 枚举 / 无 | 声明遗嘱消息体格式 | MQTT 5 使用 |
| `messageExpiryInterval() const / setMessageExpiryInterval(quint32 expiry)` | `QMqttLastWillProperties` | `expiry` | `quint32` / 无 | 设置遗嘱过期时间 | Broker 转发期间生效 |
| `contentType() const / setContentType(const QString &content)` | `QMqttLastWillProperties` | `content` | `QString` / 无 | 设置内容类型 | 请求-响应式场景常用 |
| `responseTopic() const / setResponseTopic(const QString &response)` | `QMqttLastWillProperties` | `response` | `QString` / 无 | 设置响应主题 | MQTT 5 使用 |
| `correlationData() const / setCorrelationData(const QByteArray &correlation)` | `QMqttLastWillProperties` | `correlation` | `QByteArray` / 无 | 设置关联数据 | 便于上下文关联 |
| `userProperties() const / setUserProperties(const QMqttUserProperties &properties)` | `QMqttLastWillProperties` | 用户属性列表 | `QMqttUserProperties` / 无 | 设置附加属性 | MQTT 5 使用 |

### 12.6 `QMqttConnectionProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| 构造、拷贝、赋值、析构 | `QMqttConnectionProperties` | 属性值对象 | 对象实例 | 承载客户端连接属性 | MQTT 5 使用 |
| `sessionExpiryInterval() const / setSessionExpiryInterval(quint32 expiry)` | `QMqttConnectionProperties` | `expiry` | `quint32` / 无 | 设置会话过期时间 | `0` 表示连接结束即清理 |
| `maximumReceive() const / setMaximumReceive(quint16 maximumReceive)` | `QMqttConnectionProperties` | `maximumReceive` | `quint16` / 无 | 限制并发 QoS1/2 接收数量 | `0` 非法 |
| `maximumPacketSize() const / setMaximumPacketSize(quint32 packetSize)` | `QMqttConnectionProperties` | `packetSize` | `quint32` / 无 | 限制报文最大尺寸 | `0` 非法 |
| `maximumTopicAlias() const / setMaximumTopicAlias(quint16 alias)` | `QMqttConnectionProperties` | `alias` | `quint16` / 无 | 设置可接受的最大 Topic Alias | `0` 表示不接受 |
| `requestResponseInformation() const / setRequestResponseInformation(bool response)` | `QMqttConnectionProperties` | `response` | `bool` / 无 | 请求服务端返回响应信息 | MQTT 5 使用 |
| `requestProblemInformation() const / setRequestProblemInformation(bool problem)` | `QMqttConnectionProperties` | `problem` | `bool` / 无 | 请求服务端返回问题详情 | 默认允许更多诊断信息 |
| `userProperties() const / setUserProperties(const QMqttUserProperties &properties)` | `QMqttConnectionProperties` | 用户属性列表 | `QMqttUserProperties` / 无 | 设置连接阶段附加属性 | MQTT 5 使用 |
| `authenticationMethod() const / setAuthenticationMethod(const QString &authMethod)` | `QMqttConnectionProperties` | `authMethod` | `QString` / 无 | 指定认证方法 | 与增强认证联动 |
| `authenticationData() const / setAuthenticationData(const QByteArray &authData)` | `QMqttConnectionProperties` | `authData` | `QByteArray` / 无 | 指定认证初始数据 | 需配合认证方法使用 |

### 12.7 `QMqttServerConnectionProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| 构造、拷贝、赋值、析构 | `QMqttServerConnectionProperties` | 属性值对象 | 对象实例 | 承载服务端返回的连接属性 | 由 `CONNACK` 解析得到 |
| `availableProperties() const` | `QMqttServerConnectionProperties` | 无 | `ServerPropertyDetails` | 返回哪些服务端属性实际存在 | 用于判断默认值与显式值 |
| `isValid() const` | `QMqttServerConnectionProperties` | 无 | `bool` | 判断是否收到了有效服务端属性 | 连上或失败后可检查 |
| `maximumQoS() const` | `QMqttServerConnectionProperties` | 无 | `quint8` | 服务端允许的最高 QoS | 发送超出范围会构成协议错误 |
| `retainAvailable() const` | `QMqttServerConnectionProperties` | 无 | `bool` | 是否支持 retain | 默认真 |
| `clientIdAssigned() const` | `QMqttServerConnectionProperties` | 无 | `bool` | 服务端是否重新分配了客户端 ID | 常见于空 ClientId |
| `reason() const / reasonCode() const` | `QMqttServerConnectionProperties` | 无 | `QString` / `QMqtt::ReasonCode` | 返回连接结果说明 | 用于诊断连接失败或能力协商 |
| `wildcardSupported() const` | `QMqttServerConnectionProperties` | 无 | `bool` | 是否支持通配订阅 | 默认真 |
| `subscriptionIdentifierSupported() const` | `QMqttServerConnectionProperties` | 无 | `bool` | 是否支持 Subscription Identifier | MQTT 5 特性 |
| `sharedSubscriptionSupported() const` | `QMqttServerConnectionProperties` | 无 | `bool` | 是否支持共享订阅 | MQTT 5 特性 |
| `serverKeepAlive() const` | `QMqttServerConnectionProperties` | 无 | `quint16` | 服务端要求的 keep-alive 秒数 | 可覆盖客户端设定 |
| `responseInformation() const` | `QMqttServerConnectionProperties` | 无 | `QString` | 返回响应信息 | MQTT 5 特性 |
| `serverReference() const` | `QMqttServerConnectionProperties` | 无 | `QString` | 返回备用服务端地址 | 常与 `UseAnotherServer`/`ServerMoved` 配合 |

### 12.8 `QMqttPublishProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| 构造、拷贝、赋值、析构 | `QMqttPublishProperties` | 属性值对象 | 对象实例 | 承载发布属性 | MQTT 5 使用 |
| `availableProperties() const` | `QMqttPublishProperties` | 无 | `PublishPropertyDetails` | 返回哪些发布属性已显式设置 | 编码时依赖这个标记 |
| `payloadFormatIndicator() const / setPayloadFormatIndicator(QMqtt::PayloadFormatIndicator indicator)` | `QMqttPublishProperties` | 格式枚举 | 枚举 / 无 | 设置消息体格式 | MQTT 5 使用 |
| `messageExpiryInterval() const / setMessageExpiryInterval(quint32 interval)` | `QMqttPublishProperties` | `interval` | `quint32` / 无 | 设置消息有效期 | 超时后 Broker 应丢弃 |
| `topicAlias() const / setTopicAlias(quint16 alias)` | `QMqttPublishProperties` | `alias` | `quint16` / 无 | 设置 Topic Alias | `0` 非法，且不能超出服务端上限 |
| `responseTopic() const / setResponseTopic(const QString &topic)` | `QMqttPublishProperties` | `topic` | `QString` / 无 | 设置响应主题 | 请求-响应式消息常用 |
| `correlationData() const / setCorrelationData(const QByteArray &correlation)` | `QMqttPublishProperties` | `correlation` | `QByteArray` / 无 | 设置关联数据 | 便于关联应答 |
| `userProperties() const / setUserProperties(const QMqttUserProperties &properties)` | `QMqttPublishProperties` | 用户属性列表 | `QMqttUserProperties` / 无 | 设置附加属性 | MQTT 5 使用 |
| `subscriptionIdentifiers() const / setSubscriptionIdentifiers(const QList<quint32> &ids)` | `QMqttPublishProperties` | `ids` | `QList<quint32>` / 无 | 返回或设置匹配订阅标识 | 客户端主动发送时不能包含该属性 |
| `contentType() const / setContentType(const QString &type)` | `QMqttPublishProperties` | `type` | `QString` / 无 | 设置内容类型 | MQTT 5 使用 |

### 12.9 `QMqttMessageStatusProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| 构造、拷贝、赋值、析构 | `QMqttMessageStatusProperties` | 属性值对象 | 对象实例 | 承载投递状态附加信息 | 由协议层填充 |
| `reasonCode() const` | `QMqttMessageStatusProperties` | 无 | `QMqtt::ReasonCode` | 返回投递过程原因码 | 常见于 QoS ACK 或错误 |
| `reason() const` | `QMqttMessageStatusProperties` | 无 | `QString` | 返回投递过程原因字符串 | MQTT 5 使用 |
| `userProperties() const` | `QMqttMessageStatusProperties` | 无 | `QMqttUserProperties` | 返回投递过程用户属性 | MQTT 5 使用 |

### 12.10 `QMqttSubscriptionProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| 构造、拷贝、赋值、析构 | `QMqttSubscriptionProperties` | 属性值对象 | 对象实例 | 承载订阅属性 | MQTT 5 使用 |
| `userProperties() const / setUserProperties(const QMqttUserProperties &user)` | `QMqttSubscriptionProperties` | 用户属性 | `QMqttUserProperties` / 无 | 设置订阅附加属性 | MQTT 5 使用 |
| `subscriptionIdentifier() const / setSubscriptionIdentifier(quint32 id)` | `QMqttSubscriptionProperties` | `id` | `quint32` / 无 | 设置订阅标识 | 便于服务端回传匹配来源 |

### 12.11 `QMqttUnsubscriptionProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| 构造、拷贝、赋值、析构 | `QMqttUnsubscriptionProperties` | 属性值对象 | 对象实例 | 承载取消订阅属性 | MQTT 5 使用 |
| `userProperties() const / setUserProperties(const QMqttUserProperties &user)` | `QMqttUnsubscriptionProperties` | 用户属性 | `QMqttUserProperties` / 无 | 设置取消订阅附加属性 | MQTT 5 使用 |

### 12.12 `QMqttTopicFilter`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `QMqttTopicFilter(const QString &filter = QString())`、`QMqttTopicFilter(const QLatin1String &filter)`、拷贝构造、赋值、`swap()`、析构 | `QMqttTopicFilter` | 过滤器字符串或对象 | 对象实例 / 引用 | 构造和管理主题过滤器值对象 | 用于订阅和匹配 |
| `filter() const / setFilter(const QString &filter)` | `QMqttTopicFilter` | `filter` | `QString` / 无 | 读写过滤器字符串 | 支持 `+`、`#`、共享订阅格式 |
| `sharedSubscriptionName() const` | `QMqttTopicFilter` | 无 | `QString` | 解析 `$share/{name}/{topicfilter}` 中的共享组名 | MQTT 5 共享订阅相关 |
| `isValid() const` | `QMqttTopicFilter` | 无 | `bool` | 校验过滤器是否合法 | 检查长度、通配符位置、共享订阅语法 |
| `match(const QMqttTopicName &name, MatchOptions matchOptions = NoMatchOption) const` | `QMqttTopicFilter` | 主题名、匹配选项 | `bool` | 判断过滤器是否匹配主题 | 订阅消息分发的核心函数 |
| `operator==`、`operator!=`、`operator<`、`qHash(...)`、流操作符、调试输出 | `QMqttTopicFilter` | 另一个过滤器或流对象 | `bool`、哈希值、流引用 | 支持容器存储、比较、序列化和日志输出 | 用于 `QHash` 和调试 |

### 12.13 `QMqttTopicName`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `QMqttTopicName(const QString &name = QString())`、`QMqttTopicName(const QLatin1String &name)`、拷贝构造、赋值、`swap()`、析构 | `QMqttTopicName` | 主题字符串或对象 | 对象实例 / 引用 | 构造和管理主题名值对象 | 用于发布和接收 |
| `name() const / setName(const QString &name)` | `QMqttTopicName` | `name` | `QString` / 无 | 读写主题字符串 | 发布时不能带通配符 |
| `isValid() const` | `QMqttTopicName` | 无 | `bool` | 校验主题名是否合法 | 检查长度、空字符、`+/#` |
| `levelCount() const` | `QMqttTopicName` | 无 | `int` | 计算主题层级数量 | 按 `/` 分层 |
| `levels() const` | `QMqttTopicName` | 无 | `QStringList` | 返回分层结果 | 便于业务层处理主题路径 |
| `operator==`、`operator!=`、`operator<`、`qHash(...)`、流操作符、调试输出 | `QMqttTopicName` | 另一个主题名或流对象 | `bool`、哈希值、流引用 | 支持比较、容器、序列化和日志 | 用于值对象语义 |

### 12.14 `QMqttStringPair` 与 `QMqttUserProperties`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `QMqttStringPair()`、`QMqttStringPair(const QString &name, const QString &value)`、拷贝构造、赋值、析构 | `QMqttStringPair` | 名称和值 | 对象实例 / 引用 | 表达 MQTT 5 用户属性中的一对字符串 | MQTT 5 使用 |
| `name() const / setName(const QString &n)` | `QMqttStringPair` | `n` | `QString` / 无 | 读写键名 | 用户属性键 |
| `value() const / setValue(const QString &v)` | `QMqttStringPair` | `v` | `QString` / 无 | 读写值 | 用户属性值 |
| `operator==`、`operator!=`、调试输出 | `QMqttStringPair` | 另一个字符串对 | `bool`、调试流 | 支持比较和日志 | 值语义 |
| `class QMqttUserProperties : public QVector<QMqttStringPair>` | `QMqttUserProperties` | 若干 `QMqttStringPair` | 向量容器 | 表达一组用户属性 | 作为多个属性类的成员使用 |

### 12.15 `namespace QMqtt`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `enum class PayloadFormatIndicator` | `qmqttglobal.h` | 枚举值 | 枚举 | 声明消息体格式，例如 `Unspecified`、`UTF8Encoded` | 主要给 MQTT 5 属性类使用 |
| `enum class MessageStatus` | `qmqttglobal.h` | 枚举值 | 枚举 | 描述消息投递状态，如 `Published`、`Acknowledged`、`Received`、`Released`、`Completed` | 通过 `messageStatusChanged()` 对外暴露 |
| `enum class ReasonCode` | `qmqttglobal.h` | 枚举值 | 枚举 | 描述连接、订阅、发布等流程中的原因码 | MQTT 5 中非常重要 |

## 13. 私有实现接口说明

### 13.1 `QMqttConnection`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `setTransport(QIODevice *device, QMqttClient::TransportType transport)` | `QMqttConnection` | 设备、传输类型 | 无 | 设置底层传输并建立信号连接 | 切换时会断开旧传输 |
| `transport() const` | `QMqttConnection` | 无 | `QIODevice *` | 返回当前传输对象 | 供客户端层读取 |
| `ensureTransport(bool createSecureIfNeeded = false)` | `QMqttConnection` | 是否创建 TLS | `bool` | 创建内部 Socket 或确认已有传输可用 | 需要主机和端口配置齐全 |
| `ensureTransportOpen(const QString &sslPeerName = QString())` | `QMqttConnection` | `sslPeerName` | `bool` | 打开 `QIODevice` 或发起 TCP/TLS 连接 | 若使用自定义 `QIODevice`，只负责打开不负责联网 |
| `sendControlConnect()` | `QMqttConnection` | 无 | `bool` | 发送 `CONNECT` 报文 | 连接建立阶段调用 |
| `sendControlAuthenticate(const QMqttAuthenticationProperties &properties)` | `QMqttConnection` | 认证属性 | `bool` | 发送 `AUTH` 报文 | 仅 MQTT 5 使用 |
| `sendControlPublish(const QMqttTopicName &topic, const QByteArray &message, quint8 qos, bool retain, const QMqttPublishProperties &properties)` | `QMqttConnection` | 主题、消息、QoS、retain、属性 | `qint32` | 发送 `PUBLISH` 报文并登记待确认状态 | 成功时返回 packet identifier |
| `sendControlPublishAcknowledge(quint16 id)` | `QMqttConnection` | `id` | `bool` | 发送 `PUBACK` | 收到 QoS1 消息时使用 |
| `sendControlPublishRelease(quint16 id)` | `QMqttConnection` | `id` | `bool` | 发送 `PUBREL` | QoS2 发送/接收流程使用 |
| `sendControlPublishReceive(quint16 id)` | `QMqttConnection` | `id` | `bool` | 发送 `PUBREC` | 收到 QoS2 消息时使用 |
| `sendControlPublishComp(quint16 id)` | `QMqttConnection` | `id` | `bool` | 发送 `PUBCOMP` | QoS2 最终确认 |
| `sendControlSubscribe(const QMqttTopicFilter &topic, quint8 qos, const QMqttSubscriptionProperties &properties)` | `QMqttConnection` | 过滤器、QoS、属性 | `QMqttSubscription *` | 创建订阅对象并发送 `SUBSCRIBE` | 会登记待确认表和活动订阅表 |
| `sendControlUnsubscribe(const QMqttTopicFilter &topic, const QMqttUnsubscriptionProperties &properties)` | `QMqttConnection` | 过滤器、属性 | `bool` | 发送 `UNSUBSCRIBE` | 不存在的活动订阅会失败 |
| `sendControlPingRequest(bool isAuto = true)` | `QMqttConnection` | 是否自动 ping | `bool` | 发送 `PINGREQ` | 手动模式和自动模式共用 |
| `sendControlDisconnect()` | `QMqttConnection` | 无 | `bool` | 发送 `DISCONNECT` | 优雅断开连接 |
| `setClientPrivate(QMqttClientPrivate *clientPrivate)` | `QMqttConnection` | 私有对象指针 | 无 | 回填宿主客户端上下文 | 构造后初始化时调用 |
| `unusedPacketIdentifier() const` | `QMqttConnection` | 无 | `quint16` | 查找未使用的消息 ID | 供 publish/subscribe 使用 |
| `cleanSubscriptions()` | `QMqttConnection` | 无 | 无 | 清空订阅状态 | clean session 时连接前调用 |
| `transportConnectionEstablished()` | `QMqttConnection` | 无 | 无 | 传输层建连后的槽函数 | 会继续发送 `CONNECT` |
| `transportConnectionClosed()` | `QMqttConnection` | 无 | 无 | 传输层关闭后的槽函数 | 会触发断开状态清理 |
| `transportReadReady()` | `QMqttConnection` | 无 | 无 | 收到字节流后的槽函数 | 触发 `processData()` |
| `transportError(QAbstractSocket::SocketError e)` | `QMqttConnection` | Socket 错误 | 无 | 把底层错误映射到客户端错误 | 仅 socket 类型传输有效 |
| `timerEvent(QTimerEvent *event)` | `QMqttConnection` | 定时器事件 | 无 | 处理 keep-alive 定时器 | 自动 ping 使用 |
| `processData()` / `processDataHelper()` | `QMqttConnection` | 无 | 无 / `bool` | 从读取缓冲区循环解析控制报文 | 整个接收链路的核心 |
| `readBuffer(char *data, quint64 size)`、`readBuffer(quint64 size)`、`readBufferTyped<T>(...)` | `QMqttConnection` | 目标缓存、长度 | `bool` / `QByteArray` / 模板值 | 从内部缓冲区按 MQTT 类型读取数据 | 用于解析整数、字符串、二进制字段 |
| `readVariableByteInteger(qint64 *dataSize = nullptr)` | `QMqttConnection` | 剩余长度指针 | `qint32` | 解析 MQTT 变长整数 | Remaining Length 与部分属性读取都依赖它 |
| `readAuthProperties(...)`、`readConnackProperties(...)`、`readMessageStatusProperties(...)`、`readPublishProperties(...)`、`readSubscriptionProperties(...)` | `QMqttConnection` | 属性对象引用 | 无 | 把报文中的属性解析到对象 | MQTT 5 使用 |
| `writeConnectProperties()`、`writeLastWillProperties() const`、`writePublishProperties(...)`、`writeSubscriptionProperties(...)`、`writeUnsubscriptionProperties(...)`、`writeAuthenticationProperties(...)` | `QMqttConnection` | 属性对象 | `QByteArray` | 把属性对象编码成 MQTT 5 属性字节串 | 发送前调用 |
| `finalize_auth()`、`finalize_connack()`、`finalize_suback()`、`finalize_unsuback()`、`finalize_publish()`、`finalize_pubAckRecRelComp()`、`finalize_pingresp()` | `QMqttConnection` | 无 | 无 | 完成不同控制报文的语义处理 | 已知包类型且数据完整时调用 |
| `closeConnection(QMqttClient::ClientError error)` | `QMqttConnection` | 客户端错误码 | 无 | 关闭连接并回收状态 | 协议错误和底层异常都会走这里 |
| `writePacketToTransport(const QMqttControlPacket &p)` | `QMqttConnection` | 控制报文对象 | `bool` | 把完整控制报文写到传输层 | 发送路径的最后一步 |

### 13.2 `QMqttControlPacket`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| 构造函数三组：默认、`QMqttControlPacket(quint8 header)`、`QMqttControlPacket(quint8 header, const QByteArray &pay)` | `QMqttControlPacket` | 头字节、负载 | 对象实例 | 创建控制报文包装器 | 供协议层按报文类型构造 |
| `clear()` | `QMqttControlPacket` | 无 | 无 | 清空头和负载 | 重用对象时使用 |
| `setHeader(quint8 h)` / `header() const` | `QMqttControlPacket` | `h` | 无 / `quint8` | 设置或读取固定头 | 会校验 header 合法性 |
| `append(char value)`、`append(quint16 value)`、`append(quint32 value)` | `QMqttControlPacket` | 标量值 | 无 | 以 MQTT 网络字节序追加数据 | 用于拼接 variable header/payload |
| `append(const QByteArray &data)` | `QMqttControlPacket` | 二进制数据 | 无 | 先写两字节长度再写内容 | 适合 MQTT UTF-8 字符串和二进制字段 |
| `appendRaw(const QByteArray &data)` | `QMqttControlPacket` | 原始字节串 | 无 | 直接追加字节 | 用于属性块和已有缓冲 |
| `appendRawVariableInteger(quint32 value)` | `QMqttControlPacket` | 变长整数值 | 无 | 以 MQTT Variable Byte Integer 编码追加 | 属性长度等场景使用 |
| `serialize() const` | `QMqttControlPacket` | 无 | `QByteArray` | 序列化完整控制报文 | 包括 header 和 payload length |
| `serializePayload() const` | `QMqttControlPacket` | 无 | `QByteArray` | 序列化剩余长度和负载 | `serialize()` 的一部分 |
| `payload() const` | `QMqttControlPacket` | 无 | `QByteArray` | 返回当前负载 | 调试和中间处理可用 |

### 13.3 `QMqttClientPrivate`

| 接口/函数 | 所在类或文件 | 输入参数 | 输出/返回 | 接口功能 | 关键约束/调用时机 |
| --- | --- | --- | --- | --- | --- |
| `QMqttClientPrivate(QMqttClient *c)` | `QMqttClientPrivate` | 公共客户端对象指针 | 对象实例 | 初始化默认状态、随机客户端 ID、测试环境变量覆盖 | 构造 `QMqttClient` 时调用 |
| `~QMqttClientPrivate()` | `QMqttClientPrivate` | 无 | 无 | 私有对象析构 | 生命周期跟随 `QMqttClient` |
| `setStateAndError(QMqttClient::ClientState s, QMqttClient::ClientError e = QMqttClient::NoError)` | `QMqttClientPrivate` | 状态、错误码 | 无 | 统一更新公共对象状态与错误 | 协议层最常调用的桥接函数 |
| `setClientId(const QString &id)` | `QMqttClientPrivate` | `id` | 无 | 更新客户端 ID 并发射变更信号 | 连接前显式设置或 Broker 分配时使用 |

## 14. 设计取舍总结

QtMqtt 的设计重点不是“功能堆得特别多”，而是“让 MQTT 这个协议在 Qt 世界里变得自然可用”。它用公共 API 和私有实现分离的方式保证了稳定接口，又用对象值类型封装主题、消息和属性，最后再用自动化测试把协议行为钉住。对新手来说，最值得学习的地方是：它没有把所有复杂性暴露给应用，而是把复杂性集中在 `QMqttConnection` 这一层内部消化。
