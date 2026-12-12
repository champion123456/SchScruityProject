# HAP SDK 公共 Header 索引

结构化备忘录命令：`hap/provider_reminder.h`，百炼绑定入口见
`hap_esp32_bootstrap/provider/bailian_qwen_mmi.h`（`agent-bailian-reminder`）。

本文件是 SDK 全部公共 Header 的唯一导航入口。需要精确 API 时，从本表定位到
具体 `.h` 文件后直接阅读其注释，不需要经过流程文档中转。

## 何时读 Header、何时读文档

| 需要的信息 | 去哪里 |
|---|---|
| 函数签名、字段含义、返回值、状态机、超时约束、初始化宏 | 本索引 → 具体 `.h` |
| 跨对象数据流、启动/停止顺序、失败降级、SPI 替换点 | `.docs/hap-esp32-sdk/` 流程文档 |
| 当前 SDK 是否包含某项能力 | `SDK_INFO` 的 `HAP_FEATURES` |
| 产品硬件 GPIO、总线、引脚 | `project/firmware/hardware/board.md` |

## 三层结构

```text
hap/               Product API —— Product 代码只依赖这一层
hap_bootstrap/     Composition API —— 创建对象、传入配置、管理生命周期
hap_extension/     Extension SPI —— 自定义 Provider 实现时依赖
hap_esp32_*/       ESP32 Platform —— ESP32 专属 Adapter、Board、Provider
```

依赖方向：Product → `hap/`；Composition → `hap_bootstrap/` + `hap/`；
自定义 Provider → `hap_extension/` + `hap/`；ESP32 接入 → `hap_esp32_*/`。

---

## Product API（`hap/`）

本地唤醒与播放契约及运行 Feature：

| Header | 契约 | Feature |
|---|---|---|
| `hap/kws.h` | 内置四词 ID、独立 Detector 类型、Listener 状态 | `kws-four-word,kws-detector,kws-listener` |
| `hap/audio/playback.h` | 单请求 Playback、请求 ID 和持久终态 | `audio-playback` |
| `hap/audio/stream.h` | 有界 PCM 写入、代际隔离和流结束 | `audio-stream` |
| `hap/input/pager.h` | 水平分页跟踪、惯性、吸附及选中页查询 | `input-pager` |
| `hap/clock.h` | 可信 UTC 和 generation 查询 | `wall-clock` |
| `hap/scheduler.h` | Owner 串行消费的有界 UTC/单调调度，无独立任务 | `scheduler` |
| `hap/output/grant.h` | 不可复用身份、音频/显示截止时间和撤销 | `output-grant` |
| `hap/voice/input.h` | 有限唤醒授权、词后语段和有界 PCM 消费 | `voice-input` |
| `hap/voice/activity_detector.h` | 同步语音活动检测句柄 | `voice-local-endpoint` |
| `hap/audio.h` | `hap_audio_sink_drain` 真实输出屏障 | `audio-drain` |

Product 代码只包含本层 Header，不直接操作 Composition 或 Extension 对象。

