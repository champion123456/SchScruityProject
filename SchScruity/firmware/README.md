# ESP32 固件工程

工程内置配套二进制 SDK，提供程序入口、初始化流程和产品代码骨架。初始程序只运行最小应用，硬件与云端能力按产品需要添加。

## 工程目录

| 位置 | 用途 |
|---|---|
| `src/product/` | 产品状态、命令处理和业务行为 |
| `src/composition/` | 创建、连接和管理产品使用的能力 |
| `src/app_main.c`、`src/bootstrap.c` | 程序入口和整机启动流程，通常无需修改 |
| `main/CMakeLists.txt` | 登记源文件；新增 `.c` 文件后更新 `SRCS` |
| `main/idf_component.yml` | 声明产品实际使用的第三方依赖 |
| `sdkconfig.defaults` | Flash、PSRAM、分区及其他固件配置 |
| `cmake/FirmwareBuild.cmake` | 加载配置和注入构建期凭证 |
| `components/hap_esp32_sdk/` | 配套 SDK、公共接口和版本信息 |
| `optional_components/` | 按需选用的第三方源码组件，各自保留许可和版本信息 |

启动顺序为 `app_main → Bootstrap → Composition → Product`。产品行为写在 `src/product/`，能力初始化和资源管理写在 `src/composition/`。

## 配置开发板

根据已确认的板卡参数，把 Flash 容量、PSRAM 模式和频率等配置写入 `sdkconfig.defaults`，保留 SDK 要求的 `CONFIG_FREERTOS_HZ=1000`。更换芯片时，需要同时使用与目标芯片匹配的 SDK。

本地联调配置可写入 `sdkconfig.defaults.local`，它在产品 defaults 之后加载，并被 Git 忽略。使用产品已定义的 Kconfig 键，不把真实 Wi-Fi 密码等凭证写入受版本控制的文件。

本地重复构建时，已有 `build/sdkconfig` 的值优先于 defaults。修改 defaults 后，先把需要保留的配置写入上述输入文件，再清理并重新构建：

```bash
idf.py fullclean
idf.py build
```

## 构建与烧录

本工程使用 `esp32s3` 和 ESP-IDF `6.0.2`。激活对应环境后，在固件工程根目录执行以下命令；也可使用下文的 EIM 方式。

使用 ESP-GSP 时，按工作区 `.docs/hap-esp32-sdk/esp32/hap-display/SKILL.md` 准备匹配的 GSPC；需要 `esp-gsp-tools` 时，将其安装到实际构建所用的 Python 环境。编译 GSP 场景时，脚手架自动检查场景引用的字体、图片、变形目标和字符集文件。如果静态文字或声明的字符集缺少字形，构建会失败。根据日志中的场景和 Unicode 码点补齐字体后重新构建。

实时中文字幕使用工程自带的 `tools/prepare_voice_font.py`，见下文「生成中文字幕字体」。额外嵌入的裸 S16 PCM 可用 `python tools/check_scene_assets.py --s16-pcm <音频.pcm>` 校验，并把文件加入构建依赖。

构建固件：

```bash
idf.py build
```

连接开发板后，替换串口路径，再烧录并查看日志：

```bash
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

初始程序启动成功时输出 `hap_firmware: start_ok status=HAP_OK`。

使用 EIM 时，将 `idf.py` 命令放入 `eim run`，例如 `eim run 'idf.py build' v6.0.2`。

## 添加能力

使用 SDK 自带能力时，先从 `components/hap_esp32_sdk/SDK_INFO` 的 `HAP_FEATURES` 确认交付范围，再按工作区 `.docs/hap-esp32-sdk/index.md` 定位接入流程和依赖。具体接口查阅公共接口索引 `components/hap_esp32_sdk/include/HEADERS.md`。产品直接使用的第三方 Component 按其版本、Target、工具链和依赖核对。

新建显示功能默认评估产品直接使用 ESP-GSP，通过当前资料索引或按组件名查找接入指南、案例与组件资料，核对所用版本的接入条件。已有显示工程继续沿当前路线维护。空脚手架不预装 GSP，仅在产品需要显示时添加组件及场景、字体和素材。

只添加产品实际使用的组件。在 Composition 中按依赖顺序创建和启动对象，停止时反向释放；同一硬件资源由一个实现持有。完成接入后，在目标开发板上验证实际行为。

使用 CST9217/CST9220 时，取消 `main/idf_component.yml` 中 CST92xx 依赖的注释，
按[组件说明](optional_components/78__esp_lcd_touch_cst92xx/README.md)接入随包修复版。
该源码目录默认不参与依赖解析、编译或初始化；其他板卡无需启用。

### 生成中文字幕字体

在工程根目录运行，Python 环境需安装 fonttools。将 `WIKI_DIR` 指向 Wiki 根目录，以下示例使用公共黑体。使用宋体时，将两个输入同时换为 `noto-serif-sc` 目录里的字体和对应许可。

```sh
WIKI_DIR=/path/to/wiki
python tools/prepare_voice_font.py \
  --source "$WIKI_DIR/assets/fonts/noto-sans-sc/NotoSansSC-Variable.ttf" \
  --license "$WIKI_DIR/assets/fonts/noto-sans-sc/NotoSansSC-OFL.txt"
