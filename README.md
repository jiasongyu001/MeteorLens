# 星迹 MeteorLens 2.0.0

从连续拍摄的星空照片或视频里找出疑似流星。逐条查看后，照片模式复制保留的原片，视频模式导出流星前后的片段。素材在本机处理，无需上传。

**第一次使用 Windows？** [下载 Windows 合并精简版（26.09 MB）](https://github.com/jiasongyu001/MeteorLens/releases/download/v2.0.0/MeteorLens-2.0.0-Lite-x64.exe)，双击运行即可。左上角可切换照片和视频。只需下载一个文件。

## 选择版本

| 用途 | Windows x64 · 单文件 EXE | macOS 12+ · 测试版 ZIP |
|---|---|---|
| 照片和视频 | [精简版 · 26.09 MB](https://github.com/jiasongyu001/MeteorLens/releases/download/v2.0.0/MeteorLens-2.0.0-Lite-x64.exe)　[完整版 · 111.36 MB](https://github.com/jiasongyu001/MeteorLens/releases/download/v2.0.0/MeteorLens-2.0.0-x64.exe) | [合并版 · 3.09 MB](https://github.com/jiasongyu001/MeteorLens/releases/download/v2.0.0/MeteorLens-2.0.0-macOS.zip) |
| 只筛照片 | [照片版 · 5.35 MB](https://github.com/jiasongyu001/MeteorLens/releases/download/v2.0.0/MeteorLensPhoto-2.0.0-x64.exe) | [照片版 · 2.74 MB](https://github.com/jiasongyu001/MeteorLens/releases/download/v2.0.0/MeteorLensPhoto-2.0.0-macOS.zip) |
| 只筛视频 | [视频版 · 24.10 MB](https://github.com/jiasongyu001/MeteorLens/releases/download/v2.0.0/MeteorLensVideo-2.0.0-x64.exe) | [视频版 · 2.32 MB](https://github.com/jiasongyu001/MeteorLens/releases/download/v2.0.0/MeteorLensVideo-2.0.0-macOS.zip) |

- **Windows** 精简版和完整版使用同一套侦测算法，区别在视频组件。精简版遇到不支持的编码或音轨时，可以试完整版。含视频功能的 EXE 首次运行会自动准备 FFmpeg。
- **Mac** 解压后打开 .app。支持 Apple Silicon 和 Intel 双架构，尚未经过苹果公证和 Mac 真机测试。使用系统媒体组件，格式及导出参数与 Windows 版有差异。
- **独立版** 直接进入对应界面。发布页中的 Source code 供开发者使用，普通用户不用下载。

[完整图文教程](docs/guide.md) · [格式兼容表](docs/guide.md#formats) · [配置与实测速度](docs/guide.md#speed) · [常见问题](docs/guide.md#faq) · [全部下载](https://github.com/jiasongyu001/MeteorLens/releases/tag/v2.0.0)

## 第一次筛选

1. 先试一组连续照片或一个短视频。选择素材，保持「标准检测」，点击「开始扫描」。
2. 查看白圈内的轨迹，按 **Y** 保留、**N** 排除、**↓** 暂时跳过。Windows 按 **Ctrl+Z** 撤销，Mac 按 **⌘Z**。
3. Windows 点击「导出设置」选保存位置，再点「导出已保留」。Mac 点「选择输出位置」后导出。**视频判定请在关闭程序或重新扫描前导出。**

![Windows 合并版照片复检界面，右侧显示前后帧](docs/photo.jpg)

图中使用模拟素材，黄色编号对应[教程中的六个操作区](docs/guide.md#start)。[查看视频界面](docs/guide.md#video)

## 源码与构建

本仓库保存 2.0.0 的应用源码和构建脚本，未包含第三方工具链、大型依赖构建目录或用户素材。发布包来自原开发工作区。仓库副本将构建工具、FFmpeg、测试素材路径做了移植调整。

- unified 目录为合并版，standalone200 为独立版。各自的 video 子目录为 Windows 视频处理代码，mac、macPhoto、macVideo 为 Mac 版。
- Windows 构建使用 VS 2022 x64 开发命令提示符、Windows SDK、CMake 和 Ninja。将 VSROOT 设为本机 VS 安装目录。以下命令在仓库根目录执行。
- 将 OpenCV 4.8.1 和 LibRaw 0.22.3 源码分别放到 opencv-4.8.1、LibRaw-0.22.3。先执行 deps.cmd，再执行 raw.cmd。另按 deps.cmd 的 OpenCV 配置在 cvfast 目录启用 ENABLE_LIBJPEG_TURBO_SIMD 并构建 libjpeg-turbo 静态库，需 NASM。
- 精简版 FFmpeg 9.0.2 放到 vendor/lite/ffmpeg.exe，完整版本放到 unified/dist/ffmpeg.exe。ffmpeg-lite.sh 记录了在 FFmpeg 源码目录内使用 MinGW、x264、dav1d、zlib 时的精简构建参数。第三方许可和来源见 unified/licenses-lite.txt、unified/licenses.txt、json.LICENSE.MIT。
- 执行 unified\lite.cmd 或 unified\portable.cmd 生成合并版。执行 standalone200\release.cmd 生成照片、视频独立版。产物在各自 publication 目录。
- macOS 交叉构建沿用 Windows 环境下 Zig、Python 3、Node.js 和已有 OpenCV 头文件。将 Zig 放在 v131/mac/tools/ziglang/zig.exe。进入 v131/mac，对 aarch64、x86_64 分别运行 python build.py 架构 cv 和 python build.py 架构 more 准备对象文件。v133 目录保留 Mac 构建所依赖的照片算法头文件。
- 进入 unified/mac，依次运行 python both.py、python package.py、python verify.py。独立版在 standalone200 中运行 python macrelease.py。
- 测试需自行提供 v131/roof5 下的五张照片和 fixtures/videos 下的测试视频。检测与人工复检可能存在误报和漏检。