| Header | 职责 | 基础 Feature |
|---|---|---|
| `hap/diagnostics/memory.h` | 内存快照和分配失败记录 | `memory-diagnostics` |
| `hap/app.h` | Product App 生命周期入口：注册 start/stop/release Hook | `framework` |
| `hap/rules.h` | 事件条件、优先级、互斥、冷却、去重与动作交付结果 | `event-rules` |
| `hap/input/action.h` | Product Action：Catalog 查询、唯一 Handler、Action Ingress 提交 | `framework,input` |
| `hap/input/types.h` | 输入公共类型：phase、event_id | `framework,input` |
| `hap/input/button/gesture.h` | Button Gesture 查询：手势描述符和事件 | `framework,input,button` |
| `hap/input/touch.h` | Raw Touch：逻辑触点、连续事件、能力、状态和唯一 Product Handler | `touch-interface`；调用函数还需 `touch` |
| `hap/sensing/ambient_light.h` | 环境光 Product API：millilux 样本与单调时间戳 | `sensing-ambient-light` |
| `hap/sensing/proximity.h` | 反射式接近 Product API：CLEAR/NEAR 样本与单调时间戳 | `sensing-proximity` |
| `hap/sensing/battery.h` | 电量 Product API：独立未知字段与观测时间戳 | `sensing-battery` |
| `hap/output/led/led.h` | LED Product API：set_state、blink、get_status | `framework` |
| `hap/output/servo/servo.h` | 单轴位置、运行时角速度、反馈到位与等待、保持、释放和状态 | `framework,servo-rotation` |
| `hap/output/servo/action.h` | 有限多轴动作步骤与参数化点头、摇头预设 | `framework,servo-rotation` |
| `hap/output/display/display.h` | Display Product API：set_scene、get_status | `framework,display` |
| `hap/media/frame.h` | 不可变动态像素帧：retain、release、get_view | `framework,media-frame` |
| `hap/ui/ui.h` | 声明式 UI 状态绑定、整屏提交和语义 Action | `framework,ui` |
| `hap/provider.h` | AgentProvider Product API：Session、Audio、Text 操作和回调 | `framework` |
| `hap/provider_image.h` | 独立图片问答请求，复用 Session 回调与取消 | `agent-image`；百炼实现需 `agent-bailian-image` |
| `hap/provider_video.h` | 抽帧视频通道启停与帧更新 | `agent-video`；百炼实现需 `agent-bailian-video` |
| `hap/voice.h` | VoiceSession Product API：begin_turn、pump、interrupt | `framework,voice` |
| `hap/audio.h` | Audio Source/Sink：pull、push、finish、interrupt、volume | `framework,audio` |
| `hap/media/camera.h` | Camera 能力/Profile 查询、Capture 控制与唯一 Frame Lease | `camera-interface`；调用函数还需 `camera` |
| `hap/network.h` | Network 状态查询和 Observer 订阅 | `framework,network` |
| `hap/network/provisioning.h` | 配网流程 Product 入口 | `framework,network-provisioning` |
| `hap/communication/ble/types.h` | BLE UUID 与只读消息字节区间 | `ble-link` |
| `hap/communication/ble/link.h` | BLE Link 状态、回调、发送和主动断开接口 | `ble-link` |
| `hap/communication/ble/runtime.h` | Bluetooth LE Runtime 能力和状态查询 | `ble-runtime-interface`；调用函数还需 `ble-runtime` |
| `hap/communication/ble/adapter.h` | Generic BLE Adapter 配置、能力、状态和统一事件 | `ble-interface`；调用函数还需 `ble` |
| `hap/communication/ble/advertiser.h` | Advertising Set 配置、启停和状态 | `ble-interface`；调用函数还需 `ble` |
| `hap/communication/ble/connection.h` | 已建立 Connection 的 Snapshot、参数更新与断开 | `ble-interface`；调用函数还需 `ble` |
| `hap/communication/ble/gatt_server.h` | 静态 GATT Server Database、Read Response、Write、Subscription、Notify 与 Indicate | `ble-interface`；调用函数还需 `ble` |
| `hap/communication/ble/security.h` | Security Snapshot、Pairing Response、Bond List 与 Forget | `ble-interface`；调用函数还需 `ble` |
| `hap/command.h` | Command Router：注册、授权、校验、分发 | `framework` |
| `hap/credential.h` | Credential Store 只读查询 | `framework,credential` |
| `hap/settings.h` | Product Settings Bytes 读写删除与标量助手 | `settings` |
| `hap/storage/record_store.h` | 异步原子记录、版本校验、读取及持久完成结果 | `record-store` |
| `hap/kws.h` | KWS Engine 状态查询 | `framework,kws` |
| `hap/event.h` | 公共事件类型定义 | `framework` |
| `hap/error.h` | 状态码定义 | `framework` |
| `hap/time.h` | 可注入单调微秒时钟；用于事件时间戳与超时 | `framework` |
| `hap/rtc.h` | 日历时间读取（默认 GMT+8）、指定 GMT 偏移与 UTC 校时 | `rtc-calendar` |
| `hap/device.h` | 设备信息查询 | `framework` |

---

## Composition API（`hap_bootstrap/`）

Composition 使用本层 Header 创建对象、传入已有对象作为参数、管理生命周期。
Product 不包含本层 Header。

