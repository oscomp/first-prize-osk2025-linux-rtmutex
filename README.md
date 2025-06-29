# proj62-Linux 锁优先级传递

* 赛题：`Linux 锁优先级传递`
* 队名：`PriChain`
* 成员：`钟家意 汪文琦 慕欣杭`
* 学校：`华中科技大学`

# 项目文件说明
```
├── README.md
├── drivers
│   ├── rb_mutex
│   │   ├── Kconfig
│   │   ├── Makefile
│   │   └── rb_mutex.c
│   ├── rb_rwmutex
│   │   ├── Kconfig
│   │   ├── Makefile
│   │   └── rb_rwmutex.c
│   └── rb_rwsem
│       ├── Kconfig
│       ├── Makefile
│       └── rb_rwsem.c
├── envr                        // 环境配置相关文件
│   
├── img                         // 图片文件,用于文档展示
│   
├── include
│   └── linux
│       ├── rb_mutex.h
│       ├── rb_rwmutex.h
│       └── rb_rwsem.h
├── log                         // 日志文件 5.18-6.30
|
├── proj62-Linux 锁优先级传递.md
└── test
    ├── rb_mutex_user
    │   ├── Makefile
    │   └── rb_mutex_user.c
    ├── rb_rwmutex_user
    │   ├── Makefile
    │   └── rb_rwmutex_user.c
    └── rb_rwsem_user
        ├── Makefile
        └── rb_rwsem_user.c
```

# 相关文件
[文档](proj62-Linux%20锁优先级传递.md)