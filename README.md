<p align="center">
  <img src="docs/images/mark.png" width="84" height="84" alt="时令图标，朝日、雪峰与溪流">
</p>
<h1 align="center">时令 · Shiling</h1>
<p align="center">给 AI 对话框添一道随四季变化的窗沿。</p>
<p align="center">
  <a href="https://github.com/XVSHIFU/Shiling/releases/download/v1.0.1/Shiling-v1.0.1-Windows-x64.zip"><strong>下载 Windows 版</strong></a>　·　
  <a href="https://xvshifu.github.io/Shiling/">在线体验</a>　·　
  <a href="docs/使用说明.txt">使用说明</a>　·　
  <a href="https://github.com/XVSHIFU/Shiling/releases">版本记录</a>
</p>

[![时令的五段实录，山雀抖雪、檐下听雨、猫爪接萤、玉兔捞月和窗沿牧场](docs/images/seasons.gif)](https://xvshifu.github.io/Shiling/)

山雀在雪上留下脚印，黑猫偶尔伸爪去够一粒萤火。你可以让窗沿跟着节气变，也可以让它一直停在喜欢的那一天。

山水是预览时的衬景。打开聊天窗口后，只有输入框边缘的细节和你选中的小伙伴会留下。**季节动效、牧场和日常陪伴都可以离线使用，无需 API Key。**

## 先试试看

- **只想看效果**　打开[在线小剧场](https://xvshifu.github.io/Shiling/)，点「演一段」。可以试写、切换昼夜、调节输入框宽度，也可以把牧场时间拨到一天以后。体验页不会发送或保存试写内容，也不会改变正式存档。
- **在桌面上用**　将 [Windows 压缩包](https://github.com/XVSHIFU/Shiling/releases/download/v1.0.1/Shiling-v1.0.1-Windows-x64.zip) 完整解压到可写目录，双击 `时令.exe`。适用于 Windows 10 / 11 x64，设置面板需要 .NET Framework 4.8。保留 `runtime` 和 `网页扩展` 两个文件夹，桌面小鲸也会使用扩展目录中的动画。
- **在网页上用**　扩展已包含在同一个压缩包里。在「应用 → 网页」复制扩展路径，打开 `chrome://extensions` 或 `edge://extensions`，开启开发者模式，选择「加载已解压的扩展程序」，选中 `网页扩展` 文件夹。点工具栏的时令图标，按需授权站点，刷新聊天页。

## 从托盘就能切换

单击或右击 Windows 通知区域的时令图标。上方切换主题，下方可以关掉边角和动物，打开对话、手记或喂小兔。关闭主面板后托盘还在，点快捷面板右下角的电源图标即可退出。按住 Shift 右击可使用系统菜单。

| 桌面快捷面板 | 浏览器扩展 |
| :---: | :---: |
| <img src="docs/images/tray.png" width="340" alt="托盘快捷面板，主题、常用开关、小鲸与牧场"> | <img src="docs/images/extension.png" width="292" alt="扩展按网站选择主题和授权"> |

### 四季、节气与节日

共 41 个主题，包含落樱、流萤、丹枫、初雪、浅海，以及二十四节气和 12 个节日。沿节气轴拖动可以预览，松手固定，点「跟随节气」恢复自动切换。长时间输入时动作会放缓，想安静一点也可以设为静态。

| 初雪 · 山雀抖雪 | 流萤 · 猫爪接萤 |
| :---: | :---: |
| [![浅色模式，初雪和预览输入框](docs/images/winter.png)](docs/images/winter.png) | [![深色模式，黑猫趴在输入框右侧](docs/images/summer.png)](docs/images/summer.png) |

### 窗沿牧场与小鲸

半小时发芽，6 小时长叶，24 小时成熟或开花。关掉软件后，作物按经过的时间继续生长。换主题不会清空菜地，重新播种才会替换作物。

小鲸可以跟随输入框，也可以停在桌面。右击它可以选动作、更改大小和气泡字号。想记点什么，在「桌面伙伴」里可以写笔记、添加待办和设置每日提醒。

按住小鲸慢慢拖，停一下再松手就能轻放。快速甩出去，它会在屏幕工作区或网页可见范围内碰边弹回，最后停在落点。飞到一半也能伸手接住。想让它回到窗沿，桌面上右击选「停留位置 → 跟随输入框」，网页里右击选「回到输入框」。

| 窗沿牧场 | 桌面伙伴 |
| :---: | :---: |
| [![向日葵、风车和小兔](docs/images/pasture.png)](docs/images/pasture.png) | [![小鲸的大小、气泡字号和停留位置](docs/images/companion.png)](docs/images/companion.png) |

## 哪些地方可以用

| 场景 | 使用方式 |
| --- | --- |
| Codex、DeepSeek Harness、ZCode、千问办公、豆包工作 | 在「应用 → 桌面」开启。未能识别输入框时可手动框选。 |
| WorkBuddy、Antigravity、Claude 桌面版、Pi Desktop | 提供应用入口。WorkBuddy 建议手动框选，Antigravity 默认关闭。客户端版本和布局会影响定位。 |
| 其他桌面应用 | 可以按程序文件名添加最多 8 个应用，再分别框选。切换布局后可能需要重新选取。 |
| ChatGPT、Gemini、Claude、DeepSeek 网页 | 在 Chrome 或 Edge 扩展里按站点开启，支持单独指定主题。 |

桌面动效使用透明悬浮层，绘制区域不接管输入。遇到能识别边界的菜单或弹窗时会避让。部分自绘弹窗没有提供边界，可能出现遮挡，可以从托盘临时暂停。

![DeepSeek 网页截图，输入框上沿落了一层薄雪，小鲸站在右侧](docs/images/web.png)

上图是时令在 DeepSeek 网页上的效果。网页小鲸可以独立活动。若要共享牧场或从网页打开桌面对话，在扩展「窗沿」里复制 ID，在桌面「窗沿牧场」允许该 ID，再回到扩展点「连接」。只授权自己安装的时令扩展。

## 数据与隐私

- 普通装饰按窗口和控件的位置绘制，不需要读取或上传你的 AI 对话。扩展按网站请求权限，默认不连接桌面程序。
- 设置、作物、待办和提醒保存在程序目录的 `settings.ini`。模型配置和笔记由当前 Windows 账户加密保存。不要分享自己使用过的程序目录。
- **小鲸对话可选。** 在「桌面伙伴 → 模型」填写兼容 Chat Completions 的接口、模型名和 API Key。发送消息会把消息、角色说明和选定的历史轮数交给该服务商，可能产生费用。主动说话默认使用本地短句，可另行开启模型调用。浏览器扩展拿不到 API Key。
- 移动或删除时令前，请先断开已配对的扩展。详细安装、升级、备份与卸载步骤见[使用说明](docs/使用说明.txt)。

## 开发与许可

[从源码构建和测试](docs/BUILD.md) · [反馈问题](https://github.com/XVSHIFU/Shiling/issues)

时令原创代码采用 [MIT 许可](LICENSE)。节气与农历日期使用 [lunar-javascript](https://github.com/6tail/lunar-javascript) 生成，网页构建使用 [Binaryen](https://github.com/WebAssembly/binaryen) 和 [TypeScript](https://github.com/microsoft/TypeScript)。

**小鲸角色及动画另有许可。** 角色「大肥鱼」是社区二创，非 DeepSeek 官方形象。原型「溟月」来自 [@上善无形](https://space.bilibili.com/4456176)，女仆鲸鱼娘设计来自 [@ZipZipPipe](https://space.bilibili.com/4168597)，动画来自 [PC2005-cloud / dsh-pet v0.4.14](https://github.com/PC2005-cloud/dsh-pet/tree/v0.4.14#许可)。时令将原动画抽帧、缩放、裁边并压缩为精灵图。角色、相关截图中的形象及动画改编遵循 [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/deed.zh-hans)，限非商业使用。详见[素材署名与改动说明](docs/伙伴素材许可.txt)和[上游代码许可](docs/dsh-pet-LICENSE.txt)。

## 致谢

感谢 [LINUX DO](https://linux.do/) 社区的交流与反馈。

> LINUX DO 是一个真诚、友善、团结、专业的技术社区。 *Where possible begins.*