| Header | 职责 | 基础 Feature |
|---|---|---|
| `hap_bootstrap/input/runtime.h` | 共享 Input Runtime 创建和生命周期 | `framework,input` |
| `hap_bootstrap/input/action.h` | Action Sink（Catalog）创建和生命周期 | `framework,input` |
| `hap_bootstrap/input/action_mapper.h` | Gesture → Action 声明式映射器 | `framework,input` |
| `hap_bootstrap/input/action_ingress.h` | 外部低频 Source 的 Action 提交入口 | `framework,input` |
| `hap_bootstrap/input/button/gesture.h` | Button Gesture 对象创建和生命周期 | `framework,input,button` |
| `hap_bootstrap/input/touch.h` | Raw Touch 创建、逻辑 Surface、Provider 注入和生命周期 | `touch-interface`；调用函数还需 `touch` |
| `hap_bootstrap/sensing/ambient_light.h` | 环境光对象的 start/activate/quiesce/stop/destroy 生命周期 | `sensing-ambient-light` |
| `hap_bootstrap/sensing/proximity.h` | 反射式接近对象的 start/activate/quiesce/stop/destroy 生命周期 | `sensing-proximity` |
| `hap_bootstrap/sensing/battery.h` | 电量感知对象的 start/activate/quiesce/stop/destroy 生命周期 | `sensing-battery` |
| `hap_bootstrap/output/led/led.h` | LED 对象创建和生命周期 | `framework` |
| `hap_bootstrap/output/led/led_runtime.h` | 共享 LED Runtime 创建和生命周期 | `framework` |
| `hap_bootstrap/output/servo/servo.h` | 单轴旋转生命周期与基于 Settings 的原始零点保存、加载 | `framework,servo-rotation` |
| `hap_bootstrap/output/display/display.h` | Display 对象创建和生命周期 | `framework,display` |
| `hap_bootstrap/output/display/display_runtime.h` | 共享 Display Runtime 创建和生命周期 | `framework,display` |
| `hap_bootstrap/ui/ui.h` | 解析并创建 Product 提供的 UI JSON 文档 | `framework,ui` |
| `hap_bootstrap/clock.h` | Wall Clock 创建、校准和日历转换 | `wall-clock` |
| `hap_bootstrap/scheduler.h` | Scheduler 创建、容量及 Clock 借用 | `scheduler` |
| `hap_bootstrap/output/grant.h` | 可选 lease 原语创建及 Clock 借用 | `output-grant` |
| `hap_bootstrap/voice/input.h` | Frontend 所有权及 Voice Input 生命周期 | `voice-input` |
| `hap_bootstrap/voice/activity_detector.h` | 活动检测器创建与销毁生命周期 | `voice-local-endpoint` |
| `hap_bootstrap/kws/detector.h` | 不限词的 Detector 构造和生命周期 | `kws-detector` |
| `hap_bootstrap/kws/listener.h` | Source/Detector 借用与运行器生命周期 | `kws-listener` |
| `hap_bootstrap/audio/playback.h` | Playback 与不可变 PCM Source 构造 | `audio-playback` |
| `hap_bootstrap/audio/stream.h` | 有界 PCM Stream 与受控 Source 构造 | `audio-stream` |
| `hap_bootstrap/voice/session.h` | VoiceSession 创建和销毁（借用 Audio/Provider/KWS） | `framework,voice,audio` |
| `hap_bootstrap/kws/engine.h` | KWS Engine 创建和生命周期 | `framework,kws` |
| `hap_bootstrap/media/camera.h` | Camera start/activate/quiesce/stop/destroy 生命周期 | `camera-interface`；调用函数还需 `camera` |
| `hap_bootstrap/network.h` | Network 对象创建和生命周期 | `framework,network` |
| `hap_bootstrap/network/provisioning.h` | Provisioning 对象创建和生命周期 | `framework,network-provisioning` |
| `hap_bootstrap/communication/ble/link.h` | BLE Link 创建和生命周期接口 | `ble-link` |
| `hap_bootstrap/communication/ble/runtime.h` | BLE Runtime 创建、对象图校验与生命周期 | `ble-runtime-interface`；调用函数还需 `ble-runtime` |
| `hap_bootstrap/communication/ble/adapter.h` | Generic BLE Adapter 创建、Runtime 关联与生命周期 | `ble-interface`；调用函数还需 `ble` |
| `hap_bootstrap/communication/ble/generic_link.h` | Generic Adapter 的 GATT 通道到既有 BLE Link 的映射 | `ble-link-over-generic-interface`；调用 Factory 还需 `ble-link-over-generic` |
| `hap_bootstrap/settings/store.h` | Settings Store 创建、生命周期与受控 Factory Reset | `settings` |
| `hap_bootstrap/storage/record_store.h` | Record Store 构造、容量、Worker 和停止屏障 | `record-store` |
| `hap_bootstrap/rtc.h` | 同步 RTC 的 start/stop/destroy 生命周期 | `rtc-calendar` |

---

## Extension SPI（`hap_extension/`）

自定义 Provider 实现时依赖本层 Header。每个 SPI 定义了 Backend 必须实现的
操作表和 Framework 提供的公共 Handle 创建入口。

