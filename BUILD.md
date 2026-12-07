# 从源码构建

普通使用下载 [Release 安装包](https://github.com/wuyaomin248-stack/PetTrainingAssistant/releases/latest)，无需编译。

## 环境

- Windows x64
- Python 3.11+
- MinGW-w64，`gcc` 已加入 PATH
- Python 包 `pefile`

## 命令

在本仓库根目录运行：

```powershell
python -m pip install pefile
python PetTrainingAssistant/build.py
```

输出目录：`PetTrainingAssistant/out/PetTrainingAssistant/`。当前源码为 `0.3.0+local.usability.1`，公开安装包仍为 0.2.3；新增筛选和排序需从源码构建。

构建后运行生产逻辑和实际 DLL 回调回归：

```powershell
python PetTrainingAssistant/tests/run.py
```

回归覆盖六维策略、紧凑界面、同种与属性筛选、推荐排序、旧配置兼容、偏好保存重载及提醒去重与 6 秒到期。结果与输入 SHA-256 保存在 `PetTrainingAssistant/out/tests/result.json`。`--dll` 可指定本机已安装的 DLL，再核对公开入口、启停和提醒回调；这些检查不代替真实捕获、音效与画面验收。

脚本以 `-Wall -Wextra -Werror` 编译，并校验 x64 PE、公开导出、导入、本地化和服务声明。采用固定链接基址和无时间戳链接；同工具链应与 Release 的 DLL 字节一致。

本仓库包含构建所需的公开 SDK 头文件，独立构建不需要游戏文件或本机配置。SDK 固定为 [Cabbird v1.2.0](https://github.com/CabbirdAP/Cabbird/tree/v1.2.0)。
