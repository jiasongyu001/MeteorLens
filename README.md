# 星迹 MeteorLens 2.0.0

本地筛选流星照片与视频，支持逐条复检和导出。下载请进入 [V2.0.0 发布页](https://github.com/jiasongyu001/MeteorLens/releases/tag/v2.0.0)，不需要下载源码。

| 用途 | Windows x64 单文件 | macOS 12+ 测试版 |
| --- | --- | --- |
| 照片和视频 | MeteorLens-2.0.0-Lite-x64.exe（推荐）或 MeteorLens-2.0.0-x64.exe（完整版） | MeteorLens-2.0.0-macOS.zip |
| 仅照片 | MeteorLensPhoto-2.0.0-x64.exe | MeteorLensPhoto-2.0.0-macOS.zip |
| 仅视频 | MeteorLensVideo-2.0.0-x64.exe | MeteorLensVideo-2.0.0-macOS.zip |

Windows 双击运行，含视频功能的版本首次运行自动准备 FFmpeg。Mac 解压打开 .app，支持 Intel 与 Apple Silicon，未公证、未做 Mac 真机测试。Mac 使用系统媒体组件，功能及格式支持与 Windows 有差异。

[使用说明](使用说明.txt) 以合并版为例。独立版直接进入相应操作界面。视频复检结果请在退出前导出。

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