| Header | 职责 | 基础 Feature |
|---|---|---|
| `hap_extension/input/pager.h` | 可替换分页控制器的操作表与 Handle 创建入口 | `input-pager` |
| `hap_extension/provider/agent_provider.h` | AgentProvider Core SPI：Backend 操作表和 create | `framework` |
| `hap_extension/provider/agent_text.h` | AgentProvider Text Port SPI | `framework,agent-text` |
| `hap_extension/provider/agent_image.h` | 可选图片输入 Port SPI | `agent-image` |
| `hap_extension/provider/agent_video.h` | 可选视频控制与帧输入 Port SPI | `agent-video` |
| `hap_extension/provider/agent_audio.h` | AgentProvider Audio Port SPI | `framework,audio` |
| `hap_extension/network/provider.h` | Network Provider SPI | `framework,network` |
| `hap_extension/network/provisioning_provider.h` | Provisioning Provider SPI | `framework,network-provisioning` |
| `hap_extension/communication/ble/link_provider.h` | BLE Link 完整 Provider SPI 与三个上报入口 | `ble-link` |
| `hap_extension/communication/ble/runtime_provider.h` | BLE Runtime 完整流程 Provider SPI 与对象图合同 | `ble-runtime-interface`；调用 Wrapper 还需 `ble-runtime` |
| `hap_extension/communication/ble/provider.h` | Generic BLE Adapter 完整流程 Provider SPI | `ble-interface`；调用 Wrapper 还需 `ble` |
| `hap_extension/communication/ble/bond_store.h` | BLE Bond Store 小型 SPI | `ble-interface`；调用 Wrapper 还需 `ble` |
| `hap_extension/communication/ble/identity.h` | BLE Device Identity 小型 SPI | `ble-interface`；调用 Wrapper 还需 `ble` |
| `hap_extension/communication/ble/pairing_delegate.h` | Pairing UI/策略 Delegate 小型 SPI | `ble-interface`；调用 Wrapper 还需 `ble` |
| `hap_extension/communication/ble/radio_bsp.h` | 外部 RF 电源、天线通路与 RF Switch SPI | `ble-runtime-interface`；调用 Wrapper 还需 `ble-runtime` |
| `hap_extension/communication/ble/hci_transport.h` | 有界 HCI Command/Event/ACL Transport SPI | `ble-runtime-interface`；调用 Wrapper 还需 `ble-runtime` |
| `hap_extension/settings/provider.h` | Settings Provider Limits、生命周期与 Bytes SPI | `settings` |
| `hap_extension/storage/record_provider.h` | 通用字节记录的原子替换 Provider SPI | `record-store` |
| `hap_extension/rtc/provider.h` | 可替换 UTC 日历时间源与 Facade Factory | `rtc-calendar` |
| `hap_extension/input/button/gesture_provider.h` | Button Gesture Provider SPI | `framework,input,button` |
| `hap_extension/input/touch/provider.h` | Raw Touch Provider SPI、Event Sink、状态和 Provider 对象合同 | `touch-interface`；调用函数还需 `touch` |
| `hap_extension/sensing/ambient_light_provider.h` | 可替换环境光 Provider SPI 与 Handle Factory | `sensing-ambient-light` |
| `hap_extension/sensing/proximity_provider.h` | 可替换反射式接近 Provider SPI 与 Handle Factory | `sensing-proximity` |
| `hap_extension/sensing/battery_provider.h` | 可替换电量感知 Provider SPI 与 Handle Factory | `sensing-battery` |
| `hap_extension/kws/provider.h` | 回调 KWS 与不限词的 Detector SPI | `kws,kws-detector` |
| `hap_extension/audio/provider.h` | Source/Sink、drain、限时准备/激活/停止 SPI | `audio,audio-drain,audio-control` |
| `hap_extension/voice/frontend.h` | PCM、活动、唤醒边界、连续性及限时生命周期 | `voice-input` |
| `hap_extension/voice/activity_detector.h` | 可替换同步活动检测器的操作表与结果 | `voice-local-endpoint` |
| `hap_extension/media/camera_provider.h` | Camera Provider SPI、静态 Profile 与 Frame 归还合同 | `camera-interface`；调用 Wrapper 还需 `camera` |
| `hap_extension/output/led/led_provider.h` | LED Provider SPI | `framework` |
| `hap_extension/output/servo/servo_provider.h` | 可替换单轴旋转位置 Provider SPI 与 Handle Factory | `framework,servo-rotation` |
| `hap_extension/output/display/display_device_provider.h` | Display Device Provider SPI | `framework,display` |

---

## ESP32 Platform 接入（`hap_esp32_bootstrap/`）

本层包含 ESP32 专属的 Composition 构造接口和预编译 Adapter。使用前必须从
`SDK_INFO` 确认对应 Feature，并在 Product 的 `idf_component.yml` 声明所需官方
Component。

