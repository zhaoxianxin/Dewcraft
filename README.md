# 滴答工坊 · Dewcraft

一款竖屏、离线的水滴物理解谜游戏。Cocos2d-x v4 和 C++14 驱动 Android 与 iPhone 两端。关卡、场景、界面、机关和音效均为本项目制作。

## 试玩

- Android 7.0 及以上的 ARM64 手机可安装 `dist/Dewcraft-Android.apk`。这是本地调试签名的体验包，原生库以 Release 配置编译。应用不申请联网权限。
- 在 Mac 上启动 iPhone 模拟器试玩，可运行 `tools/试玩.command`。模拟器专用包为 `dist/Dewcraft-Simulator-arm64.zip`，适用于 Apple 芯片的 Mac。
- iPhone 真机需要开发者签名。使用下方 Xcode 步骤安装。`Dewcraft-iPhone-unsigned.ipa` 是未签名的 ARM64 构建产物，无法直接在手机上安装。
- 源码压缩包不含编译产物。首次使用源码时请先构建所需平台。

### 启动画面

iPhone 的启动页在 `ios/Dewcraft/LaunchScreen.storyboard`。Android 的启动主题在 `android/app/src/main/res/values` 和 `values-v31`，Android 12 及以上先显示系统居中徽标。两端都使用森林背景和水滴徽标，主菜单绘制后启动画面会淡出。替换 `Resources/emblem.png` 时，请同步更新 `android/app/src/main/res/drawable-nodpi/dew_emblem.png`。

## 操作和计分

1. 从下方工具栏拖出机关，移动到水流路径上。点选后拖动圆环上的绿色旋钮，前 5 关和工坊以 1° 为单位旋转。第 6 关起，距离 15° 的整数倍不超过 5° 时会自动吸附。拖回工具栏可收起。
2. 弹力鼓改变反弹方向。导轨沿箭头输送液滴。喷射器沿喷口方向加速。海绵吸收后从铜嘴缓慢滴出。
3. 蓝色为水，金色为油，红色为岩浆。各自落入同色瓶口才计数，错色液体会消失。每个瓶子接满 50 滴即过关。接力关还要满足对应水路要求。
4. 关卡内可撤销、重开、暂停和查看手册。点灯泡显示参考摆法，拖入同类虚影附近可自动对齐。第一关默认有教学虚影。
5. 过关获得一星。未主动打开提示和用具数不超过参考解分别增加一星。每关只保留历史最佳星数。全部 5 章共 50 关，可任选关卡。
6. 关卡工坊提供 4 个本地存档。用加减号增减液体组，拖动水源、瓶子和墙，选中墙后可以旋转或移除。点击底部道具让数量在 0 到 6 之间循环。右上角三角按钮进入试玩。编辑器允许设计无解的关卡，试玩不会修改正式关卡星级。

## 第 6 至 50 关的水路接力

关卡上方按水源从左到右列出各色动作，点它可查看规则。每滴液体要依次完成对应动作。每件道具首次接触这一滴时可以完成一步，石墙不计。松手后绿线表示已完成的动作，勾表示可以进入同色瓶。拖动和旋转时只预览，松手后断开的瓶子清空，仍然接通的瓶子保留进度。多色关需要同一套布局让所有瓶子接满。

| 动作 | 判断方式 |
| --- | --- |
| 左、右 | 出口水平分速度向左或向右，至少 80 |
| 升、降 | 出口竖直分速度向上或向下，至少 65 |
| 冲 | 出口速度至少 360，可用喷射器或强反弹 |
| 缓 | 出口速度不超过 50，海绵能稳定减速 |
| 蓄 | 液滴在道具里短暂停留，可用导轨或海绵 |
| 折 | 左右换向，进出水平分速度绝对值均至少 65 |

速度单位为场景单位每秒。实际判定看液滴离开道具的速度或停留状态，不比较参考解的位置、角度与道具种类。导轨与海绵按预定出口速度判断。玩家仍可尝试自由摆放、利用墙面和多路共用道具。

| 关卡 | 主要变化 |
| --- | --- |
| 1–5 | 保留原关卡和操作 |
| 6–8 | 识别方向，从单步过渡到送出、减速两步，给两件备用道具 |
| 9–17 | 留一件备用，逐步加入抬升、蓄留、高速和折返，后两关三步接力 |
| 18–24 | 单色三至四步，第 19 关起库存与总步数相等 |
| 25–40 | 双路同时接通，共四至六步，争用不同的加速、转向与减速道具 |
| 41–50 | 三路交错，共六至八步，需分配四类道具 |

