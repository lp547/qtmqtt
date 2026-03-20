# QtMqtt 文件作用详解

本文按“根目录构建文件 -> `src` -> `examples` -> `tests`”的顺序说明项目中的源码相关文件。每个文件都只用一个标题和一段话介绍它的职责、与哪些模块协作、以及新手阅读时应该把它放在什么位置理解。根据约定，`dist/`、许可证文件、`.git*` 文件和图片资源不在这里逐文件展开。

## 根目录构建文件

### `.qmake.conf`

这个文件是 Qt 模块仓库常见的全局 qmake 配置入口，负责加载 Qt 的构建配置并声明一些基础编译宏，例如关闭 `foreach`、Java 风格迭代器和链表接口。对新手来说，它的意义是“全仓库构建规则的起点”，很多子目录的 `.pro` 文件都会间接受它影响。

### `.tag`

这个文件很小，但它通常用于 Qt 仓库内部的同步、标记或版本识别流程，更多属于“仓库管理元信息”而不是业务代码。你可以把它理解成一个轻量标识文件，它本身不实现 MQTT 功能，但能帮助 Qt 自己的工具链识别这个模块。

### `qtmqtt.pro`

这是仓库最顶层的 qmake 工程文件，作用是把整个仓库组织成一个 Qt 子模块工程。它本身内容很短，但决定了构建从哪里开始、会进入哪些子目录，因此属于“项目总入口”。

### `sync.profile`

这个文件描述了 Qt 模块同步工具所需的信息，例如模块名是 `QtMqtt`，源码主体位于 `src/mqtt`，依赖 `qtbase`。它更偏向模块发布和集成配置，能帮助你理解这个仓库在 Qt 大生态里不是独立应用，而是一个可同步、可集成的官方模块。

## `src` 源码目录

### `src/src.pro`

这个文件是 `src` 目录下的子工程入口，作用很单纯，就是把真正的模块源码子目录 `mqtt` 纳入构建。新手可以把它看成“源码层的中转站”，自己几乎不包含逻辑。

### `src/mqtt/mqtt.pro`

这是 QtMqtt 模块真正的构建定义文件，里面列出了所有公共头文件、私有头文件、源文件和 QDoc 配置。理解这个文件能快速看清模块的公共 API 面、私有实现面以及文档系统入口。

### `src/mqtt/qmqttauthenticationproperties.cpp`

这个源文件实现了 `QMqttAuthenticationProperties`，也就是 MQTT 5 增强认证时使用的属性对象。它本质上是一个值类型封装，负责保存认证方法、认证数据、原因字符串和用户属性，不直接参与网络通信，但会被协议层编码进 `AUTH` 报文。

### `src/mqtt/qmqttauthenticationproperties.h`

这个头文件声明了 `QMqttAuthenticationProperties` 的公共接口，是应用层访问认证属性的入口。新手看它时要重点理解：QtMqtt 把 MQTT 5 的认证元数据单独封装成了一个对象，而不是散落在 `QMqttClient` 的几十个参数里。

### `src/mqtt/qmqttclient.cpp`

这个文件实现了 `QMqttClient` 的绝大多数公共行为，是整个模块最值得优先阅读的源文件之一。它负责把应用层的连接、发布、订阅、断开等调用转交给私有实现与协议层，同时维护可读的 Qt 属性、信号和状态约束。

### `src/mqtt/qmqttclient.h`

这个头文件声明了 QtMqtt 最核心的公共类 `QMqttClient`，其中包含协议版本、客户端状态、错误码、连接参数、发布订阅接口和关键通知信号。对新手来说，它几乎就是“这套库能做什么”的总目录。

### `src/mqtt/qmqttclient_p.h`

这是 `QMqttClient` 的私有头文件，声明了 `QMqttClientPrivate`，用于保存主机、端口、连接对象、客户端 ID、遗嘱配置、连接属性和服务端属性等内部状态。它的重要性在于告诉你 QtMqtt 用的是经典的 Qt 公私分离架构：公共类稳定，复杂状态藏在私有对象里。

### `src/mqtt/qmqttconnection.cpp`

这是整个模块内部最关键的协议引擎实现文件，负责 MQTT 控制报文发送、接收、解析、ACK 状态机、订阅管理、Topic Alias、属性读写和 keep-alive。你可以把它理解成“真正懂 MQTT 二进制协议细节的核心大脑”。

### `src/mqtt/qmqttconnectionproperties.cpp`

