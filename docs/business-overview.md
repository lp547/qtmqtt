# QtMqtt 项目业务功能说明

## 1. 这个项目到底是做什么的

`qtmqtt` 是 Qt 官方生态里的一个 MQTT 客户端模块，也就是“让 Qt 程序能够连上 MQTT Broker 并收发消息”的基础库。它不是一个完整的业务系统，也不是服务器端消息平台，更不是消息中间件本体；它更像一套通信能力组件，给桌面程序、嵌入式设备程序、QML 应用和测试程序提供统一的 MQTT 接口。

从“业务功能”的角度看，这个仓库解决的核心问题不是订单、支付、权限这些传统业务，而是“设备或应用之间如何用 MQTT 协议可靠通信”。它把 MQTT 标准里最常见、最重要的能力封装成 Qt 风格 API，包括连接 Broker、发布消息、订阅主题、管理 QoS、处理保留消息、遗嘱消息、认证属性和 MQTT 5.0 的扩展属性。

## 2. 这个项目服务的典型场景

MQTT 最常见的落地场景是物联网、遥测和轻量级实时通信。比如温湿度传感器把数据发布到 `sensors/house/temperature`，手机 App 或桌面监控程序订阅这个主题后就能收到更新；又比如工厂设备把运行状态发给 Broker，多个监控端或告警程序分别订阅自己关心的主题。

QtMqtt 在这些场景里扮演“客户端 SDK”的角色。业务程序不需要自己拼 MQTT 二进制报文，也不用手动维护 ACK、QoS 状态机、Topic Alias 或 keep-alive 计时器，只需要调用 `QMqttClient`、`QMqttSubscription`、`QMqttMessage` 等类就可以完成通信。

## 3. 这个仓库不做什么

这个仓库只提供 MQTT Client，不提供 MQTT Broker。也就是说，仓库里的代码负责“连到服务器并说 MQTT 语言”，但不会帮你启动一个可供别人连接的消息服务器。实际运行时还需要外部 Broker，例如 Mosquitto、EMQX、HiveMQ，或者测试里使用的 paho conformance broker。

同样，这个仓库也没有实现业务数据模型、数据库存储、权限中心、设备管理后台等上层系统。它只关注 MQTT 协议层、客户端对象模型、示例程序和测试验证。

## 4. 核心业务能力

### 4.1 连接与断开连接

项目通过 `QMqttClient` 统一管理连接生命周期。调用方可以设置主机、端口、客户端 ID、用户名密码、协议版本和 keep-alive，然后发起连接；连接建立后，库会等待 Broker 的 `CONNACK` 响应，再把客户端状态切换为已连接。断开时则会根据当前状态选择优雅发送 `DISCONNECT`，或者直接关闭底层传输。

### 4.2 发布消息

发布（Publish）是 MQTT 最核心的动作之一。业务程序调用 `publish()` 后，QtMqtt 会帮你完成主题合法性检查、报文头构造、消息 ID 分配、MQTT 5 属性编码、QoS 跟踪，以及发送后的 ACK 处理。调用者只需要关心主题、消息体、QoS 和 retain 标志。

### 4.3 订阅消息

订阅（Subscribe）用于告诉 Broker：“我想接收某个主题或主题过滤器下的消息”。项目通过 `QMqttSubscription` 表达一个订阅对象，库内部会把它放入待确认表和活动订阅表，在收到 `SUBACK` 后把状态切换为 `Subscribed`。之后只要有匹配主题的消息到来，模块就会把它分发到 `QMqttClient::messageReceived` 和对应 `QMqttSubscription::messageReceived`。

### 4.4 主题与主题过滤器

项目明确区分 `QMqttTopicName` 和 `QMqttTopicFilter`。前者表示真正发布消息时使用的主题名，不能带 `+` 或 `#`；后者表示订阅时的过滤规则，可以使用通配符和共享订阅格式。这个拆分对新手很重要，因为它从类型层面避免了“把订阅过滤器错当成发布主题”的低级错误。

### 4.5 QoS 可靠投递

QoS（Quality of Service，服务质量）决定消息传输的可靠性级别。QtMqtt 支持 MQTT 的三个标准级别：

- `QoS 0`：尽力而为，发送后不追踪确认，速度快但可能丢失。
- `QoS 1`：至少一次，会等待 `PUBACK`，可能重复但尽量不丢。
- `QoS 2`：恰好一次，需要 `PUBREC -> PUBREL -> PUBCOMP` 四步握手，最可靠也最复杂。

这个仓库的重要业务价值之一，就是把这些可靠性流程封装好了。调用者不需要自己维护状态机，但依然可以通过 `messageStatusChanged()` 看见消息进入了 `Acknowledged`、`Received`、`Released`、`Completed` 哪一步。

### 4.6 Keep Alive 保活

