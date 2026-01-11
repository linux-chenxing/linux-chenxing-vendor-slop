# sstar_mkdtboimage工具介绍

## 1. 概述

本文介绍了sstar_mkdtboimage.py工具的使用方法，使用该工具可以制作出Android标准的[dtbo镜像](https://source.android.com/docs/core/architecture/dto/partitions)。

阅读文本前，需要了解：

- 标准设备树源文件dts的写法。
- DTBO特性以及DTBO扩展语法。可以参考：[Android DTB overlay功能](http://sswiki.sigmastar.com.tw:8090/pages/viewpage.action?pageId=46371153)中有介绍，阅读本文前需要

## 2. 工具使用基础

### 2.1 如何使用

通过工具本身的帮助信息可以看到：

```shell
name@host:~$ ./sstar_mkdtboimage/sstar_mkdtboimage.py --help
usage: sstar_mkdtboimage.py [-h] -c CONFIG [-o OUT] [--no-preprocessing_dts]
                            [--trace]

SigmaStar build dtbo image tool

optional arguments:
  -h, --help            show this help message and exit
  -c CONFIG, --config CONFIG
                        specify config file
  -o OUT, --out OUT     specify output path
  --no-preprocessing_dts
                        disable preprocessing .dts
  --trace               print tracing information
```

以下是对参数的解释：

* -o/--out：指定dtbo.img的生成路径
* --trace：打印更多log
* -c/--config：由第一章已知Andoird格式的dtbo镜像支持包含多个dtbo文件，我们需要向sstar_mkdtboimage.py脚本传递一个json配置文件，告诉脚本dtbo.img要包含哪些dtbo。配置文件中可以填入：
    1. 填入dts的路径（文件后缀是.dts），工具会将其编译成dtbo然后打包进dtbo.img。
    2. 填入dtbo的路径（文件后缀是.dtbo），工具会将其直接打包进dtbo.img。
* --no-preprocessing_dts：默认地，脚本会调用cpp对.dts做C语言的预处理将dts中的宏定义做宏替换，但是在源码树外没法使用cpp禁用对dts预处理，需要启用该选项。

<font color=red>该工具是支持在源码树外和DOS系统中使用的，不论是在UNIX还是DOS运行，当工具在源码树外使用时要传递--no-preprocessing_dts并且.dts中不能使用宏定义。</font>

### 2.2 配置文件

以下举一个配置文件的参考例子demo.json：

```json
{
    "entries": {
        "dtbo_1": {
            "source":"demo/demo_1.dts"
        },
        "dtbo_2": {
            "source":"demo/demo_2.dtbo"
        },
        "dtbo_3": {
            "source":"demo/demo_3.dts"
        }
}
```

将该配置文件传递给工具，工具会完成如下动作：

1. 将demo/demo_1.dts编译成demo_1.dtbo
2. 将demo/demo_3.dts编译成demo_3.dtbo
3. 将demo_1.dtbo、demo_2.dtbo、demo_3.dtbo打包成dtbo.img

### 2.3. demo

工具目录下的demo目录中有一份参考配置可以用于测试生成dtbo.img，可以执行：

```shell
./sstar_mkdtboimg.sh -c ./demo/demo.json --no-preprocessing_dts
```

执行该命令应该要会在当前目录中得到dtbo.img。

## 3. 工具使用进阶

### 3.1 dtc工具介绍

dtc工具是编译dts和反编译dtb/dtbo二合一的工具，常见使用方法：

1. 编译普通dtb：dtc -I dts -I dtb -o \<dtb_path\>.dtb \<dts_path\>.dts
2. 编译用于overlay的dtb：dtc -@ -I dts -I dtb -o \<dtb_path\>.dtbo \<dts_path\>.dts
3. 反编译dtb/dtbo：dtc -I dtb -o dts -o \<dts_path\>.dts

**更多用法参见工具帮助信息。值得一提的是：dtb和dtbo其实在编译上就只差-@参数，我们会显式的在-o参数带上不同的后缀以示区别。**

### 3.2 mkdtimg[mkdtboimg.py]工具介绍

该工具用于制作/拆解dtbo.img，sstar_mkdtboimage.py其实就是利用该工具生成dtbo.img。

以下是使用该工具拆解出dtbo.img中*.dtb的方法：

- mkdtimg dump \<dtboimg_path\> -b \<filename\>

会在当前路径下得到\<filename\>.N，这些便是被拆解的dtbo.img中包含的dtb。

**更多用法参见工具帮助信息。**
