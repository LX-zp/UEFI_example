# UEFI_example
这个工程目录主要用于记录UEFI开发的代码，目前上传的都是option rom相关代码--26261220

**OpromSnake工程**是参考罗冰老师的代码，把贪吃蛇游戏代码移植到option rom上面，运行的option rom板卡参考我的CSDN博客。  

**BigOprom_Mario工程**是把超级马里奥游戏代码移植到option rom上面，主要难点是编译生成的efi镜像体积有400KB，实现的方案是二次加载，第一段主程序rom实现uefi自动加载功能，第二段程序为超级马里奥游戏的efi镜像，按照这种加载模式，第二段镜像可以随意设置非常灵活。超级马里奥代码是参考https://github.com/MikeWuPing/UEFI_SuperMario/tree/main工程。

**CH366PGM目录**是WCH官方提供的CH366芯片烧写rom的工具，通过AI大模型分析，CH364PGM.COM这个工具存在限制，可以烧写官方手册上提供的SST25VF010A芯片（128KB），无法实现烧写更大体积的程序。于是利用AI工具在原有的基础上进行修改，实现支持烧写SST25VF080B芯片（1MB），可以支持烧录更大的efi镜像或者rom，具体分析过程已生成md文档，可以通过AI工具进行读取分析理解。

![Uploading 62daf0b6f78c653ee1d7886beee3dcac.jpg…]()