这个源文件实现了三类 MQTT 5 属性对象：连接属性、服务端连接属性、遗嘱属性。它的价值不在复杂算法，而在把大量协议元数据做成了易用的值类型 API，方便上层代码配置和读取协商结果。

### `src/mqtt/qmqttconnectionproperties.h`

这个头文件声明了 `QMqttConnectionProperties`、`QMqttServerConnectionProperties` 和 `QMqttLastWillProperties` 三个公共类。新手阅读它时可以快速理解 MQTT 5 为连接阶段增加了哪些能力，例如会话过期、最大包长、Topic Alias 上限、共享订阅支持和遗嘱扩展属性。

### `src/mqtt/qmqttconnectionproperties_p.h`

这个私有头文件定义了连接属性相关的共享数据结构，真正保存了遗嘱延迟、内容类型、最大接收数、最大包大小、服务端能力标志等底层字段。它能帮助你理解公共属性类为什么复制起来很轻量，因为底层用了 `QSharedData`。

### `src/mqtt/qmqttconnection_p.h`

这是 `QMqttConnection` 的私有头文件，也是阅读内部架构时极其重要的文件。它暴露了连接状态枚举、发送控制报文接口、读取解析函数，以及 `m_activeSubscriptions`、`m_pendingMessages`、`m_receiveAliases` 等关键数据结构。

### `src/mqtt/qmqttcontrolpacket.cpp`

这个文件实现了控制报文打包器 `QMqttControlPacket`，负责写入头字节、网络字节序整数、带长度的字节串和 MQTT 规定的 Variable Byte Integer。它是一个典型的底层工具类，逻辑简单但每一处细节都直接关系到协议报文是否合法。

### `src/mqtt/qmqttcontrolpacket_p.h`

这个私有头文件声明了 `QMqttControlPacket` 的接口和 MQTT 各类控制报文的类型常量，例如 `CONNECT`、`PUBLISH`、`SUBACK`、`PINGRESP`。它相当于内部协议编码层的“报文词典”。

### `src/mqtt/qmqttglobal.h`

这个头文件定义了导出宏 `Q_MQTT_EXPORT`，同时声明了 `QMqtt` 命名空间里的公共枚举，例如负载格式、消息状态和原因码。它是多个公共类都会依赖的基础头文件，扮演“全模块公共类型中心”的角色。

### `src/mqtt/qmqttmessage.cpp`

这个文件实现了 `QMqttMessage`，即订阅者收到的一条消息对象。它把主题、负载、消息 ID、QoS、重复标志、retain 标志和发布属性封装成了一个稳定的值对象，方便业务层通过信号直接使用。

### `src/mqtt/qmqttmessage.h`

这个头文件声明了 `QMqttMessage` 的公共接口，是订阅消息到达应用层时最直接接触到的数据类型。新手看它时要注意：这里表示的是“已经解析完成的消息对象”，不是原始网络报文。

### `src/mqtt/qmqttmessage_p.h`

这个私有头文件定义了 `QMqttMessagePrivate`，里面真正保存了主题名、负载、QoS 和发布属性等字段。它展示了 QtMqtt 如何用共享数据指针实现轻量复制的消息对象。

### `src/mqtt/qmqttpublishproperties.cpp`

这个文件实现了 `QMqttPublishProperties` 和 `QMqttMessageStatusProperties`，用于表达消息发布时附带的 MQTT 5 属性，以及投递状态变化时服务端返回的附加说明。对于高级用法来说，这个文件是理解“消息不只有 payload”的关键入口。

### `src/mqtt/qmqttpublishproperties.h`

这个头文件声明了发布属性类和消息状态属性类的公共接口，包括消息过期时间、Topic Alias、响应主题、关联数据、用户属性和订阅标识等字段。它把 MQTT 5 的消息层扩展能力抽象成了类型安全的 Qt API。

### `src/mqtt/qmqttpublishproperties_p.h`

这个私有头文件保存发布属性和消息状态属性的底层共享数据结构。它的阅读价值主要在于让你看清楚哪些字段只是“可选属性”，以及这些字段最终会怎样被 `QMqttConnection` 编码和解码。

### `src/mqtt/qmqttsubscription.cpp`

这个文件实现了 `QMqttSubscription`，即订阅对象本身的行为，例如读取状态、读取 QoS、取消订阅以及在析构时自动退订。它本身逻辑不复杂，但把“订阅”从一个一次性调用变成了一个有生命周期的对象。