| Header | 职责 | Feature | Product 额外依赖 |
|---|---|---|---|
| `hap_esp32_bootstrap/media/jpeg_decoder.h` | JPEG Frame 同步解码为自持有 RGB565 Frame | `esp32-jpeg-decoder` | ESP32 JPEG 组件 |
| `hap_esp32_bootstrap/voice/esp_sr_frontend.h` | 四词选择、单一双麦/参考 AFE、24→16 FIR、VAD | `voice-input,esp32-esp-sr-frontend` | ESP32-S3 SDK；ESP-SR、srmodels 分区 |
| `hap_esp32_bootstrap/voice/esp_sr_vad.h` | 独立单声道 PCM VAD Factory | `voice-local-endpoint,esp32-esp-sr-vad` | `espressif/esp-sr ==2.4.6`；无需模型分区 |
| `hap_esp32_bootstrap/communication/ble/nimble_link.h` | ESP-NimBLE 默认 BLE Link Factory 配置与构造声明 | `esp32-nimble-ble-link` | ESP-IDF `bt`；启用 Bluetooth、NimBLE、Peripheral 与 Broadcaster |
| `hap_esp32_bootstrap/communication/ble/runtime.h` | ESP32-S3/C3 片上 BLE Runtime Factory 配置 ABI | `esp32-ble-runtime-interface`；调用 Factory 还需 `esp32-ble-runtime` | ESP-IDF `bt`；Runtime 是 Controller/Host 唯一 Owner |
| `hap_esp32_bootstrap/communication/ble/nimble_provider.h` | ESP-NimBLE Generic BLE Full Provider Factory 配置 ABI | `esp32-nimble-ble-provider-interface`；调用 Factory 还需 `esp32-nimble-ble-provider` | ESP-IDF `bt`；与直接 ESP-NimBLE Link Provider 互斥 |
| `hap_esp32_bootstrap/network/wifi_sta.h` | Wi-Fi STA Network Adapter 与显式 RX 缓冲配置 | `esp32-wifi-sta,esp32-wifi-rx-buffers` | ESP-IDF Wi-Fi |
| `hap_esp32_bootstrap/network/wifi_provisioning.h` | Wi-Fi Provisioning Adapter；生成热点与配网页的双二维码图片（152x152 RGB565 Frame） | `esp32-wifi-provisioning`；二维码需 `esp32-wifi-provisioning-qr` | SoftAP/HTTP |
| `hap_esp32_bootstrap/network/service.h` | Composition 配网生命周期、消费者停止/释放屏障、重新配网、凭据重置与状态查询 | `esp32-network-service` | Wi-Fi Provisioning |
| `hap_esp32_bootstrap/credential/nvs.h` | NVS Credential Store | `credential` | NVS 分区 |
| `hap_esp32_bootstrap/storage/nvs.h` | NVS 字符串键 Blob 读写、提交与命名空间维护 | `esp32-nvs-store` | Composition/Adapter 使用；命名空间单一 Owner |
| `hap_esp32_bootstrap/settings/nvs.h` | NVS Product Settings Store Factory | `esp32-nvs-settings-provider` | NVS 分区；共享默认分区时不 Deinit |
| `hap_esp32_bootstrap/storage/nvs_record_store.h` | NVS Record Store Factory | `esp32-nvs-record-store` | 原子 Blob、Key 独占、共享分区不擦除或 Deinit |
| `hap_esp32_bootstrap/rtc/pcf85063a.h` | PCF85063A UTC 日历 RTC Factory | `rtc-calendar,esp32-pcf85063a-rtc` | 借用 ESP-IDF I2C Master Bus；设备地址 `0x51`；供电与引脚归 Board/Composition |
| `hap_esp32_bootstrap/provider/simple_websocket.h` | Text-only WebSocket Agent | `agent-simple-websocket` | `espressif/esp_websocket_client ==1.7.0` |
| `hap_esp32_bootstrap/provider/bailian_qwen_mmi.h` | 百炼 Qwen MMI Agent | `agent-bailian-qwen-mmi` | `espressif/cjson ==1.7.19~2` |
| `hap_esp32_bootstrap/input/button/espressif_gesture.h` | 官方 Button Gesture Adapter | `esp32-button-driver` | `espressif/button ==4.1.7` |
| `hap_esp32_bootstrap/input/knob/espressif_action.h` | 官方低速旋钮 Action Adapter | `esp32-knob-driver` | `espressif/knob ==1.1.0` |
| `hap_esp32_bootstrap/input/touch/esp_lcd_action.h` | 官方 ESP-LCD Touch Handle 到现有 Action Ingress 的区域映射 Adapter | `esp32-esp-lcd-touch-action` | `espressif/esp_lcd_touch ==1.2.0` + 具体触控 Controller Component |
| `hap_esp32_bootstrap/input/touch/esp_lcd_touch.h` | ESP-LCD Raw Touch 的 Borrowed/Factory、Polling/IRQ 与坐标变换合同 | `esp32-esp-lcd-touch-provider-interface`；调用 Factory 还需 `esp32-esp-lcd-touch-provider` | `espressif/esp_lcd_touch ==1.2.0` + 具体触控 Controller Component |
| `hap_esp32_bootstrap/input/touch/stackchan_si12t.h` | StackChan Si12T 三分区电容触摸到 3×1 单触点 Raw Touch 的 Adapter | `esp32-stackchan-si12t-touch` | ESP-IDF I2C Master；借用 System I2C；默认地址 `0x68`、总线速率 `100 kHz` |
| `hap_esp32_bootstrap/input/gpio_edge.h` | GPIO 原始双边沿输入 | `input,esp32` | 独占一个 GPIO |
| `hap_esp32_bootstrap/sensing/ina226.h` | INA226 只读电池电压 Adapter，总线和地址由 Composition 配置 | `esp32-ina226-battery` | ESP-IDF I2C Master；借用系统 Bus，保留电源 Owner |
| `hap_esp32_bootstrap/power/axp2101.h` | AXP2101 共享 Owner、Battery Facade 与板级电源配置诊断 | `esp32-axp2101,sensing-battery` | ESP-IDF I2C Master；无额外托管 Component；板级供电轨和电池参数由 Composition 配置 |
| `hap_esp32_bootstrap/power/sleep.h` | ESP32 Light/Deep Sleep 与物理唤醒源 | `esp32-sleep` | ESP-IDF `esp_hw_support`；Composition 协调外围设备和业务启停 |
| `hap_esp32_bootstrap/sensing/ltr553.h` | LTR553 共享物理 Adapter，交出环境光与反射式接近两个 Facade | `esp32-ltr553` | ESP-IDF I2C Master；借用一个已初始化的 Bus；默认地址 `0x23` |
| `hap_esp32_bootstrap/output/led/gpio_led.h` | 官方数字 GPIO LED Adapter | `esp32-gpio-led-driver` | `espressif/led_indicator ==2.1.2` + 1 GPIO |
| `hap_esp32_bootstrap/output/led/ledc_led.h` | 官方单通道 LEDC 调光 LED Adapter | `esp32-ledc-led-driver` | `espressif/led_indicator ==2.1.2` + LEDC Timer/Channel |
| `hap_esp32_bootstrap/output/led/pwm_rgb_led.h` | 官方三路 PWM RGB LED Adapter | `esp32-pwm-rgb-led-driver` | `espressif/led_indicator ==2.1.2` + LEDC Timer/3 Channel |
| `hap_esp32_bootstrap/output/led/ws2812_led.h` | 官方 WS2812 单像素 RGB LED Adapter | `esp32-ws2812-led-driver` | `espressif/led_indicator ==2.1.2` + GPIO/灯带 Backend |
| `hap_esp32_bootstrap/output/led/stackchan_py32_led.h` | StackChan K151/K151-R PY32 左右分区 RGB LED Adapter | `esp32-stackchan-py32-led-driver` | ESP-IDF I2C；借用现有 System I2C 总线与共享 PY32 控制器 |
| `hap_esp32_bootstrap/output/servo/scs_servo.h` | SCS0009 共享 UART、首次校准原始位置读取与独立旋转位置轴 | `esp32-scs-servo` | ESP-IDF `esp_driver_uart`；一个独占 UART；每轴唯一 Servo ID |
| `hap_esp32_bootstrap/output/display/serial_lcd_transport.h` | Serial LCD Transport（SPI/QSPI） | `esp32-serial-lcd-transport` | SPI Host |
| `hap_esp32_bootstrap/output/led/gpio_led.h` | 数字 GPIO LED | `esp32-gpio-led-driver` | 独占一个 GPIO |
| `hap_esp32_bootstrap/output/led/pwm_rgb_led.h` | 三路 PWM RGB LED | `esp32-pwm-rgb-led-driver` | LEDC Timer + 3 Channel |
| `hap_esp32_bootstrap/output/led/ws2812_led.h` | WS2812 单像素 RGB LED | `esp32-ws2812-led-driver` | RMT 资源 |
| `hap_esp32_bootstrap/output/display/esp_lcd.h` | 通用 ESP-LCD RGB565 Device Provider | `esp32-esp-lcd-device-provider` | 独占 SPI Host + Panel IO；由产品板级模块提供配置与 factory |
| `hap_esp32_bootstrap/output/display/lvgl_font.h` | 独立字体句柄与版本化字体资源，供原生页面或 Renderer 装配 | `esp32-lvgl84-font` 或 `esp32-lvgl95-font` | 与 LVGL 8.4.0/9.5.0 精确匹配；不创建显示 Owner；生命周期见 Header |
| `hap_esp32_bootstrap/output/display/lvgl_renderer.h` | LVGL 8.4 Renderer 的完整 Composition 配置与 Factory 契约 | `esp32-lvgl-renderer-interface`；调用 Factory 还需 `esp32-lvgl-renderer` | `lvgl/lvgl ==8.4.0`、`espressif2022/esp_emote_gfx ==3.0.5`、`espressif/esp_mmap_assets ==1.4.0`、`espressif/cjson ==1.7.19~2`；一个存活实例；字体、图片像素由 Product 保持有效 |
| `hap_esp32_bootstrap/output/display/monochrome.h` | RGB565 输入到完整 MONO1 Shadow/Sink 的 Device Provider | `esp32-monochrome-display-device-provider` | 独占所选 Frame Sink 的 Panel/Bus；每个 Region 立即整屏提交 |
| `hap_esp32_bootstrap/audio/i2s_audio.h` | I2S Audio Source/Sink | `audio` | Board I2S/Codec 资源 |
| `hap_esp32_bootstrap/media/esp_camera.h` | 官方 esp32-camera 到 HAP Camera 的 Worker/Frame Lease Adapter | `esp32-camera-provider-interface`；调用 Factory 还需 `esp32-camera-provider` | `espressif/esp32-camera ==2.1.7`；DVP Pin 与 SCCB Bus 由 Product Board 提供 |
| `hap_esp32_bootstrap/audio/esp_sr_afe.h` | ESP-SR 单麦降噪 AudioSource 装饰器 | `esp32-esp-sr-afe` | `espressif/esp-sr ==2.4.6`；无需模型分区 |
| `hap_esp32_bootstrap/audio/esp_sr_aec.h` | 一路麦克风和同步回采参考的 AEC AudioSource | `esp32-esp-sr-aec` | ESP32-S3 发布包；`espressif/esp-sr ==2.4.6`；无需模型分区 |
| `hap_esp32_bootstrap/audio/esp_sr_array.h` | 双麦加同步参考的 AEC/BSS AudioSource | `esp32-esp-sr-array` | ESP32-S3、PSRAM、`espressif/esp-sr ==2.4.6`；无需模型分区 |
| `hap_esp32_bootstrap/audio/esp_sr_gain.h` | 固定数字增益与可选限幅 AudioSource | `esp32-esp-sr-gain` | `espressif/esp-sr ==2.4.6`；无需模型分区 |
| `hap_esp32_bootstrap/audio/codec_audio.h` | Codec 音频适配器（当前内置实现：ES8311 播放 + ES7210 采集）；多通道、GPIO PA、硬件音量及 drain | `esp32-codec-audio-multichannel,esp32-codec-controlled` | `espressif/esp_codec_dev ==1.6.1`；单 ES8311 不适用该内置适配器，可通过 `hap_extension/audio/provider.h` 接入对应驱动；需确认回采接线、通道顺序和资源预算 |
| `hap_esp32_bootstrap/kws/esp_sr.h` | ESP-SR KWS Engine 及四词 Detector Factory | `esp32-esp-sr-kws,kws-four-word` | `espressif/esp-sr ==2.4.6` + srmodels 分区 |
| `hap_esp32_bootstrap/diagnostics/memory.h` | ESP-IDF Heap/DMA/PSRAM 与可选失败回调 | `esp32-memory-diagnostics` | 显式选择全局回调 Owner 或转发接入 |
| `hap_esp32_bootstrap/diagnostics/resource_probe.h` | 任务栈/Heap/PSRAM 诊断采样 | `esp32` | 仅 HIL 诊断 |

