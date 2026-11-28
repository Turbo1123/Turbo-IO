# 雷鸟 AI iOS 1.0.30（构建 523）

[下载原厂解密 IPA](https://github.com/Turbo1123/Turbo-IO/releases/download/strix-10715-crown2/RayNeo_AI_1.0.30_523_decrypted_unsigned_original.ipa) · [SHA256SUMS](SHA256SUMS) · [签名与文件审计](audit.json)

`com.rayneo.venus.pub`，iPhoneOS arm64，439,520,445 字节。来自原厂 iOS 1.0.30 的已解密版本，保持原厂功能。用于兼容性研究和本地构建输入，安装需用户自行处理签名。配套固件说明见 [Strix OS 1.0.7.15](../../../firmware-research/strix-1.0.7.15/README.md)。

```text
20c562b1513e1b098c1c73aedbeb62c16b869f25eaa090836b5fa2870f69f547  RayNeo_AI_1.0.30_523_decrypted_unsigned_original.ipa
```

逐个核对 105 个 Mach-O，移除了全部代码签名，并清理签名目录、描述文件、商店票据等元数据。审计用本地个人签名参考做了额外比对，匹配结果为零。包内没有 Turbo IO 插件、维护者 Apple 开发者签名、个人配置、账号数据或个人视频。

解密、去签名和重新归档后的 IPA 与 App Store 加密包字节不同。[清理脚本](sanitize.py)只接受此版本的已解密输入。原厂程序及相关素材权利归各自权利人，仓库的原创代码许可不适用于此 IPA。