### `src/mqtt/qmqttsubscription.h`

这个头文件声明了 `QMqttSubscription` 的公共接口和状态枚举，是理解“订阅请求”和“订阅对象”区别的关键文件。你可以从这里看出 QtMqtt 并不把订阅当成简单布尔状态，而是显式建模为一个状态机对象。

### `src/mqtt/qmqttsubscriptionproperties.cpp`

这个源文件实现了订阅属性和取消订阅属性对象，主要是 MQTT 5 下的用户属性和订阅标识支持。它的定位和其他属性类一致，属于公共 API 里的“协议元数据承载器”。

### `src/mqtt/qmqttsubscriptionproperties.h`

这个头文件声明了 `QMqttSubscriptionProperties` 与 `QMqttUnsubscriptionProperties` 两个类。虽然它们很小，但在解释 MQTT 5 的订阅标识和扩展属性时非常重要。

### `src/mqtt/qmqttsubscription_p.h`

这个私有头文件定义了订阅对象的私有数据，包括订阅主题、原因字符串、用户属性、共享订阅名称、状态、QoS 和共享订阅标志。它让你看清 `QMqttSubscription` 这个对象内部实际保存了哪些状态。

### `src/mqtt/qmqtttopicfilter.cpp`

这个文件实现了 `QMqttTopicFilter`，其中最有价值的逻辑是主题过滤器合法性校验和通配符匹配算法。新手如果想理解 MQTT 的 `+`、`#`、共享订阅语法以及过滤器和主题名的区别，这个文件非常值得仔细读。

### `src/mqtt/qmqtttopicfilter.h`

这个头文件声明了 `QMqttTopicFilter` 的公共接口，包括 `isValid()`、`match()` 和共享订阅名提取等能力。它相当于“订阅主题语义”的类型定义文件。

### `src/mqtt/qmqtttopicname.cpp`

这个文件实现了 `QMqttTopicName`，负责校验发布主题是否合法并提供层级拆分能力。相比 `QMqttTopicFilter`，它更像一个严格版主题类型，不允许出现 MQTT 的通配符。

### `src/mqtt/qmqtttopicname.h`

这个头文件声明了 `QMqttTopicName` 的公共接口，是发布接口和接收消息对象共同使用的基础类型。通过它可以看出 QtMqtt 对主题字符串做了专门类型封装，而不是直接到处传 `QString`。

### `src/mqtt/qmqtttype.cpp`

这个文件实现了 `QMqttStringPair` 和 `QMqttUserProperties`，也包含 `QMqtt` 命名空间枚举的文档说明。它的意义在于把 MQTT 5 用户属性这种“键值对列表”封装成了 Qt 容器风格的数据模型。

### `src/mqtt/qmqtttype.h`

这个头文件声明了字符串对类型和用户属性容器类型，是连接属性、发布属性、认证属性等多个模块都会依赖的公共基础类型。对新手来说，它能帮助你理解 QtMqtt 为什么能在多个地方统一复用“用户属性”概念。

### `src/mqtt/doc/qtmqtt.qdocconf`

这是 QtMqtt 模块的 QDoc 配置文件，决定文档生成时要收集哪些源文件、使用哪些文档章节和样式资源。它本身不影响运行逻辑，但决定了官方文档最终长什么样。

### `src/mqtt/doc/src/external-resources.qdoc`

这个 QDoc 文档片段通常用于列出外部参考资源，例如协议标准、外部站点或补充资料。它的作用更偏向文档导航，帮助读者从模块文档跳到更广泛的 MQTT 资料。

### `src/mqtt/doc/src/index.qdoc`

这是模块文档首页相关的 QDoc 源文件，用来组织文档入口、跳转关系和阅读路径。它相当于在线文档的“首页脚本”，不属于运行时代码，但很能体现官方文档如何带读者入门。

### `src/mqtt/doc/src/module.qdoc`

这个文件是 QtMqtt 模块介绍页，说明模块名、头文件包含方式以及 qmake 使用方法。对新手来说，它回答的是“这个模块怎么被应用工程引用”。

### `src/mqtt/doc/src/overview.qdoc`

这是 QtMqtt 的协议总览文档，里面解释了 MQTT 的发布/订阅模型、主题树、通配符、共享订阅、Topic Alias、QoS、遗嘱消息和保留消息等关键概念。它非常适合作为“业务功能总说明”的权威依据。