---

## ESP32 Board Descriptor（`hap_esp32_extension/` + `hap_esp32_boards/`）

| Header | 职责 | Feature |
|---|---|---|
| `hap_esp32_extension/board.h` | 通用 Board Descriptor：GPIO Button Binding 和校验 | `esp32` |
| `hap_esp32_extension/voice_board.h` | Voice Board Descriptor：I2S/Codec/PA 资源 | `esp32,audio` |
| `hap_esp32_boards/waveshare/esp32_s3_rlcd_4_2_display.h` | Waveshare ESP32-S3-RLCD-4.2 ST7305 Display 预置 | `esp32-board-waveshare-esp32-s3-rlcd-4-2-display` |

---

## CMake 工具

本表路径相对 SDK 根目录（`components/hap_esp32_sdk/`）；其余各表路径相对 `include/`。

| 文件 | 职责 | Feature |
|---|---|---|
| `cmake/HapWakeModels.cmake` | 最终选词配置校验、官方模型打包、分区容量检查和 Flash 接线 | `esp32-wake-model-config` |
| `cmake/HapDisplayAssets.cmake` | Display 素材 Bundle、静态图标及 `hap_generate_esp_emote_default_assets()` 官方表情资源构建 | `display,display-runtime-assets`；官方 EAF 另需 `esp32-esp-emote-renderer` |
| `cmake/HapEsp32DisplayBoardProfiles.cmake` | 加载 RLCD 4.2 的构建期参数，供素材生成与 Runtime Preset 共用 | `esp32-board-waveshare-esp32-s3-rlcd-4-2-display` |

