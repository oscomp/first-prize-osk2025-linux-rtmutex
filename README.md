# proj62-Linux 锁优先级传递

> * 赛题：`Linux 锁优先级传递`
> * 队名：`PriChain`
> * 成员：`钟家意 汪文琦 慕欣杭`
> * 学校：`华中科技大学`

## 项目描述

​		 本项目旨在为 Linux 内核设计并实现一种统一的锁优先级传递机制，主要解决实时系统中的优先级反转问题。通过对互斥锁(mutex）、读写互斥锁（rwmutex）和读写信号量（rwsem）三类常用内核同步原语进行扩展，实现递归优先级传递、死锁检测与链路追踪等功能，并提供与原生锁时延对比数据结果，提升系统在高优先级任务竞争资源时的实时性和可靠性。项目支持通过内核宏开关灵活控制，便于在不同场景下进行性能与功能的权衡。


## 实现内容

* 优先级传递：

  优先级传递互斥锁，优先级传递读写互斥锁，优先级传递读写信号量
* 死锁机制：

  死锁检测与日志追踪，支持链路追踪和调试分析
* 测试验证：

  提供配套的用户态测试程序（rb_mutex_user、rb_rwmutex_user、rb_rwsem_user）
* 宏开关实现：

  支持内核 Kconfig 配置，便于功能裁剪和定制化部署

* 提供与原生锁或原生信号量的时延测试结果比较，rb_mutex性能优化约**44.05％**, rb_rwmutex性能优化约**26.85％**，rb_rwsem性能优化约**25.29％**

| 预期功能编号 | 完成情况 |                         预期功能说明                         |
| :----------: | -------- | :----------------------------------------------------------: |
|      1       | 已完成   | 通过分析Linux内核互斥锁原理，设计了rb_mutex结构体，采用红黑树管理等待队列，实现了支持优先级继承的互斥锁。 |
|      2       | 已完成   | 在实现过程中发现简单优先级提升无法递归传递，最终采用递归遍历锁链的方式，确保优先级沿锁链正确继承，解决了优先级反转问题。 |
|      3       | 已完成   | 死锁检测初期只检测直接环，后通过递归遍历owner->waiting_on链，检测复杂死锁环路，并增加详细日志辅助调试。 |
|      4       | 已完成   | 读写锁初版存在写锁饥饿，后采用“第一个读者加写锁、最后一个读者释放写锁”策略，基于rb_mutex实现了公平的rb_rwmutex。 |
|      5       | 已完成   | 遇到模块间符号无法导出的问题，通过EXPORT_SYMBOL导出接口，并调整Makefile依赖，保证模块可独立编译和调用。 |
|      6       | 已完成   | 日志系统最初信息不足，后增加锁操作、优先级变化、死锁检测等详细日志，便于定位和复现问题。 |
|      7       | 已完成   | 测试用例初期覆盖不全，后补充了优先级继承、死锁检测、递归锁等极端场景，确保功能健壮性。 |
|      8       | 已完成   | Makefile最初未处理模块依赖，后细化编译规则，实现rb_mutex、rb_rwmutex及测试模块的自动化编译和依赖管理。 |
|      9       | 已完成   | 性能测试发现锁竞争时延较高，通过减少内存分配、优化临界区，显著提升了锁的性能和稳定性。 |
|      10      | 已完成   | 文档初稿仅有接口说明，后补充了设计原理、优先级继承机制、死锁检测流程和典型日志示例，便于他人理解和复用。 |
|      11      | 已完成   | 测试结果分析发现部分场景下优先级继承链过长，提出了优化建议，并总结了死锁检测的适用边界。 |
|      12      | 已完成   | 将开发流程、遇到的问题及解决方案整理到Github后续也整理到了Gitlab，便于团队交流和后续开源发布。 |


## 仓库文件树说明
```
├── README.md
├── drivers                                      # 驱动代码
│   ├── Kconfig
│   ├── Makefile
│   └── PriChain_codes
│       ├── Makefile
│       ├── rb_mutex
│       │   ├── Kconfig
│       │   ├── Makefile
│       │   └── rb_mutex.c
│       ├── rb_rwmutex
│       │   ├── Kconfig
│       │   ├── Makefile
│       │   └── rb_rwmutex.c
│       └── rb_rwsem
│           ├── Kconfig
│           ├── Makefile
│           └── rb_rwsem.c
├── envr                                         # 测试环境配置
│   
├── img                                          # 图片文件辅助文档阅读
│   
├── include
│   └── linux
│       ├── rb_mutex.h
│       ├── rb_rwmutex.h
│       └── rb_rwsem.h
├── log                                          # 日志文件
│   
├── proj62-Linux 锁优先级传递.md                  # 项目文档
└── tests                                        # 测试程序
    ├── mutex
    │   ├── Makefile
    │   └── mutex_test.c
    ├── rb_mutex
    │   ├── Makefile
    │   └── rb_mutex_test.c
    ├── rb_rwmutex
    │   ├── Makefile
    │   └── rb_rwmutex_test.c
    ├── rb_rwsem
    │   ├── Makefile
    │   └── rb_rwsem_test.c
    ├── rtmutex
    │   ├── Makefile
    │   └── rtmutex_test.c
    ├── rwlock
    │   ├── Makefile
    │   └── rwlock_test.c
    └── rwsem
        ├── Makefile
        └── rwsem_test.c
```

## 核心文件说明

### 文档内容
* [!文档!](proj62-Linux%20锁优先级传递.md)
* [!幻灯片！](./proj62-Linux%20锁优先级传递.pptx)

### 代码内容
* [!rb_mutex!](./drivers/PriChain_codes/rb_mutex/rb_mutex.c)
* [!rb_rwmutex!](./drivers/PriChain_codes/rb_rwmutex/rb_rwmutex.c)
* [!rb_rwsem!](./drivers/PriChain_codes/rb_rwsem/rb_rwsem.c)
* [!mutex_test!](./tests/mutex/mutex_test.c)
* [!rb_mutex_test!](./tests/rb_mutex/rb_mutex_test.c)
* [!rwlock_test!](./tests/rwlock/rwlock_test.c)
* [!rb_rwmutex_test!](./tests/rb_rwmutex/rb_rwmutex_test.c)
* [!rwsem_test!](./tests/rwsem/rwsem_test.c)
* [!rb_rwsem_test!](./tests/rb_rwsem/rb_rwsem_test.c)

## 仓库
同步更新GitHub协作库
[!点击此处跳转仓库!](https://github.com/miwumiwumilumilelu/PriChain)

## 演示视频
[!点击此处跳转视频1（精简版）!](https://pan.baidu.com/s/1ZIzziGzX2nPsHAJfGUcOSA?pwd=0531)
- 百度网盘提取码: 0531

[!点击此处跳转视频2（讲解版）!](https://pan.baidu.com/s/12Rqxtuzu2J_XnAWs8-Yy_A?pwd=tv25)
- 百度网盘提取码: tv25

## 其他说明
> 补丁发送到社区主线(可选)

项目还有待继续开发进行代码优化，所以暂未上传社区

**增量开发说明**：未发现往届开源作品，故未在他人作品基础上进行增量开发
