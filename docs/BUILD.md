# 从源码构建时令

以下命令在 Windows x64 的 PowerShell 7 中运行，当前目录为仓库根目录。只想使用软件可以直接下载 [Windows 便携包](https://github.com/XVSHIFU/Shiling/releases/latest)。

## 准备工具

- Visual Studio 或 Build Tools，安装「使用 C++ 的桌面开发」和 Windows SDK。
- .NET Framework 4.8 和 WPF。脚本使用系统自带的 64 位 C# 编译器。
- Node.js 24 和 npm。脚本按 `package-lock.json` 安装依赖，不运行依赖安装脚本。
- LLVM，包含支持 wasm32 的 `clang++` 和 `wasm-ld`。
- FFmpeg，包含 `libvpx-vp9` 解码器，用于从原始素材生成带透明通道的动画。请确保以上命令可以从 PowerShell 找到。

### 准备角色素材

仓库不存放原版安装包。完整构建需要 [dsh-pet v0.4.14 的 Windows x64 压缩包](https://github.com/PC2005-cloud/dsh-pet/releases/download/v0.4.14/dsh-pet-win-x64.zip)。只提取其中的动画数据，无需运行上游程序。角色适用[单独的非商用许可](伙伴素材许可.txt)。

```powershell
New-Item -ItemType Directory -Force -Path dist | Out-Null
Invoke-WebRequest -Uri 'https://github.com/PC2005-cloud/dsh-pet/releases/download/v0.4.14/dsh-pet-win-x64.zip' -OutFile 'dist/dsh-pet-win-x64.zip'
Get-FileHash -Algorithm SHA256 -LiteralPath 'dist/dsh-pet-win-x64.zip'
```

预期 SHA-256 为 `87e3087142127cc234c3a30ce107b6ad8d13b5492184f8dce4808246e3e74da2`。构建脚本会校验首次输入，后续复用 `build/friend` 中的精灵图并核对摘要。

## 编译与打包

```powershell
# 开发版使用 0.0.0，产物位于 build/desktop/preview
pwsh -NoProfile -File scripts/build.ps1

# 正式版的单独输出目录是 build/desktop/stage
pwsh -NoProfile -File scripts/build.ps1 -Release
pwsh -NoProfile -File scripts/package.ps1
```

正式构建会运行绘图、桌面面板、日历、模型模拟接口和连接协议测试。面板截图位于 `build/review`。打包脚本检查文件清单、版本和扩展权限，重新解压并逐个文件比对 SHA-256，然后在 `dist` 写入 Windows 便携包和校验清单。同名发布包已存在时会停止，防止覆盖。

[在线小剧场](https://xvshifu.github.io/Shiling/)由 GitHub Pages 托管。打包时也会生成 `artifacts/时令-窗沿小剧场.html`。更新网站时，将它复制为 `codex/pages` 分支根目录的 `index.html`，保留同目录的 `.nojekyll`，再推送该分支。

可从下载目录核对发布文件。把校验清单与 Windows 压缩包放在同一个目录下，再运行以下命令。

```powershell
Get-Content -LiteralPath 'Shiling-v1.0.1-SHA256SUMS.txt' | ForEach-Object {
    $expected, $file = $_ -split '  ', 2
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $expected) {
        throw "文件校验失败 $file"
    }
    Write-Host "校验通过 $file"
}
```

## 单独验证

桌面用例在隔离的 Windows 桌面中运行，测试程序只向模拟窗口和自己的应用发出操作。测试期间请关闭时令的设置面板和快捷面板，以免它们与测试面板共用单实例锁。

```powershell
pwsh -NoProfile -File scripts/test-lab.ps1 -Bundle build/desktop/stage
pwsh -NoProfile -File scripts/test-menus.ps1
```

浏览器测试使用 Python、Playwright 的 Chromium 和 pywin32。测试站点由本地模拟页面提供，无需登录账号。首次授权用例在临时 Chromium 配置和单独的 Windows 桌面里运行，按中文权限提示核对按钮。本机通信测试使用临时的主机名和注册表项，结束后解除注册。

```powershell
python -m pip install playwright pywin32
python -m playwright install chromium
$extension = 'build/desktop/stage/网页扩展'
python tests/web.py $extension
python tests/web.py $extension --fixture-grants
python tests/web.py $extension --fixture-grants --fixture-link
python tests/permission.py $extension
python tests/buddy.py $extension
python tests/overlap.py $extension

# 生成单文件演示并录制五段场景
node scripts/showcase.mjs $extension
python tests/showcase.py --record
python tests/holidays.py
```

网页测试覆盖四种输入框结构、权限撤销、菜单遮挡、伙伴交互和共享牧场。模拟页面无法代表各网站所有登录状态或后续改版。模型测试通过本机临时接口完成，不使用真实 API Key。

## 代码位置

| 目录 | 用途 |
| --- | --- |
| `core`、`shared` | 共用绘图引擎、主题与桌面应用列表 |
| `desktop` | Windows 托盘、透明悬浮层、输入框定位和伙伴 |
| `panel` | WPF 设置面板、快捷面板、模型配置、对话与手记 |
| `web`、`link` | 浏览器扩展和本机通信程序 |
| `scripts`、`tests` | 资源生成、编译、测试和发布打包 |

开源时不要提交个人使用目录中的 `settings.ini`、`*.dpapi`、`牧场连接.json` 或已配置的浏览器目录。分享时请使用打包脚本生成的原始压缩包。
