# 蓝色星原 · 奇波培养助手

选一只要培养的奇波，自动比较六维潜能；新获得同种、更高潜能的奇波时，**横幅 + 提示音提醒**，直接告诉你哪项能提升。

**0.2.2 · Windows x64 · Cabbird 1.2.0**

仅在 **WeGame 客户端**有加载记录，其他客户端需自行适配；新版横幅和声音的游戏内效果仍待实测。

**[下载安装包](https://github.com/wuyaomin248-stack/PetTrainingAssistant/releases/download/v0.2.2/PetTrainingAssistant-0.2.2.zip)** · **[傻瓜教程](docs/QUICKSTART.zh-CN.md)** · [全部版本](https://github.com/wuyaomin248-stack/PetTrainingAssistant/releases)

## 照着做

1. **退出游戏**，解压安装包，把整个 `PetTrainingAssistant` 文件夹放到 `Cabbird/plugins/`。
2. 用 Cabbird 启动游戏，进入大世界，按 **Insert → 插件 → 已安装 → 奇波培养助手**，启用并打开窗口。
3. 点 **“选择奇波”**，搜名字，点 **“选它培养”**；无需查宠物 ID。
4. 勾选 **“更好陪练提醒”** 和 **“提示音”**，点 **“测试提醒”** 看示例，再点 **“关闭测试”**。
5. 正常去抓奇波。新同种奇波任意一维潜能更高时，显示名字和差值，例如 **攻击：4 → 5（+1）**。
6. 看完点 **“全部已查看”**，提醒就会收起。

普通使用下载上面的安装包；`Source code` 是源码。装好后应直接有 `Cabbird/plugins/PetTrainingAssistant/plugin.dll`。

## 看懂面板

| 位置 | 看什么 / 怎么用 |
| --- | --- |
| 选择奇波 | 名称、等级、六维预览，点按钮选培养对象 |
| 培养总览 | 当前六维、背包中陪练能达到的上限 |
| 可用陪练 | 哪只可以用、哪几项能提高，优先列出提升项多的 |
| 测试提醒 | 预览横幅和提示音，明确标为测试 |
| 查看提醒 | 新陪练记录，显示最近 16 条；看完点“全部已查看” |

只比较**同种奇波的六维潜能等级**，不比角色等级、战力或六维总和。锁定、禁止放生、试用奇波不作为可用陪练。

已有陪练在列表里查看；首次启用或换培养对象时，不把旧背包当成新捕获。插件负责比较和提醒，**捕获、锻炼由你在游戏里操作**。

## 0.2.2 更新

- 新增屏幕上方醒目横幅，助手窗口隐藏或折叠后仍显示
- 每批新陪练响一次，可单独关闭声音
- “全部已查看”同时收起横幅和通知
- 保留紧凑窗口、原培养对象和设置

## 源码与验证

[构建方法](BUILD.md) · [文件校验值](https://github.com/wuyaomin248-stack/PetTrainingAssistant/releases/download/v0.2.2/SHA256SUMS.txt)

严格编译、六维比较、排序、去重、提醒和公开 DLL 回调测试已通过，已有 WeGame 热加载记录；**真实新捕获后的横幅、实际听感及展开布局仍待游戏内确认**。

本项目为非官方 Mod，采用 [AGPL-3.0-only](LICENSE)；公开 SDK 来自 [Cabbird v1.2.0](https://github.com/CabbirdAP/Cabbird/tree/v1.2.0)，见 [来源说明](NOTICE.md)。不附游戏文件、账号数据或个人配置。
