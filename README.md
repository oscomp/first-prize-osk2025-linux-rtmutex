# proj62-Linux 锁优先级传递

> * 赛题：`Linux 锁优先级传递`
> * 队名：`PriChain`
> * 成员：`钟家意 汪文琦 慕欣杭`
> * 学校：`华中科技大学`

## 项目目的

​		本项目旨在为 Linux 内核设计并实现一种统一的锁优先级传递机制，主要解决实时系统中的优先级反转问题。通过对互斥锁(mutex）、读写互斥锁（rwmutex）和读写信号量（rwsem）三类常用内核同步原语进行扩展，实现递归优先级传递、死锁检测与链路追踪等功能，并提供与原生锁时延对比数据结果，提升系统在高优先级任务竞争资源时的实时性和可靠性。项目支持通过内核宏开关灵活控制，便于在不同场景下进行性能与功能的权衡。

​	

## 实现内容

* 优先级传递：

  优先级传递互斥锁，优先级传递读写互斥锁，优先级传递读写信号量
* 死锁机制：

  死锁检测与日志追踪，支持链路追踪和调试分析
* 测试验证：

  提供配套的用户态测试程序（rb_mutex_user、rb_rwmutex_user、rb_rwsem_user）
* 宏开关实现：

  支持内核 Kconfig 配置，便于功能裁剪和定制化部署
* 结果概述：
  * rb_mutex较原生锁时延降低了约 44.05%
  * rb_rwmutex较原生锁时延降低了
  * rb_rwsem较原生信号量时延降低了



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