## 本机构建

在项目根目录执行。构建脚本面向 macOS，Android 工程也可用 Android Studio 直接打开 `android` 目录。素材都已生成，无需安装 Node 或执行美术脚本。

### Android

本机验证环境为 JDK 21、Gradle 8.14.3、Android Gradle Plugin 8.11.1、SDK 36、NDK 28.2.13676358 和 CMake 3.22.1。默认使用 `~/Library/Android/sdk`，也可通过 `ANDROID_HOME` 和 `JAVA_HOME` 指定。首次在新机器上构建需要 Gradle 下载依赖。

```sh
tools/android.sh
# 已有本机缓存时可以执行 tools/android.sh --offline
adb install -r dist/Dewcraft-Android.apk
```

### iPhone

使用 Xcode、Python 3 和 CMake。脚本优先使用 Android SDK 内的 CMake 3.22.1，也可用 PATH 中的同版本 CMake。本机 Xcode 27.3，最低部署目标 iOS 15。

```sh
tools/ios.sh
open build/iphoneos/Dewcraft.xcodeproj
```

在 Xcode 中选择 Dewcraft 目标，进入 Signing & Capabilities，勾选自动签名并选择自己的 Team。若标识符已被占用，修改 Bundle Identifier。连接 iPhone，选择手机作为运行目标，按 Run。真机打包脚本默认做无签名构建，Xcode 图形界面保留自动签名配置。重新运行 CMake 会重写生成的 Xcode 工程。

```sh
tools/ios.sh iphonesimulator
tools/试玩.command
```

模拟器构建对老版引擎静态库做单独的 arm64 适配，并为应用添加本地临时签名，以便系统校验启动页资源。原始真机库保持不变。旧库可能产生平台标记缺失的链接警告。两端构建和模拟器实测均已完成，未做实体手机测试或商店发布验证。

### 测试与资源

```sh
tools/test.sh
tools/build-all.sh --offline
python3 tools/source.py
```

- `Classes/Game.cpp` 管理 Cocos 场景、触控、编辑器、粒子、音频和本地进度。
- `Classes/Physics.cpp` 使用每秒 144 个固定时间步，处理独立液滴的加速度、反射、导轨输送、喷射、吸收与回收。采用粒子模型，液滴彼此不会合并或排斥。
- `Resources/levels.txt` 为固定关卡，包含水源、瓶口、墙、参考解和库存。每行一关。第 6 关起在库存后追加 `relay`，再按水源顺序写动作串。左右升降、冲缓折蓄分别编码为 `L R U D F S C T`。不带后缀的工坊存档继续使用原规则。参考解只用于提示、评分和验证。
- `tests/physics.cpp` 逐关验证参考解、道具库存、移除单件后的结果、空布局、错色液体和存档往返。50 关共 86 个容器，各回放 50 滴。新增关逐件测试转角 ±6° 内的每个整数、水平或垂直移动 ±5 个单位。
- `tools/levels.cpp` 读取定稿关卡，检查水源数、总步数、备用库存和局部替换情况。运行 `tools/test.sh` 后看 `build/difficulty.txt`。固定参考位置，将一件道具换成库存里的其他种类，或交换两种不同道具，按 15° 一档重新穷举换过的道具朝向。每种可行替换只计一次。这项检查不覆盖自由移动后的所有解法。另一项测试同时扰动所有道具的横纵坐标（各 ±4）和朝向（±3°），每关 120 次。
- `tools/art.cjs` 用 Node 和 sharp 将自绘矢量图形导出为游戏精灵与图标。`tools/audio.py` 用 Python 标准库合成点击、碰撞、入瓶和通关音效。`tools/ART.md` 记录内置 imagegen 生成背景的完整提示词。
- `tools/source.py` 打包游戏、引擎源码、移动端预编译依赖及许可文件。构建目录、密钥、个人签名、模拟器数据和本地用户配置均不打包。

## 第三方组件

引擎基于 [Cocos2d-x v4](https://github.com/cocos2d/cocos2d-x/tree/7a5282a301a13e467bdcc3466d3cd3883862aadf)，第三方依赖来自 [metal-support-22](https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/tree/14040dbbcc14c12e5783c43003d9e5890c82de26)。许可文件位于 `vendor/cocos2d/licenses`。本项目对新版 Apple SDK 的 iconv 类型、音频头文件和模拟器静态库路径做了兼容调整。

