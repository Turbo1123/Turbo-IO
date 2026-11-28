# Strix OS 1.0.7.15 · T10715-CROWN2

2026-11-28 实验预发布，配套 iOS 宿主为雷鸟 AI **1.0.30（构建 523）**。本次迁移原厂新底座并修复自定义菜单的表冠滚动。[发布页与 SHA-256](https://github.com/Turbo1123/Turbo-IO/releases/tag/strix-10715-crown2)

## 改动

- **表冠滚动。** 沿用新版原厂的滚动步长和方向处理，轻拨时移动到相邻项，单个大幅输入事件最多移动一格。两排、三排布局均通过跨行、跨页、换向和停手的离线回放。
- **菜单和仪表盘。** 迁移自定义菜单及 `widgets_v2` 卡片接入。原厂看板继续走原厂路径，日用配套 App 恢复新闻、表盘保存。导航由新版原厂高德导航提供。
- **视频和诊断。** 新底座重新适配全屏视频收包。1.0.30 配套测试 App 的 TVP1 页面已在真机显示视频。固件保留抬头唤醒相关诊断，偶发失效的根因及长期稳定性仍待验证；本次也未确认 TBV3 独立测速工具的新版真机兼容性。
- **固件范围。** 88 个 ARM 编译单元、167 个已核对的外部绑定、27 处精确 AP 改动。完整 OTA 共 **20 个文件**（19 个载荷及清单），相对同版本原厂包有 **18 个载荷逐字节相同**。AP 大小为 **9,397,832 字节**，低于项目上限 9,600,000 字节。

## 下载和校验

| 文件 | SHA-256 |
| --- | --- |
| [T10715-CROWN2-1.0.7.15-lab.zip](https://github.com/Turbo1123/Turbo-IO/releases/download/strix-10715-crown2/T10715-CROWN2-1.0.7.15-lab.zip) | `30b3d061a165f9c5c2179c01638cc89e003c05b177fcc5b27d8ae9afad1a6684` |
| [Strix-OS-1.0.7.15-original.zip](https://github.com/Turbo1123/Turbo-IO/releases/download/strix-10715-crown2/Strix-OS-1.0.7.15-original.zip) | `6f5ca527bafa43d0322bc32fe9263c1c0374dec0c974fb2a153146a134c6dab0` |
| [RayNeo_AI_1.0.30_523_decrypted_unsigned_original.ipa](https://github.com/Turbo1123/Turbo-IO/releases/download/strix-10715-crown2/RayNeo_AI_1.0.30_523_decrypted_unsigned_original.ipa) | `20c562b1513e1b098c1c73aedbeb62c16b869f25eaa090836b5fa2870f69f547` |

下载全部三个包与 [SHA256SUMS](https://github.com/Turbo1123/Turbo-IO/releases/download/strix-10715-crown2/SHA256SUMS) 后，可在同一目录执行 `shasum -a 256 -c SHA256SUMS`。原厂 IPA 是研究输入，需结合对应版本的本地构建流程自行签名。[IPA 版本与去签名审计](../../official-apps/ios/1.0.30/README.md)

## 已验收范围

- **全屏视频及日常配置。** iPhone 17 Pro Max 上，用户确认原厂看板保存成功，以及配套测试版 TVP1 能在镜片显示视频。
- **CROWN2 自定义 OTA。** 已回读手机实际解压的全部 20 个文件，均与候选内容匹配，随后确认开始传输。用户反馈完成。重连后的版本日志与表冠手感没有独立复核。
- **离线构建。** 从发布目录和原厂 ZIP 重建，输出归档与 Release 自定义包逐字节相同。[离线验证结果](verification.json)

## 已有匹配插件时怎样刷写

1. 确认设备为适用这份 OTA 的雷鸟 iO，手机为官方宿主 1.0.30（523）且已自行构建、签名并安装支持 **T10715-CROWN2** 的配套插件。Release 提供的是原厂去签名 IPA 和眼镜端源码。已有历史集成版的用户也需核对候选与宿主。
2. 眼镜回首页，结束导航、音乐、录音、智记等任务，保持蓝牙连接和供电，电量至少 50%。在「TurboIO → 设置 → 诊断与实验固件」确认版本与内置候选校验结果。
3. 开启「15 分钟只下载验收」，回官方固件页检查并下载，到「软件就绪」后核对官方解包结果。由于两份 ZIP 对外版本号相同，确认全部 **20 个文件**匹配 CROWN2。若实际解包为别的候选，先在插件取消并重新核对。
4. 在 CROWN2 对应诊断页按提示授权一次，再回官方页点「开始安装」。以当前授权页的有效期为准。传输和写入期间保持连接，等待眼镜自然回首页并重连，按插件提示完成升级结果确认和释放，再测试官方业务。
5. 菜单分别试慢慢轻拨一格、连续拨动、换向和停手，再试两排与三排的跨行、跨页。测试官方导航、看板及自定义卡片是否仍可使用。记录出现问题的页面及操作，避免因同版本反复刷写。

日常使用优先保留原厂固件，对排错和恢复不熟悉的用户请使用官方更新。[原厂归档与恢复](stock/README.md) · [刷写风险](../../README.md#使用前必读)

## 从源码重建

本目录含编译单元、链接脚本、版本补丁和动画资源。需要 Python 3 和可生成 Cortex-M33 Thumb 代码的 LLVM，包括 `clang`、`ld.lld`、`llvm-nm` 与 `llvm-objcopy`。本次验证使用 macOS 上 LLVM 15.0.4。工具链或压缩实现变化时以 SHA-256 核对。

从本目录运行，输出目录须为新路径。

```sh
python3 build.py --stock stock/Strix-OS-1.0.7.15-original.zip --llvm-bin /path/to/llvm/bin --out /tmp/turbo-crown2
python3 build.py --stock stock/Strix-OS-1.0.7.15-original.zip --audit /tmp/turbo-crown2/T10715-CROWN2-1.0.7.15-lab.zip
```

原创扩展沿用[仓库许可](../../LICENSE)。原厂固件、原厂 App 和第三方组件权利归各自权利人。