### `src/mqtt/doc/style/style.css`

这个 CSS 文件用于控制 QDoc 生成网页的展示样式，例如排版、颜色或局部视觉风格。它不参与 MQTT 功能，但属于文档系统的一部分，说明这个仓库连官方文档样式都一起维护。

## `examples` 示例目录

### `examples/examples.pro`

这是 `examples` 目录的总入口工程文件，负责把 MQTT 示例子目录纳入构建。它的存在说明 QtMqtt 仓库不仅提供库源码，也提供了一整套可运行、可学习的样例工程。

### `examples/mqtt/mqtt.pro`

这个文件是 MQTT 示例集合的子工程入口，用来继续组织各个具体示例程序。你可以把它理解为“示例总索引”，它把控制台、Widget、QML 和 WebSocket 示例聚合到一起。

### `examples/mqtt/consolepubsub/configuration.h`

这个头文件既定义了命令行工具使用的 `Configuration` 结构，也实现了参数解析与 `QMqttClient` 初始化逻辑。它是发布端和订阅端共用的配置核心，负责把命令行参数翻译成实际客户端设置。

### `examples/mqtt/consolepubsub/consolepubsub.pro`

这个 `.pro` 文件是命令行发布/订阅示例的总工程入口，负责把发布版和订阅版两个子工程组织起来。它本身不含业务逻辑，但决定了命令行工具如何被一起构建。

### `examples/mqtt/consolepubsub/main_pub.cpp`

这个文件是控制台发布工具的主程序，负责创建应用对象、读取配置、连接 Broker，并在连上后发布一条消息。它很适合新手理解“最小发布客户端”的完整生命周期。

### `examples/mqtt/consolepubsub/main_sub.cpp`

这个文件是控制台订阅工具的主程序，展示了如何连接 Broker、创建订阅、打印接收到的消息以及在错误时退出程序。它比 `main_pub.cpp` 更适合学习 `QMqttSubscription` 和消息回调。

### `examples/mqtt/consolepubsub/qtmqtt_pub.pro`

这个 `.pro` 文件定义了控制台发布程序 `qtmqtt_pub` 的构建规则，包括源文件、模块依赖和目标配置。它帮助你看到一个最小命令行 MQTT 发布工具需要依赖哪些 Qt 组件。

### `examples/mqtt/consolepubsub/qtmqtt_sub.pro`

这个 `.pro` 文件定义了控制台订阅程序 `qtmqtt_sub` 的构建规则，是 `qtmqtt_pub.pro` 的订阅端对应版本。它体现了示例工程层面如何把同一套共享配置复用到不同可执行程序。

### `examples/mqtt/doc/examples.qdoc`

这个文件是示例文档总入口，负责把多个示例页面组织进 Qt 官方文档系统。它相当于“示例首页说明”，帮助读者从文档角度浏览不同示例。

### `examples/mqtt/doc/quicksubscription.qdoc`

这个 QDoc 文件专门说明 `quicksubscription` 示例，用文档形式介绍它展示的是 QML 订阅消息的场景。它把“如何运行”和“这个示例想证明什么”交代得更清楚。

### `examples/mqtt/doc/simpleclient.qdoc`

这个文件对应 `simpleclient` 示例，主要介绍基于 Widgets 的简单 MQTT 客户端如何使用。对于新手来说，它是从文档角度认识图形界面示例的入口。

### `examples/mqtt/doc/subscriptions.qdoc`

这个 QDoc 文件说明 `subscriptions` 示例，重点在多订阅窗口和订阅对象状态展示。它让你知道这个示例不是简单重复，而是在强调订阅生命周期管理。

### `examples/mqtt/doc/websocketsubscription.qdoc`

这个文档文件对应 WebSocket 订阅示例，帮助读者理解 QtMqtt 不只支持传统 TCP，也能通过自定义 `QIODevice` 接入 WebSocket。它非常适合解释“协议层和传输层分离”的设计思想。

### `examples/mqtt/quickpublication/main.cpp`

这个文件是 QML 发布示例的 C++ 启动入口，负责注册 QML 可用对象、装载界面并启动应用。它本身逻辑不复杂，但连接了 C++ MQTT 客户端和 QML 界面的桥梁。

### `examples/mqtt/quickpublication/main.qml`

这个 QML 文件定义了发布示例的界面层，通常负责输入主题、输入消息和触发发布动作。它展示了 QtMqtt 不只是 C++ 库，也能通过一层包装服务于 QML 界面。