MQTT 客户端要周期性告诉 Broker“我还活着”。QtMqtt 默认开启自动 keep-alive，会用内部 `QBasicTimer` 定时发送 `PINGREQ`，并在收到 `PINGRESP` 后更新状态。测试还覆盖了手动保活模式，说明这个模块既支持自动心跳，也支持高级用户自己控制 ping 时机。

### 4.7 遗嘱消息（Will Message）

遗嘱消息是 MQTT 非常有代表性的业务特性。客户端在连接前可以先声明一条“如果我异常掉线，请 Broker 代我发出的消息”。比如设备离线时向监控主题发布“device lost”。QtMqtt 支持设置遗嘱主题、遗嘱消息、QoS、retain 以及 MQTT 5 的遗嘱属性，这一点在测试和 QDoc 里都有明确覆盖。

### 4.8 保留消息（Retained Message）

保留消息指 Broker 会记住某个主题的最后一条保留消息，让后来的订阅者一订阅就能马上拿到“当前状态”。这很适合状态类信息，例如设备在线状态、最新温度、最后一次告警。QtMqtt 通过 `publish(..., retain = true)` 支持这一能力，测试也验证了设置、覆盖和清空保留消息的行为。

### 4.9 MQTT 5.0 扩展能力

这个仓库不仅支持 MQTT 3.1 和 3.1.1，也支持 MQTT 5.0，所以它还覆盖了更丰富的扩展能力，例如：

- 连接属性（Connection Properties）
- 发布属性（Publish Properties）
- 订阅属性（Subscription Properties）
- 用户属性（User Properties）
- 认证属性（Authentication Properties）
- Topic Alias
- Shared Subscription
- Subscription Identifier
- Reason Code 与 Reason String

这些能力本质上是“更细粒度的协议控制”，能够让复杂业务系统更高效、更可观测，也更容易做链路追踪和请求响应式消息交互。

## 5. 典型业务流程

### 5.1 发布者流程

发布者程序先创建 `QMqttClient`，配置连接参数，然后连接 Broker。连接成功后调用 `publish()` 把消息发往指定主题。如果 QoS 大于 0，模块会继续跟踪后续 ACK，直到消息真正完成投递流程。

### 5.2 订阅者流程

订阅者程序连接 Broker 后调用 `subscribe()`，Broker 确认后形成一个 `QMqttSubscription`。之后 Broker 每推送一条匹配消息，QtMqtt 都会先把二进制报文解析为 `QMqttMessage`，再通过信号分发给应用层。

### 5.3 异常掉线流程

如果网络突然断开、Socket 意外关闭或者协议报文不合法，库会将客户端状态设为断开，并给出 `ClientError`。如果事先配置了遗嘱消息，Broker 会代表这个客户端向遗嘱主题发布离线通知。

## 6. 仓库里的示例程序分别在展示什么

仓库里的 `examples/` 不是无关代码，而是“业务能力样板间”。它们分别说明：

- `simpleclient`：最基础的桌面窗口版 MQTT 客户端，展示连接、订阅、发布和日志输出。
- `subscriptions`：展示一个客户端管理多个订阅窗口，更适合理解订阅对象生命周期。
- `consolepubsub`：展示命令行发布/订阅工具，适合理解参数配置、证书选项和 CLI 用法。
- `quickpublication`：展示 QML 发布端，把 QtMqtt 封装给 QML 调用。
- `quicksubscription`：展示 QML 订阅端，把 `QMqttSubscription` 进一步包装成 QML 友好对象。
- `websocketsubscription`：展示如何把 WebSocket 包装成 `QIODevice`，再交给 `QMqttClient` 作为自定义传输层。

这些示例共同说明一个事实：QtMqtt 的定位不是某一种 UI，而是一个可被 Widget、QML、控制台程序、WebSocket 场景复用的协议模块。

## 7. 仓库里的测试在验证什么

`tests/` 目录不是附属品，而是这个项目业务正确性的“证据链”。它主要验证：

- 是否能正常连接、重连和断开
- 主题与主题过滤器是否合法
- 发布和订阅是否能正确收发消息
- QoS 1 / QoS 2 的状态变化是否符合协议
- 保留消息、遗嘱消息、离线消息队列是否符合预期
- MQTT 5 属性对象是否正确读写
- 控制报文序列化是否正确
- keep-alive 自动和手动模式是否有效

对新手来说，这些测试非常有价值，因为它们几乎就是“项目支持哪些业务能力”的清单。

## 8. 业务价值总结

如果把这个仓库放到真实项目里理解，它的价值可以概括成一句话：它把复杂的 MQTT 协议细节封装成了 Qt 风格、对象化、信号槽驱动的客户端能力。上层业务只需要关心“连谁、发什么、订什么、要不要更可靠”，而不用自己处理二进制报文、状态机、ACK 流程和协议异常。

对于一个刚接触 Qt 和 MQTT 的新手来说，最重要的认知是：这个仓库的“业务功能”不是行业业务，而是通信业务；它的“设计架构”不是前后端分层，而是“公共 API 层 + 私有协议实现层 + 示例层 + 测试层”的客户端库架构。