---

## 使用规则

- **Feature 未列出即不可用**：Header 存在不代表二进制已交付。使用前必须从
  `SDK_INFO` 的 `HAP_FEATURES` 确认对应 Feature。
- **BLE Link 分层核对 Feature**：`ble-link-interface` 只声明公共 Header 集；
  `ble-link` 保证 `libhap.a` 包含 Framework Facade；`esp32-nimble-ble-link` 保证同一
  制品还包含 ESP-NimBLE Provider 与平台 Factory。默认 ESP32-S3/C3 SDK 同时交付
  三项，Product 选择平台 Factory 时还必须显式声明 `bt` 并启用对应 Kconfig。
- **LVGL Renderer 分层核对 Feature**：`esp32-lvgl-renderer-interface` 交付平台 Factory
  Header、完整配置模型和版本约束；只有 `SDK_INFO` 另外列出
  `esp32-lvgl-renderer` 时，`libhap.a` 才承诺包含 Factory 与 Adapter 的真实符号。
  Product 选择该 Renderer 时必须声明上表全部依赖，并启用
  `CONFIG_LV_FONT_FMT_TXT_LARGE=y`、`CONFIG_LV_USE_FONT_COMPRESSED=y`；其余 ABI
  约束由平台 Header 校验。可运行的
  Renderer 默认初始化宏只选择 16px 内置中文字库；产品可通过
  `HAP_ESP32_LVGL_RENDERER_CONFIG_WITH_FALLBACK_INITIALIZER` 选择角色字体与
  最终 fallback 字体，固件按实际引用链接资源。具体解析顺序与生命周期见该 Header。
  可运行的
  `esp32-lvgl-renderer` 与依赖 LVGL 9.4 的 `esp32-esp-emote-renderer` 互斥；接口
  Feature 不含二进制，因此允许与后者同时出现在接口 SDK。