### `examples/mqtt/quickpublication/qml.qrc`

这个资源文件把 `main.qml` 等 QML 资源打包进应用，保证示例运行时能直接从 Qt 资源系统加载界面。它是 Qt Quick 示例里很常见的配套文件。

### `examples/mqtt/quickpublication/qmlmqttclient.cpp`

这个文件实现了一个面向 QML 的客户端包装类 `QmlMqttClient`，主要把 `QMqttClient::publish()` 包装成 QML 更容易调用的接口。它体现了如何在不修改库源码的前提下，把 C++ API 转成 QML 友好的形式。

### `examples/mqtt/quickpublication/qmlmqttclient.h`

这个头文件声明 `QmlMqttClient`，它继承自 `QMqttClient` 并暴露 `Q_INVOKABLE` 的发布方法。阅读它可以帮助你理解 QtMqtt 在 QML 场景下最简单的桥接方式。

### `examples/mqtt/quickpublication/quickpublication.pro`

这个 `.pro` 文件定义了 QML 发布示例的构建规则，包括 Qt Quick、QtMqtt 依赖和资源文件。它是把 QML 示例跑起来所需的工程说明书。

### `examples/mqtt/quicksubscription/main.cpp`

这个文件是 QML 订阅示例的 C++ 启动入口，与 `quickpublication/main.cpp` 类似，但重点是准备订阅用的桥接类。它负责把后端客户端对象送到前端界面环境中。

### `examples/mqtt/quicksubscription/main.qml`

这个 QML 文件定义了订阅示例的界面层，一般用于输入订阅主题并显示收到的消息。它展示了“消息流进入 QML 视图”的最直接效果。

### `examples/mqtt/quicksubscription/qml.qrc`

这个资源文件把订阅示例的 QML 资源编进程序，使界面文件能够作为 Qt 资源直接加载。它和发布示例中的 `.qrc` 文件作用相同，但服务于订阅场景。

### `examples/mqtt/quicksubscription/qmlmqttclient.cpp`

这个文件实现了 QML 订阅桥接逻辑，除了包装客户端，还实现了 `QmlMqttSubscription` 对象，把 `QMqttSubscription::messageReceived` 转成 QML 友好的字符串信号。它非常适合新手理解“把复杂 C++ 对象转成前端可消费对象”的思路。

### `examples/mqtt/quicksubscription/qmlmqttclient.h`

这个头文件声明了 `QmlMqttClient` 和 `QmlMqttSubscription` 两个类，是 QML 订阅示例的核心接口定义。它清楚展示了桥接层为什么要额外包一层订阅对象，而不是直接把内部类裸露给 QML。

### `examples/mqtt/quicksubscription/quicksubscription.pro`

这个 `.pro` 文件定义了 QML 订阅示例的构建规则，包括 Qt Quick 和 QtMqtt 依赖。它和发布端构建文件一起，形成了一对用于学习 QML 集成的参考模板。

### `examples/mqtt/simpleclient/main.cpp`

这个文件是简单桌面客户端示例的程序入口，负责创建主窗口并启动 Qt 事件循环。它很适合作为新手进入 Widgets 示例的第一个文件，因为结构最常见、最标准。

### `examples/mqtt/simpleclient/mainwindow.cpp`

这个源文件实现了简单客户端示例的主要交互逻辑，包括连接 Broker、发布消息、订阅主题、打印收到的消息和记录状态变化。它几乎就是“最小可用 GUI MQTT 客户端”的教学代码。

### `examples/mqtt/simpleclient/mainwindow.h`

这个头文件声明了简单客户端的主窗口类，里面包含对 `QMqttClient` 的成员引用和若干按钮槽函数。它能帮助你把界面操作和 MQTT 行为对应起来理解。

### `examples/mqtt/simpleclient/mainwindow.ui`

这个 Qt Designer 界面文件定义了简单客户端的窗口布局，例如主机输入框、端口输入框、日志框和操作按钮。它对应的是“看得见”的界面结构，而 `mainwindow.cpp` 负责“点了之后做什么”。

### `examples/mqtt/simpleclient/simpleclient.pro`

这个 `.pro` 文件定义了简单桌面客户端示例的构建规则，是 Widgets 场景下最基础的工程配置样板。新手可以通过它看到 QtMqtt 与 Qt Widgets 如何一起被链接进应用。

