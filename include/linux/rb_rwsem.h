#ifndef RB_RWSEM_H
#define RB_RWSEM_H

#include <linux/atomic.h>
#include "rb_mutex.h"

/**
 * 资源限制型实时读写信号量
 * 特性：
 * 1. 定量资源池管理（count限制）
 * 2. 分层优先级继承（资源耗尽时触发）
 * 3. 动态配额调节（sysfs接口）
 */
struct rb_rwsem {
    atomic_t count;           // 当前可用资源数
    atomic_t max_count;       // 最大资源配额（动态可调）
    struct rb_mutex lock;     // 保护内部状态
    struct rb_mutex inherit_lock; // 继承链控制锁
    struct rb_root wait_tree; // 等待者红黑树（按优先级排序）
};

// 初始化函数
void rb_rwsem_init(struct rb_rwsem *sem, int init_count);

// 读操作接口
void rb_rwsem_down_read(struct rb_rwsem *sem);
void rb_rwsem_up_read(struct rb_rwsem *sem);

// 写操作接口
void rb_rwsem_down_write(struct rb_rwsem *sem);
void rb_rwsem_up_write(struct rb_rwsem *sem);

// 配额管理接口
void rb_rwsem_set_max(struct rb_rwsem *sem, int new_max);

#endif // RB_RWSEM_H