- **Raw Touch 分层核对 Feature**：`touch-interface` 只交付 Product、Bootstrap 和
  Provider SPI 合同；`touch` 才承诺 Facade/Runtime 符号。
  `esp32-esp-lcd-touch-provider-interface` 只交付 ESP-LCD Adapter Config；调用平台
  Factory 还必须有 `esp32-esp-lcd-touch-provider`。Raw Touch Provider、Touch Action
  Adapter 和 LVGL Input Device 不能同时读取同一个 Controller Handle。
- **StackChan Si12T 边界**：`esp32-stackchan-si12t-touch` 交付平台 Header、Factory 与
  Adapter 符号，把 CH3/CH2/CH1 映射为 front/middle/back 三个逻辑位置。它只表达
  3×1 单触点 Raw Touch；Swipe 等手势由 Product 解释，不是通用 Si12T 十二键键盘或
  多触点能力。HAP Adapter 存活期间，BSP 或 Product 私有 Driver 不得重复读取地址
  `0x68`。
- **LTR553 分层核对 Feature**：`sensing-ambient-light` 和 `sensing-proximity` 分别
  承诺两个强类型 Facade 与 Provider SPI；只有另外包含 `esp32-ltr553` 时，SDK 才交付
  LTR553 平台 Factory。两路 Facade 共享一个物理 Device，但可以由 Product 分别使用。
- **不修改 SDK**：不修改 `include/` 中的 Header、`lib/` 中的二进制或构建文件。
- **精确 API 以 Header 为准**：流程文档和方案中的签名可能过期，
  编码前必须打开当前 SDK 中对应的 `.h` 确认。
- **初始化宏**：所有带 `size/version` 的结构体必须用对应 `_INITIALIZER` 宏初始化。

## Reminder

| Header | 用途 | Feature |
|---|---|---|
| `hap/reminder.h` | 时间确认、提醒记录、交付与顺延 | `reminder` |
| `hap_bootstrap/rules.h` | 规则表配置、创建与生命周期 | `event-rules` |
| `hap_bootstrap/reminder.h` | Reminder 配置、创建与生命周期 | `reminder` |
| `hap_extension/reminder/scheduler.h` | 可替换的一次性唤醒端口 | `reminder` |
| `hap_esp32_bootstrap/rtc/bm8563.h` | BM8563 UTC 日历读写、校时与生命周期 | `esp32-bm8563-rtc` |
| `hap_esp32_bootstrap/reminder/esp_schedule.h` | 官方 esp_schedule Runtime 与 Scheduler Factory | `esp32-esp-schedule-reminder` |

- 原生 LVGL 9.5 表情：`hap_esp32_bootstrap/output/display/lvgl_face.h`，
  Feature `esp32-lvgl-face`；借用页面父对象，沿用调用方显示锁，销毁先于父对象。

## 内存诊断扩展

| Header | 职责 | Feature |
|---|---|---|
| `hap_bootstrap/diagnostics/memory.h` | Composition 启停与销毁 | `memory-diagnostics` |
| `hap_extension/diagnostics/memory_backend.h` | 自定义诊断后端 SPI | `memory-diagnostics` |