### `examples/mqtt/subscriptions/main.cpp`

这个文件是多订阅窗口示例的程序入口，负责创建主窗口并启动应用。它本身很轻，但标志着该示例是一个完整的桌面程序而不是单独的控件实验。

### `examples/mqtt/subscriptions/mainwindow.cpp`

这个源文件实现多订阅示例的主窗口逻辑，重点在创建和管理多个订阅对象，并为每个订阅弹出单独的查看窗口。它比 `simpleclient` 更进一步，展示了“一个客户端管理多个订阅界面”的典型场景。

### `examples/mqtt/subscriptions/mainwindow.h`

这个头文件声明多订阅示例的主窗口类，描述了用户动作和 MQTT 客户端之间的连接关系。它和 `simpleclient/mainwindow.h` 相似，但更强调订阅管理而不是单次发布。

### `examples/mqtt/subscriptions/mainwindow.ui`

这个界面文件定义了多订阅示例主窗口的布局，通常包含主机、端口、主题输入和创建订阅窗口等控件。它负责组织用户从一个主界面发起多个订阅操作。

### `examples/mqtt/subscriptions/subscriptions.pro`

这个 `.pro` 文件定义多订阅窗口示例的构建规则，是 `subscriptions` 示例的工程入口。它把主窗口、订阅窗口和 UI 文件一起组织成可构建应用。

### `examples/mqtt/subscriptions/subscriptionwindow.cpp`

这个文件实现单个订阅窗口的逻辑，负责显示当前订阅的主题、QoS、状态以及收到的消息列表。它把抽象的 `QMqttSubscription` 对象转成了更直观的“一个订阅一个窗口”的可视化模型。

### `examples/mqtt/subscriptions/subscriptionwindow.h`

这个头文件声明订阅详情窗口类，它绑定一个 `QMqttSubscription` 并响应消息和状态更新。理解它可以帮助你掌握如何把订阅对象单独封装到某个 UI 组件中。

### `examples/mqtt/subscriptions/subscriptionwindow.ui`

这个 UI 文件定义订阅窗口的布局，例如状态标签、QoS 标签和消息列表。它让“订阅状态机”在界面上有了非常直观的呈现。

### `examples/mqtt/websocketsubscription/clientsubscription.cpp`

这个源文件实现基于 WebSocket 传输的订阅示例控制器，核心逻辑是先建 WebSocket，再把自定义 `WebSocketIODevice` 交给 `QMqttClient` 使用。它是整个仓库里最能体现“协议层独立于传输层”的示例之一。

### `examples/mqtt/websocketsubscription/clientsubscription.h`

这个头文件声明 `ClientSubscription` 类，封装了 URL、主题、协议版本、客户端对象和 WebSocket 设备。它让 WebSocket 示例有了一个清晰的业务控制层，而不是把所有逻辑都塞进 `main.cpp`。

### `examples/mqtt/websocketsubscription/main.cpp`

这个文件是 WebSocket 订阅示例的入口程序，通常负责读取参数、实例化 `ClientSubscription` 并启动订阅流程。它起到将演示用控制器对象真正跑起来的作用。

### `examples/mqtt/websocketsubscription/websocketiodevice.cpp`

这个文件实现了 `WebSocketIODevice`，把 `QWebSocket` 适配成 `QIODevice` 接口，从而让 `QMqttClient` 误以为自己在和普通字节流设备通信。对于学习架构的人来说，这是整个仓库中最漂亮的适配器示例之一。

### `examples/mqtt/websocketsubscription/websocketiodevice.h`

这个头文件声明 `WebSocketIODevice` 类，暴露了设置 URL、设置子协议、读取数据、写入数据和连接通知等接口。它清楚展示了 QtMqtt 的 transport 抽象是如何被自定义实现替换的。

### `examples/mqtt/websocketsubscription/websocketsubscription.pro`

这个 `.pro` 文件定义 WebSocket 订阅示例的构建规则，除了 QtMqtt 之外还会依赖 Qt WebSockets。它向新手说明：只要满足 `QIODevice` 接口约定，QtMqtt 就能和不同的传输实现协作。

## `tests` 测试目录

### `tests/README.txt`

这个说明文件解释了自动化测试依赖外部 MQTT Broker 才能运行，并给出了 paho conformance broker 的准备方式和环境变量约定。对新手来说，它回答的是“为什么测试不能直接空跑”和“测试环境要怎么搭”。