python tools/prepare_voice_font.py --check
```

工具生成 `assets/fonts/VoiceSubtitle.ttf` 和 `src/product/ui/voice_font_coverage.h`，并将许可放入字体目录。默认覆盖 3,755 个 GB2312 一级汉字、数字和标点。需要额外文字时，将其写入 UTF-8 文件 `assets/fonts/subtitle-characters.txt` 后重新生成。源字体须采用 OFL 1.1，具备 TrueType 轮廓和单一 `wght` 轴。用 `--weight` 指定该轴范围内的字重，默认 600。`--check` 核对实际字体与覆盖表，适合在构建时调用。GSP 工程用 `gsp_add_bundle(... DYNAMIC_FONT ...)` 嵌入生成的 TTF。

## 百炼接入

仅当产品使用百炼、且 `SDK_INFO` 包含 `agent-bailian-qwen-mmi` 时，在根 `CMakeLists.txt` 加载 `FirmwareBuild.cmake` 之前配置：

```cmake
set(HAP_AGENT_PROVIDER "bailian_qwen_mmi" CACHE STRING "" FORCE)
```

平台构建使用已绑定的百炼凭证；下载工程后，本地重建使用随工程提供的 `.hap/bailian-credentials.json`。没有该文件时仍可编译，但百炼不可用。不要把 API Key 写进 CMake 或业务源码；凭证文件和包含凭证的固件按敏感文件保管。

产品指定的 App ID 优先于平台默认值，最终 App ID 不能为空。Composition 使用 `src/composition/credentials.h` 提供的接口接入，详细流程见工作区 `.docs/hap-esp32-sdk/flows/network-and-agent.md`。

`src/composition/credentials.c` 集中管理 Credential Store 生命周期、App ID 解析和无凭证实现；构建时注入凭证源码后，自动使用生成的凭证实现。

许可和第三方声明见本文末尾。

## 使用和分发条件（LICENSE）

```text
HAP INTERNAL EXPERIMENTAL LICENSE

Copyright (c) 2026 HAP Project Contributors. All rights reserved.

This software and its accompanying materials are provided solely for internal
experimental evaluation of the HAP fixed-firmware scaffold. They may not be
used for production, redistributed, sublicensed, or disclosed outside the
authorized evaluation group without prior written permission from the rights
holder.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY, FITNESS
FOR A PARTICULAR PURPOSE, AND NON-INFRINGEMENT. IN NO EVENT SHALL THE RIGHTS
HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER LIABILITY
ARISING FROM THE SOFTWARE OR ITS USE.

This is an internal experimental license, not an open-source license.

```

## 第三方声明（NOTICE）

```text
HAP ESP32 SDK NOTICE (redistributable)

This SDK embeds the Bailian Qwen MMI v1.3.0 binary libraries
(libqwen_sdk.a, libc_no_license.a, libc_mmi_cmd.a, libc_mmi_cmd_volume.a;
SHA-256 digests are listed in THIRD_PARTY_INFO).

The Bailian Qwen MMI libraries are produced by an internal Bailian team.
External distribution of this SDK is approved by the internal delivery
record registered at
hap-kit source repository: sdk/platforms/esp32/third_party/qwen_mmi/redistribution-approval.yaml
(external_distribution: approved).

Usage constraints:
1. All Qwen capabilities must be used through the HAP Provider interfaces.
   Linking a second copy of the Bailian SDK or calling c_mmi_*/conv_*
   symbols directly from product code is prohibited: the embedded Qwen
   runtime is a process-global singleton owned exclusively by the HAP
   Provider adapter.
2. Qwen public headers are Apache-2.0. Redistribution of this SDK must
   keep this NOTICE and THIRD_PARTY_INFO intact.
3. Do not extract, rehost, or redistribute the embedded Qwen libraries
   separately from this SDK package.

Controlled ES7210/ES8311 codec drivers

The controlled audio adapter includes portions of Espressif esp_codec_dev
1.6.1, Copyright 2023 Espressif Systems (Shanghai) CO LTD, under Apache-2.0.
HAP modifies these drivers to preserve partial-enable teardown state and
propagate mute, configuration and close errors. The modifications are built
under HAP private factory symbols; the ordinary vendor factories are separate.

QR Code generator (Project Nayuki, from LVGL v8.4.0).
Copyright (c) Project Nayuki. (MIT License)
 https://www.nayuki.io/page/qr-code-generator-library

 Permission is hereby granted, free of charge, to any person obtaining a copy of
 this software and associated documentation files (the "Software"), to deal in
 the Software without restriction, including without limitation the rights to
 use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 the Software, and to permit persons to whom the Software is furnished to do so,
 subject to the following conditions:
 - The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.
 - The Software is provided "as is", without warranty of any kind, express or
   implied, including but not limited to the warranties of merchantability,
   fitness for a particular purpose and noninfringement. In no event shall the
   authors or copyright holders be liable for any claim, damages or other
   liability, whether in an action of contract, tort or otherwise, arising from,
   out of or in connection with the Software or the use or other dealings in the
   Software.


AXP2101 register mappings were checked against XPowersLib 0.3.3.
The HAP adapter does not link the XPowersLib runtime.
Source: https://components.espressif.com/components/cube32esp/xpowerslib/versions/0.3.3

MIT License

Copyright (c) 2022 lewis he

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


```
