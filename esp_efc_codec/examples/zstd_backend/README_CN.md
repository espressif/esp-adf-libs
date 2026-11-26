# EFC 自定义 Zstd 压缩后端示例

- [English Version](./README.md)
- 例程难度：⭐⭐

## 例程简介

本示例演示如何通过流式解码接口 `esp_efc_dec_open_stream()` 将 **Zstandard (Zstd)** 作为 `esp_efc_codec` 的自定义外部压缩后端，无需修改预编译库 `libesp_efc_codec.a`。

```text
无压缩 PRED EFC (z=OFF) --> PC 端 Zstd 压缩 --> giphy_zstd.efc --> efc_zstd_read_cb() --> esp_efc_dec_open_stream()
```

### 工作原理

1. **编译前自动生成测试资源（`main/CMakeLists.txt` 与 `scripts/gen_zstd_efc.py`）：**
   - 在 CMake 配置阶段，`scripts/gen_zstd_efc.py` 自动从 `test_app/main/assets/giphy_z.efc`（`347,494 B`）复制一份 `giphy_z.efc` 到构建目录，同时将其中的 `PRED` 平面（`struct`、`modes`、`lits`）还原并使用 Zstd（level 19）按 4 个独立 RFC 8878 Zstd 帧（带 24 字节 `0x184D2A50` skippable 帧头）重压缩生成 `giphy_zstd.efc`（`331,963 B`）。
   - 若在独立导出的工程中未找到 `test_app/main/assets/giphy_z.efc`，脚本会自动合成一段最小可用的 `PRED` 测试动画以保证独立编译通过。
   - 两个文件均通过 `EMBED_FILES` 直接嵌入固件镜像。
2. **设备端 Zstd 流式回调解码（`main/zstd_dec.c` 与 `main/zstd_backend_main.c`）：**
   - 集成单文件 BSD-3-Clause Zstd 解码器 `zstd_dec.c`（RFC 8878）。
   - 实现 `efc_zstd_read_cb()`（`esp_efc_dec_read_cb_t`）：
     - 在 `esp_efc_dec_open_stream()` 阶段仅解压约 564 字节的文件头、调色板与帧目录（耗时约 `385 µs`）。
     - 在第 0 帧（`I-frame`）仅将 `struct` 平面直接解压至 `d->struct_buf`，将首帧输出延迟缩短近一半。
     - 在第 1 帧（首个 `P-frame`）将 `modes` 与 `lits` 平面**直接解压至 `d->modes_buf` 与 `d->lits_buf`**（零额外全文件中转缓冲区），并在解压完成后立即释放 `ZSTD_DCtx`。
3. **基准对比测试（`app_main`）：**
   - 对比标准 `zlib` 接口（`esp_efc_dec_open` 解码 `giphy_z.efc`）与自定义 `Zstd` 流式模式（`esp_efc_dec_open_stream` 解码 `giphy_zstd.efc`）的文件大小、打开耗时、首帧延迟与平均每帧解码耗时，并校验两者的全部解码像素 CRC 100% 一致。

### 文件结构

```text
├── CMakeLists.txt
├── partitions.csv              8 MB Flash 分区表（6 MB factory 分区）
├── sdkconfig.defaults          性能编译优化、8 MB Flash 与自定义分区表
├── sdkconfig.defaults.esp32s3  240 MHz 主频与八线 PSRAM 配置
├── sdkconfig.defaults.esp32p4  ESP32-P4 PSRAM 默认配置
├── scripts
│   └── gen_zstd_efc.py         编译前自动复制 giphy_z.efc 并生成 giphy_zstd.efc
└── main
    ├── CMakeLists.txt          调用 gen_zstd_efc.py 并通过 EMBED_FILES 嵌入固件
    ├── idf_component.yml       仅依赖 esp_efc_codec（不依赖 board manager）
    ├── zstd_dec.c              单文件 Zstd 解码器（RFC 8878）
    ├── zstd_dec.h              Zstd 解码器头文件
    └── zstd_backend_main.c     Zstd 流式读取回调与 zlib vs Zstd 性能对比
```

## 环境配置

### 硬件要求

- 带有 **PSRAM**（至少 `2 MB`，用于存放 480×480 RGB565 帧缓冲及测试缓冲）与 **8 MB Flash**（由 `sdkconfig.defaults` 与 `partitions.csv` 配置）的 ESP32-S3 或 ESP32-P4 开发板。
- 无需 LCD 屏幕、SD 卡或 `esp_board_manager` 配置。

### 宿主机前置依赖

- 已安装可用的 [ESP-IDF v5.5](https://docs.espressif.com/projects/esp-idf/zh_CN/v5.5/esp32s3/get-started/index.html) 及以上版本，并设置好 `IDF_PATH`。
- 宿主机 Python 3 环境可安装以下任意一种 Zstd 压缩支持（用于编译前生成 level-19 高压缩率测试资产）：
  - `pip install zstandard`、系统动态库 `libzstd`（`libzstd.so.1` / `libzstd.dylib`）或命令行工具 `zstd`。
  - 若宿主机均未安装，`scripts/gen_zstd_efc.py` 会自动回退为生成符合 RFC 8878 标准的无压缩 Raw-Block Zstd 帧，保证工程依然能够正常编译与验证。

## 编译和烧录

```bash
idf.py set-target esp32s3
idf.py build flash monitor
```

若使用 ESP32-P4：

```bash
idf.py set-target esp32p4
idf.py build flash monitor
```

## 示例输出

```text
I (325) efc_zstd_example: === EFC Custom Zstd Backend Benchmark ===
I (325) efc_zstd_example: Assets: giphy_z.efc (zlib)=347494 B | giphy_zstd.efc (zstd)=331963 B (-4.47%)
I (1310) efc_zstd_example: Clip: 480x480, 35 frames
I (1310) efc_zstd_example:   [1] Standard API (zlib) : size= 347494 B | open=109012 us | 1st_frame=118310 us | decode=15506.9 us/f ( 64.5 fps) | csum=0xfca1c019
I (1315) efc_zstd_example:   [2] Stream Mode  (zstd) : size= 331963 B | open=   385 us | 1st_frame= 60234 us | decode=14987.5 us/f ( 66.7 fps) | csum=0xfca1c019
I (1320) efc_zstd_example: PASS: Zstd stream mode pixels match standard zlib EFC 100% (csum=0xfca1c019)
```

## 技术支持与反馈

请通过以下渠道反馈：

- 技术问题请到 [esp32.com](https://esp32.com/viewforum.php?f=20) 论坛
- 功能请求或缺陷请在 `esp_efc_codec` 项目中提交 issue