### `tests/tests.pro`

这是 `tests` 目录的总入口工程文件，用来组织自动化测试、基准测试、手工测试和其他测试子目录。它本身不包含测试逻辑，但决定测试工程怎么被整体纳入构建。

### `tests/auto/auto.pro`

这个文件是自动化测试集合的入口，把多个单元测试和一致性测试子工程组织起来。它代表的是“最常规、最适合 CI 跑的测试层”。

### `tests/auto/cmake/cmake.pro`

这个 `.pro` 文件对应一个专门验证 CMake 集成的自动化测试子目录。它说明仓库不仅关注 qmake，也验证其他构建系统能否正确使用 QtMqtt。

### `tests/auto/cmake/CMakeLists.txt`

这个 CMake 构建文件用于测试或演示如何通过 CMake 链接 QtMqtt。它对源码功能没有影响，但能帮助使用 CMake 的开发者理解最小接入方式。

### `tests/auto/conformance/conformance.pro`

这个 `.pro` 文件定义 MQTT 一致性测试工程，主要用于运行更贴近协议标准语义的测试用例。它对应的不是单个类，而是“模块是否整体符合 MQTT 规范”的验证入口。

### `tests/auto/conformance/tst_conformance.cpp`

这个源文件实现了与 paho conformance 测试思想相呼应的一组协议一致性测试，覆盖基础收发、保留消息、遗嘱消息、空客户端 ID、离线消息队列等场景。它是理解“QtMqtt 实际支持哪些协议行为”的重要证据。

### `tests/auto/qmqttclient/qmqttclient.pro`

这个 `.pro` 文件定义 `QMqttClient` 主测试工程，主要围绕客户端公共 API 和行为验证。它是自动化测试里最核心的工程之一。

### `tests/auto/qmqttclient/tst_qmqttclient.cpp`

这个文件是整个仓库最重要的测试文件之一，系统验证了 `QMqttClient` 的连接、重连、收发、遗嘱、保留消息、长主题、认证、消息状态和 keep-alive 等行为。对新手来说，它几乎就是一份“功能支持清单 + 使用案例集合”。

### `tests/auto/qmqttconnectionproperties/qmqttconnectionproperties.pro`

这个 `.pro` 文件定义连接属性对象的自动化测试工程。它说明连接属性在这个项目里被当成独立可验证的公共 API，而不是附属小功能。

### `tests/auto/qmqttconnectionproperties/tst_qmqttconnectionproperties.cpp`

这个测试文件专门验证 `QMqttConnectionProperties` 和相关连接属性类型的读写与默认值行为。它帮助确保 MQTT 5 连接阶段的参数对象不会在小细节上出错。

### `tests/auto/qmqttcontrolpacket/qmqttcontrolpacket.pro`

这个 `.pro` 文件定义控制报文打包器的测试工程。由于 `QMqttControlPacket` 处在协议编码的最底层，所以这个测试工程对整体稳定性非常重要。

### `tests/auto/qmqttcontrolpacket/tst_qmqttcontrolpacket.cpp`

这个文件测试 `QMqttControlPacket` 的头设置、长度编码、序列化等基础能力，确保内部构造出来的 MQTT 二进制报文符合预期。虽然它测试的是小工具类，但它直接决定上层所有发送报文是否合法。

### `tests/auto/qmqttlastwillproperties/qmqttlastwillproperties.pro`

这个 `.pro` 文件定义遗嘱属性对象的测试工程，聚焦 `QMqttLastWillProperties`。它说明遗嘱扩展属性是被单独重视和验证的 MQTT 5 功能点。

### `tests/auto/qmqttlastwillproperties/tst_qmqttlastwillproperties.cpp`

这个测试文件验证遗嘱属性对象的默认值、赋值行为和字段存取是否正确。它不直接连 Broker，但能保证遗嘱属性作为值对象本身是可靠的。

### `tests/auto/qmqttpublishproperties/qmqttpublishproperties.pro`

这个 `.pro` 文件定义发布属性对象测试工程，对应 `QMqttPublishProperties` 和消息状态属性一类 API。它属于 MQTT 5 消息层扩展能力的验证入口。

### `tests/auto/qmqttpublishproperties/tst_qmqttpublishproperties.cpp`

这个测试文件用于验证发布属性对象的字段设置、默认值和可用属性标记是否正确。它确保消息扩展元数据在不连真实 Broker 的情况下也能保持内部一致性。

