# UDS OTA 调试服务端

基于 Qt 6 的 UDS（ISO 14229）ECU 模拟器，用于在没有真实硬件的条件下调试 OTA 上位机。

模拟器作为 UDS 服务端运行在 Windows 上，通过 ZLG USBCAN 设备收发经典 CAN 报文，实现完整的刷写流程：会话切换、安全访问、指纹写入、请求下载、数据传输、例程校验、ECU 复位。接收到的镜像写入内存镜像并实时落盘为 `.bin` 文件，便于与上位机原文件比对。

- 传输层：[lib_iso15765](lib_iso15765/)（ISO 15765-2，单帧 / 多帧 / 流控 / 超时）
- 设备层：ZLG ControlCAN（CANalyst-II / USBCAN 系列）
- 详细设计见 [doc/详细设计.md](doc/详细设计.md)

## 功能特性

- 帧级收发日志：时间、方向、CAN ID、DLC、完整数据（含 PCI 与填充字节），TX/RX 分色显示，支持导出
- 会话与安全状态可视化，下载进度与镜像 SHA-256 实时显示
- 统计收发**帧数**与**帧率**（1 秒窗口），响应计数分正/负/挂起
- S3 保活：任意命中请求 ID 的有效帧都会刷新链路计时，不依赖 `3E 80`
- 镜像擦除区间记录、CRC-32 校验、"写入未擦除区域"告警
- 清空镜像（填充 `0xFF`）、镜像另存
- 一键部署（windeployqt）、生成 zip 与 Qt Installer Framework 安装包

## 支持的 UDS 服务

| SID | 服务 | 说明 |
| --- | --- | --- |
| `0x10` | 诊断会话控制 | `0x01/0x02/0x03`，响应回显可配置 P2 与 P2* |
| `0x11` | ECU 复位 | `0x01/0x02/0x03`，之后进入 1.5 s 复位忙窗口（期间 `NRC 0x21`） |
| `0x14` | 清除诊断信息 | 返回 `0x54`，模拟器不存储 DTC |
| `0x22` | 读数据 | DID：`F184 F187 F189 F191 F193 F195`，支持一次读多个 |
| `0x27` | 安全访问 | `0x01/0x02`（等级 1）、`0x03/0x04`（等级 3），3 次失败锁定 |
| `0x28` | 通信控制 | `0x00..0x03`，仅回响应 |
| `0x2E` | 写数据 | 仅 `F184` 指纹，先 `7F 2E 78` 后正响应 |
| `0x31` | 例程控制 | `0x0202` CRC 校验、`0x0203` 占位确认、`0xFF00` 擦除、`0xFF01` 收尾确认 |
| `0x34` | 请求下载 | DFI `0x00`，ALFID 1–4 字节，最大块长度 4095 |
| `0x36` | 传输数据 | 块序号连续性检查，逐块落盘并记录 CRC 区间 |
| `0x37` | 请求传输退出 | 校验剩余长度，flush 并启动全镜像 SHA-256 |
| `0x3E` | 保持连接 | 支持抑制位，任意请求帧也可保活 |
| `0x85` | 控制 DTC 设置 | `0x00/0x01/0x02` |

否定响应码：`0x11 0x12 0x13 0x21 0x24 0x31 0x33 0x35 0x36 0x7F`。

## 架构

```
MainWindow（主线程）      界面 / 日志批量刷新 / 镜像操作
      ▲ Qt 信号
UdsServer（QThread，1ms 轮询）  会话与安全状态机 / 服务分发 / 下载 / CRC / SHA-256
      ▲ 帧队列（QMutex）
CANThread（QThread）     VCI_Receive 批量收帧 / VCI_Transmit 发送
      ▲
lib_iso15765（C）         ISO-TP 状态机
```

- `UdsServer` 内部的轮询顺序固定为：收帧 → ISO-TP 轮询 → 发送调度 → SHA-256 分片 → 复位忙 → S3 判定 → 统计上报
- `main()` 调用 `timeBeginPeriod(1)`，保证 STmin 与超时按毫秒生效
- 功能寻址帧在送入 ISO-TP 前改写为物理请求 ID，响应统一发到响应 ID

## 环境要求

| 项 | 版本 |
| --- | --- |
| 系统 | Windows 10/11 x64 |
| Qt | 6.x（Core / Gui / Widgets，MinGW 套件） |
| 编译器 | MinGW 13.1（或 MSVC 2019+） |
| CMake | ≥ 3.22 |
| 构建工具 | Ninja |
| 硬件 | ZLG USBCAN 系列（CANalyst-II 等）及驱动 |
| 打包（可选） | Qt Installer Framework 4.x |