### `tests/auto/qmqttsubscription/qmqttsubscription.pro`

这个 `.pro` 文件定义订阅对象测试工程，主要围绕 `QMqttSubscription` 的状态和行为。它说明订阅在 QtMqtt 里并不是一次性动作，而是一个有专门测试的对象模型。

### `tests/auto/qmqttsubscription/tst_qmqttsubscription.cpp`

这个文件测试订阅对象的状态流转、QoS 更新和消息分发等行为，确保 `QMqttSubscription` 在成功、失败和退订场景下都符合预期。它能帮助你从测试角度理解订阅生命周期。

### `tests/auto/qmqttsubscriptionproperties/qmqttsubscriptionproperties.pro`

这个 `.pro` 文件定义订阅属性对象测试工程，主要覆盖订阅属性和取消订阅属性的值类型行为。它让 MQTT 5 订阅扩展能力得到单独验证。

### `tests/auto/qmqttsubscriptionproperties/tst_qmqttsubscriptionproperties.cpp`

这个测试文件验证订阅属性、用户属性和订阅标识的读写行为，确保这些参数对象可安全用于真实订阅请求。它属于典型的数据对象单元测试。

### `tests/auto/qmqtttopicfilter/qmqtttopicfilter.pro`

这个 `.pro` 文件定义主题过滤器测试工程，专门服务于 `QMqttTopicFilter`。由于过滤器合法性和匹配算法是订阅正确性的基础，所以这个测试工程非常关键。

### `tests/auto/qmqtttopicfilter/tst_qmqtttopicfilter.cpp`

这个文件测试主题过滤器的合法性、通配符规则、共享订阅语法和匹配逻辑，是理解 `+`、`#` 与主题层级匹配规则的最好配套材料之一。它从测试角度把 MQTT 订阅规则讲得非常清楚。

### `tests/auto/qmqtttopicname/qmqtttopicname.pro`

这个 `.pro` 文件定义主题名测试工程，对应 `QMqttTopicName` 类型。它负责保障发布主题名的合法性检查逻辑不会偏离协议要求。

### `tests/auto/qmqtttopicname/tst_qmqtttopicname.cpp`

这个测试文件验证主题名的合法性、层级拆分和基本比较行为，保证发布路径中的主题不会误带通配符或非法字符。对新手来说，它能帮助区分“主题名”和“主题过滤器”。

### `tests/benchmarks/benchmarks.pro`

这个文件是基准测试目录的总入口，用来组织性能测试子工程。它不测功能正确性，而是更偏向执行效率和性能表现。

### `tests/benchmarks/qmqttclient/qmqttclient.pro`

这个 `.pro` 文件定义 `QMqttClient` 的基准测试工程。它说明这个仓库除了关心功能正确，还会关注部分关键操作的性能。

### `tests/benchmarks/qmqttclient/tst_qmqttclient.cpp`

这个文件是 `QMqttClient` 的性能测试实现，通常用于测量某些构造、发布或协议处理相关操作的开销。它不一定覆盖全部功能，但能反映出模块性能方面的基本考虑。

### `tests/common/broker_connection.h`

这个公共头文件封装了测试中启动或连接 MQTT Broker 的共享逻辑，包括读取环境变量、启动 paho broker、等待端口可连和定义测试宏。它是多个测试工程复用的“测试基础设施核心”。

### `tests/libfuzzer/mqtt/data_receive/data_receive.pro`

这个 `.pro` 文件定义了模糊测试工程，用于用随机输入攻击接收路径。它说明仓库不仅做正常路径测试，也在尝试用安全测试手段发现解析边界问题。

### `tests/libfuzzer/mqtt/data_receive/main.cpp`

这个文件是 libFuzzer 入口，目标通常是把随机字节喂给 MQTT 接收处理路径，观察是否崩溃或出现未定义行为。它更多服务于健壮性和安全性，而不是业务功能演示。

### `tests/manual/sslconfiguration/main.cpp`

这个文件是手工测试程序入口，用来验证 SSL 配置场景下的 MQTT 连接是否工作正常。它之所以放在 `manual` 目录，是因为这类场景往往依赖证书、环境和人工观察，不适合标准化 CI。

### `tests/manual/sslconfiguration/sslconfiguration.pro`

这个 `.pro` 文件定义 SSL 手工测试程序的构建规则。它与 `main.cpp` 配合，提供了一个专门检验 TLS/SSL 连接配置的实验入口。