## 构建

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH=C:/Qt/6.10.1/mingw_64
cmake --build build
```

构建时 `PATH` 需包含 Qt 的 `bin` 与 MinGW 的 `bin`。产物位于 `build/bin/UDS/`，POST_BUILD 会自动复制 `ControlCAN.dll` 并调用 `windeployqt` 部署 Qt 运行时，因此该目录可直接分发运行。

## 打包

```bash
cmake --build build --target UDS_zip        # build/bin/UDS-zip/UDS-1.0.0-x64-<日期>.zip
cmake --build build --target UDS_installer  # build/bin/UDS-installer/...-installer.exe
```

- 安装包基于 Qt Installer Framework，自动在 Qt 安装目录的 `Tools/QtInstallerFramework/<ver>` 下探测；也可用 `QIFW_PATH` 环境变量指定
- 安装目标目录为 `@ApplicationsDir@/UDS`，附带开始菜单与桌面快捷方式
- 版本号取自 `project(UDS VERSION ...)`

## 使用

1. 打开 `UDS.exe`，选择设备类型、索引、通道与波特率，点击 **打开设备**
2. 设置请求 ID / 响应 ID / 功能 ID、镜像基址与大小、镜像文件路径，点击 **启动服务**
3. 上位机发起诊断请求，界面实时显示：
   - **状态**：当前会话、解锁等级、下载进度、镜像 SHA-256
   - **统计**：请求数、正/负/挂起响应数、收发帧数、帧率
   - **UDS 日志**：逐帧收发记录与事件（如 `S3 超时，回到默认会话`）
4. 刷写结束后用 **另存镜像** 导出，与原始文件比对 SHA-256

### 默认参数

| 项 | 默认值 |
| --- | --- |
| 请求 ID / 响应 ID / 功能 ID | `0x7DC` / `0x7D4` / `0x7DF`（标准帧） |
| 镜像基址 / 大小 | `0x80040000` / 4 MB |
| 镜像文件 | `flash_image.bin`（工作目录） |
| P2 | 50 ms |
| 波特率 | 500 kbit/s |
| S3 超时 | 5500 ms |

## 典型 OTA 时序

```
10 83                    扩展会话（抑制正响应）
31 01 FF 00 <44 addr len> 擦除 APP 段
34 00 44 <addr> <len>    请求下载
36 <seq> <data> ...      数据传输（最大块 4095）
37                       退出传输
31 01 FF 01              收尾确认
31 01 02 02 <crc32>      下载完整性校验
11 01                    ECU 复位
```

> `UDS_Tool` 的演示程序使用 `F001/F002` 作为检查例程，本模拟器未实现这两个 ID，直接运行会在对应步骤收到 `NRC 0x31`；改用 `0202/0203` 即可走完整流程。

## 已知限制

- `0x27` 的 key 校验为占位实现，任意 4 字节 key 均可解锁（`securityaccess.cpp` 中 TODO）
- `0x28` 只回响应，`0x85` 仅记录状态，均不改变总线行为
- 仅经典 CAN（8 字节帧），不支持 CAN FD
- 同一进程只支持一个服务端实例，同一时刻只服务一个测试仪
- 镜像全量驻留内存（默认 4 MB），日志表无行数上限
- 功能寻址只做 ID 改写，不实现多 ECU 响应时序

## 目录结构

```
.
├── CMakeLists.txt
├── cmake/
│   ├── h.cmake                 # windeployqt 部署、zip 打包
│   └── qifw/                   # 安装包（config.xml、package.xml、installscript.js）
├── doc/详细设计.md
├── main.cpp
├── mainwindow.{h,cpp}          # 界面
├── udsserver.{h,cpp}           # UDS 服务端核心
├── flashimage.{h,cpp}          # 内存镜像、擦除区间、CRC / SHA-256
├── securityaccess.{h,cpp}      # 安全访问
├── canthread.{h,cpp}           # CAN 设备线程
├── canframe.h                  # 跨线程帧类型
├── ControlCAN.{h,lib,dll}      # ZLG 设备驱动
└── lib_iso15765/               # ISO-TP 协议栈
```

## 许可证

本仓库自有代码采用 [MIT License](LICENSE)。第三方组件遵循各自许可：

| 组件 | 许可 | 说明 |
| --- | --- | --- |
| [lib_iso15765](lib_iso15765/) | BSD-2-Clause | 见源文件头部版权声明 |
| Qt 6 | LGPLv3 / 商业许可 | 动态链接部署 |
| ZLG ControlCAN | 随 ZLG 设备 SDK 分发 | 运行依赖 `ControlCAN.dll` |
