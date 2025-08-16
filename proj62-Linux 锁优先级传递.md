![14.彩色中英文左右](./img/14.彩色中英文左右.jpg)


# proj62-Linux 锁优先级传递

* 赛题：`Linux 锁优先级传递`
* 队名：`PriChain`
* 成员：`钟家意 汪文琦 慕欣杭`
* 学校：`华中科技大学`

## 1. 目录

[TOC]

## 2. 目标描述与完成情况

### 2.1 目标描述

- 实现rwlock、rwsem、mutex的优先级继承支持
- 通过内核宏开关优先级继承相关特性
- 提供与原生锁的时延对比结果

**具体内容**包括：

- 1. 设计并实现支持优先级继承的内核互斥锁
- 2. 基于互斥锁，实现读写锁，继承该互斥锁的优先级继承特性
- 3. 基于互斥锁，实现支持优先级继承的读写信号量
- 4. 实现死锁检测与递归加锁防护功能，检测到死锁或递归加锁时返回错误码并输出详细日志
- 5. 实现解锁保护，非锁持有者无法解锁
- 6. 内部自定义异常码，留出调试接口
- 7. 实现基于宏的配置菜单选项，支持性能对比和按需部署
- 8. 实现完备的测试用例集，验证功能完备性。

基于以上内容，对项目目标进行拆分，我们需要在项目中完成以下功能：

| 目标编号 |                           目标内容                           |
| :------: | :----------------------------------------------------------: |
|    1     | 设计并实现支持优先级继承的内核互斥锁（rb_mutex） |
|    2     | 在rb_mutex中实现基于递归的多级优先级继承机制 |
|    3     |    实现基于rb_mutex的死锁检测功能，支持递归检测和详细日志输出    |
|    4     |  设计并实现基于rb_mutex的读写锁（rb_rwmutex），支持多读单写  |
|    5     | 完善rb_mutex和rb_rwmutex的内核模块导出接口 |
|    6     | 丰富调试信息输出内容，记录锁操作、优先级继承、死锁检测等关键事件节点 |
|    7     | 设计并实现互斥锁和读写锁的单元测试用例，覆盖优先级继承和死锁场景 |
|    8     | 实现rb_mutex、rb_rwmutex及测试模块的自动化编译与依赖管理 |
|    9     | 优化锁的性能，减少锁竞争和内存分配开销，提升内核模块稳定性  |
|    10    | 撰写项目技术文档，详细说明锁机制设计、优先级继承、死锁检测等实现原理 |
|    11   | 梳理开发流程与经验，整理到Github仓库，便于开源发布和团队协作 |

### 2.2 完成情况（初赛）（*标注至小节编号，反映在内容中，不单列表格）*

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



## 3. 背景调研

​	优先级翻转是指**高优先级任务因等待低优先级任务占用的共享资源而被阻塞**，同时**中等优先级任务抢占低优先级任务**，导致高优先级任务无法及时执行的现象

<div style="text-align:center">
  <img src="./img/优先级翻转.png" alt="图示" width="1000">
  <br>
  <em>图 3.1 优先级翻转</em>
</div>


​	&emsp;&emsp;优先级翻转在嵌入式系统、实时操作系统（RTOS）或企业级服务器等多任务环境中，任务（线程/进程）通常被赋予不同的优先级，以确保关键任务能够优先获得 CPU 资源。例如，汽车 ECU、工业控制、航空航天等场景中，某些任务（如安全控制、紧急响应）必须以最高优先级及时执行
​	&emsp;&emsp;然而，在实际系统运行中，任务之间往往需要通过互斥锁（mutex）等同步机制来保护共享资源。此时，如果高优先级任务需要访问被低优先级任务占用的资源，就可能发生优先级翻转现象

- 低优先级任务先获得资源并占用锁；

- 高优先级任务到来，因资源被占用而被阻塞，无法执行；

- 中优先级任务此时可以抢占 CPU，导致低优先级任务迟迟无法运行、释放资源；

- 结果是高优先级任务被“反转”成最低优先级，严重影响系统实时性和响应能力。

<div style="text-align:center">
  <img src="./img/翻转示意图.png" alt="图示" width="800">
  <br>
  <em>图 3.2 优先级翻转示意图</em>
</div>


**图3.2图例说明:**

1. **t3 先运行并占用资源**

   低优先级任务 t3 先获得了某个关键资源（比如一个互斥锁），开始执行

2. **t2 抢占 t3，t3 被阻塞**

   中优先级任务 t2 到来，抢占了 CPU，t3 被挂起，但 t3 还没有释放资源

3. **t1 抢占 t2，开始执行**

   高优先级任务 t1 到来，抢占 t2，开始执行

4. **t1 需要 t3 占用的资源，被阻塞**

   t1 运行过程中需要访问 t3 占用的资源（比如同一个互斥锁），但资源被 t3 占用，t1 被阻塞，等待资源释放

5. **t2 继续执行，t1 无法运行**

   由于 t1 被阻塞，调度器让 t2 继续执行。此时，t3（低优先级）无法获得 CPU，无法释放资源，t1（高优先级）也无法继续执行

6. **只有 t2 执行完，t3 才能运行，t1 才能继续**
   只有等到 t2 执行完毕，t3 才能获得 CPU，释放资源，t1 才能继续执行。

**现有解决方案：**

- 1. **优先级继承协议（Priority Inheritance Protocol, PIP）**

   &emsp;&emsp;当高优先级任务（如 t1）被低优先级任务（如 t3）占用的锁阻塞时，t3 临时“继承”t1 的高优先级，直到它释放锁为止。这样可以防止中优先级任务（如 t2）抢占 t3，确保 t3 能尽快运行并释放资源，从而让 t1 尽快获得锁继续执行
**存在的问题**
  - 调度链传递延迟：
    如果存在锁链（A 等待 B，B 等待 C），需要逐层递归传播优先级。
  - 任务优先级恢复开销：
    必须检查是否有其他锁还需要继承，动态计算 effective priority。
  - 频繁优先级变动可能影响调度确定性：
    特别在多级锁继承时，导致调度日志（trace）更难预测。

- 2. **优先级天花板协议（Priority Ceiling Protocol, PCP）**

   &emsp;&emsp;为每个资源分配一个“优先级天花板”，等于所有可能访问该资源的任务中的最高优先级。任务在获得资源时，临时提升到该天花板优先级，直到释放资源。这样可以彻底避免优先级翻转和死锁
  **存在的问题**
  - 过度优先级提升：
    如果高优先级任务很少实际需要该锁，也会导致持锁者占用 CPU 超越实际需求，抢占其他更紧急任务。

  - 静态分析成本：

    必须在系统设计时就知道哪些任务会访问哪些资源，并精确计算天花板。

  - 灵活性差：

    对动态添加任务、资源映射变化不友好。
- 3. **禁止中间优先级任务抢占（禁抢占区）**

   &emsp;&emsp;在关键资源被低优先级任务占用期间，临时禁止中间优先级任务抢占 CPU，直到资源释放
  - 严重破坏调度确定性：

    若关键区执行较长，会拖延所有高优先级任务，造成调度延迟。

  - 设计粒度要求极高：

    只能用于极短、确定性很强的代码段，否则违反硬实时时限。

  - 在多核上只屏蔽本核调度，高优先级任务在其他 CPU 上还是可以运行（除非禁中断+禁调度）。

&emsp;&emsp;基于如上分析可知，在 Linux 中采用优先级继承（PIP），是因为它能在锁竞争时仅对持锁低优先级任务临时提升优先级，有效防止优先级翻转，同时避免像优先级天花板那样带来不必要的全局优先级提升，更适合动态、多任务、可扩展的系统场景。

## 4. 方案设计与分析

### 4.1 算法设计

#### 4.1.1 优先级继承

​	&emsp;&emsp;在linux系统的RT补丁中，操作系统内核引入了优先级传递（继承）机制。其核心思想是：当高优先级任务被低优先级任务持有的资源阻塞时，低优先级任务临时“继承”高优先级，直到释放资源。这样可以确保资源持有者尽快运行，及时释放资源，避免高优先级任务被“反转”阻塞

```markdown
	H 请求被 L 占用的资源
	系统检测到阻塞，将 L 的优先级提升至与 H 相同
	L 以高优先级运行直至释放资源
	L 恢复原优先级，H 获取资源继续执行
```

​	&emsp;&emsp;更系统地说，优先级传递是**通过动态调整任务优先级，解决资源竞争引发的阻塞问题**，本质是优先级继承的实现方式。其核心是**将高优先级任务的优先级“传递”给低优先级任务**，确保资源持有者尽快执行

<div style="text-align:center">
  <img src="./img/image-20250624174324909.png" alt="图示" width="700">
  <br>
  <em>图 4.1.1 优先级翻转示意图</em>
</div>



**图4.1.1图例说明:**

> 1. L持有B
> 2. M持A→请求B(阻塞)
> 3. H抢占M→请求A(阻塞)
> 4. 一级继承：M继承H优先级
> 5. M以H级请求B(阻塞)
> 6. 二级继承：L继承M优先级(即H级)
> 7. L以H级释放B
> 8. M获得B→释放A
> 9. H获得A→执行
> 10. L恢复低优先级 | M恢复中优先级

**关键机制分析**：

* **多级优先级继承的动态传递**

  * 需要实现优先级继承链来作为通道传递优先级
    &emsp;&emsp;H阻塞在M持有的资源A→M继承H优先级→M阻塞在L持有的资源B→L继承M优先级（间接继承H）
  * 优先级继承**可递归传递**，直至资源持有链的源头
* **避免死锁与优先级翻转的保障**

  * **防死锁设计**：
    &emsp;&emsp;资源请求顺序为**单向依赖链**（M需A→B，H需A，L需B），无循环等待（如“H等A，M等B，L等A”）

  * **防翻转设计:**
    &emsp;&emsp;通过继承机制，资源持有者（L/M）**临时获得阻塞者的高优先级**，避免被中优先级任务抢占（若无继承，TaskM可能抢占TaskL导致H无限等待）
* **恢复优先级的精准时机**

  * **释放资源后立即恢复**
    &emsp;&emsp;仅当低优先级任务持有高优先级任务所需资源时，才暂时提升其优先级
    &emsp;&emsp;一旦资源释放，阻塞链断裂，继承理由即消失。此时若延迟恢复优先级，将违反设计初衷
    &emsp;&emsp;避免“伪高优先级”任务持续占用CPU；防止优先级错位引发二次翻转； 最小化高优先级传播范围；保障资源分配公平性


#### 4.1.2 优先级继承链(PI Chain)

​	&emsp;&emsp;在实际系统中，任务可能嵌套持有**多个锁，或多个高优先级任务同时等待同一资源**。此时，优先级需要递归、树状地传递，形成  **“优先级继承链”**
​	&emsp;&emsp;优先级继承链通过**动态构建阻塞关系的拓扑结构**，实现优先级沿资源依赖路径的递归传播，从根本上优化嵌套阻塞场景的实时性。其需要核心实现的为以下三点：
1. **树状优先级传播**：

   &emsp;&emsp;当任务形成多级阻塞链（如P5→P4→P3→P2→P1）或树形结构（如P6和P5同时阻塞于P2），PI Chain将链顶（最高优先级任务）的优先级**反向传播至所有下游持有者**。例如P2需继承直接阻塞者P3、P4、P6中的最高优先级，并递归传递至P1，确保整条依赖路径上的任务均以不低于链顶的优先级执行

2. **消除中优先级干扰**：

   &emsp;&emsp;通过强制提升阻塞链中所有资源持有者的临时优先级，彻底避免中优先级任务抢占资源持有者（如图中TaskM抢占TaskL的情况），从而打破“高优任务被中优任务间接阻塞”的翻转逻辑

3. **动态依赖维护**：

   &emsp;&emsp;内核通过**红黑树管理阻塞队列**，实时跟踪任务间的等待关系（如Linux的`pi_waiters`），确保新增阻塞任务时优先级继承立即更新。结合原子操作（如`cmpxchg`）实现无锁化优先级提升，最小化传播延迟，满足硬实时系统的死线约束

   ```c
        → L3 → P3
      ↗          ↘
   P5               L2 → P2 → L1 → P1
      ↘          ↗ ↑
        → L4 → P4  L5 ← P6
   ```

   * 链中任意进程 `P_k` 的临时优先级满足：

   ​	![链传递公式](./img/链传递公式.png)
   
   
   
   - 设原始优先级：
     - **P1**（持有 L1）：优先级 **50**
     - **P2**（持有 L2 和 L5）：优先级 **40**
     - **P3**（持有 L3）：优先级 **30**
     - **P4**（持有 L4）：优先级 **20**
     - **P5**（等待 L4）：优先级 **10**
     - **P6**（等待 L5）：优先级 **15**
   - 步骤:
     - **P5（优先级10）请求L4（被P4持有）→ 阻塞**
     - **触发第一级继承**：P4继承P5优先级 → `P4.prio = min(20, 10) = 10`
     - **P4（现优先级10）请求L3（被P3持有）→ 阻塞**
     - **触发第二级继承**：P3继承P4优先级 → `P3.prio = min(30, 10) = 10`
     - **P3（现优先级10）请求L2（被P2持有）→ 阻塞**
     - **触发第三级继承**：P2继承P3优先级 → `P2.prio = min(40, 10) = 10`
     - **P6（优先级15）请求L5（被P2持有）→ 阻塞**
     - **触发优先级重计算：**
       - P2继承所有阻塞者最高优先级 → `P2.prio = min(40, max(10, 15)) = 15`
     - **P2（现优先级15）请求L1（被P1持有）→ 阻塞**
     - **触发第四级继承**：P1继承P2优先级 → `P1.prio = min(50, 15) = 15`
     - **P1（现优先级15）执行临界区 → 释放L1**
     - **P1优先级恢复**：立即回退至原始值 50
     - **P2获取L1 → 执行临界区 → 释放L2**
     - **P2优先级重计算**：仅剩P6等待 → `P2.prio = min(40, 15) = 15`
     - **P3获取L2 → 执行临界区 → 释放L3**
     - **P3优先级恢复**：回退至原始值 30
     - **P4获取L3 → 执行临界区 → 释放L4**
     - **P4优先级恢复**：回退至原始值 20
     - **P5获取L4 → 执行任务 → 释放L4**
     - **P2（持有L5）执行临界区 → 释放L5**
     - **P2优先级恢复**：回退至原始值 40
     - **P6获取L5 → 执行任务 → 释放L5**
### 4.2 功能设计
#### 4.2.1 基于双红黑树的mutex设计
##### 4.2.1.1 基于mutex的等待者队列红黑树设计

​	&emsp;&emsp;通过4.1.1节可知，实现优先级继承链需要引入一个队列结构，用以存储等待mutex变量的任务，该队列结构需要满足以下功能：
- 1. 实现基本的对任务信息的增删改查功能
- 2. 当发生优先级传递时，能够快速找出优先级最高的任务
- 3. 维护以及完成上述工作时的开销应尽可能的低

​	&emsp;&emsp;红黑树为最宜实现上述需求的数据结构，在完成上述功能时红黑树具有以下优势：
- 在需要插入、查找、删除的场景下时间复杂度都是 O(log n)
- 在插入时维护了有序性，树的最左子节点为最大\最小节点，寻找时间复杂度为O(1)，符合功能需求Ⅱ
- 内核中已有成熟的`rbtree`，数据结构成熟、轻量

​	&emsp;&emsp;构建红黑树维护任务队列信息，该红黑树以某个`mutex`量为主体，对锁的等待者进行记录，在当前锁持有者释放锁时能够快速的唤醒最高优先级被阻塞者，实现了单个`mutex`下的优先级继承功能。

##### 4.2.1.2 基于task的最高优先级等待者队列红黑树设计

​	&emsp;&emsp;通过4.1.2节可知，4.1.1节所模拟的单级优先级继承在实际应用场景中是罕见的，在真正的嵌入式RT环境中，一个进程通常会持有多个互斥锁，而这多个锁又有各自的等待者队列，当计算最终的持有者优先级时，就需要遍历每把锁的内容，因而引出了**优先级合并问题**。
&emsp;&emsp;**优先级合并问题**发生在持有多个锁的任务继承与恢复优先级时，在原先的单级优先级传递下，每发生一次优先级传递、阻塞者会主动向上传递优先级，这使得在合并场景下任务能够成功的继承到最高优先级。但是当当前任务释放最高优先级`mutex`、试图恢复优先级时，原先的恢复结构会导致任务直接恢复到原始优先级，而非当前持有锁的次高优先级，从而引发优先级翻转。

&emsp;&emsp;所以在这个场景下需要引入一个有序数据结构，用来存储某个任务当前持有锁的信息，用以在优先级恢复时恢复到正确的优先级。该数据结构需要具备以下功能。
- 1. 实现基本的对锁的增删改查功能
- 2. 发生优先级恢复时，尽快找到恢复后阻塞优先级最高的锁
- 3. 维护数据结构以及完成上述工作的开销应尽可能的低

&emsp;&emsp;类比mutex红黑树，可以发现两个需求的相似性，进而引出第二棵红黑树，从而构建出双红黑树结构，该红黑树的功能如下：
- 1. 存储当前任务持有锁，支持增删改查
- 2. 快速查找阻塞任务优先级最高的锁
- 3. 具备自维护性，维护成本低

&emsp;&emsp;通过双红黑树结构，可以以较低的开销实现多锁场景下的优先级继承，同时它也将作为实现优先级合并与优先级恢复的支柱结构
#### 4.2.2 基于自旋锁的等待唤醒结构
&emsp;&emsp;自旋锁是一种轻量级的，用于短临界区的互斥锁，它具有以下特性
 - 1. 当试图持锁但锁被占有时，当前进程忙等
 - 2. 轻量且适合多核结构
 - 3. 使用场景应尽可能短

&emsp;&emsp;因以上特性，自旋锁不可作为`rb_mutex`的核心等待逻辑，仅用于保护`rb_mutex`的临界资源，确保多核场景下`rb_mutex`的内部变量仅能由一个cpu进行修改，避免读写者问题。`rb_mutex`的核心等待机制由等待队列实现，通过Linux提供的接口函数`prepare_to_wait()`来进行休眠与调度
#### 4.2.3 基于哈希表的task_struct映射结构

&emsp;&emsp;原生内核下的`task_struct`并不具有`original_prio`字段，无法记录线程的基础优先级，进而不支持优先级恢复机制，为了解决这一问题，`rb_mutex`引入了一个用于记录线程信息的哈希表，将任务的`task_struct*`指针作为key，自定义的`task_info`作为value，将用于实现优先级继承所需的额外数据结构存储在`task_info`当中,当需要访问`task_struct`的额外字段时可以通过哈希直接以O(1)的复杂度访问。
&emsp;&emsp;该映射结构同样可用于多锁场景下的优先级合并中，由单一任务持有的锁的红黑树将定义在该映射结构中，为优先级合并功能模块提供支持。另一方面该映射结构没有修改内核原生的`task_struct`结构体，保证了原生内核的稳定性与安全性。

#### 4.2.4  开放的调试接口
&emsp;&emsp;通过/proc接口动态化的调试代码，使得测试的次数、方式可控化，并以/proc命令打印额外信息如当前持锁状态、当前任务状态等，实现测试果的直观化与可视化。
#### 4.2.5 基于宏的内核配置选项

&emsp;&emsp;为提升锁机制的灵活性与可维护性，rb_mutex、rb_rwmutex、rb_rwsem 等模块均引入了基于宏的内核配置选项。例如，Kconfig设置宏开关，可以在编译阶段灵活启用或关闭优先级继承链、死锁检测等功能模块。

&emsp;&emsp;设计需要在各自的 Makefile 中通过 obj-$(CONFIG_XXX) 控制模块编译与链接，确保未启用时不会引入无关代码；所有相关功能点均以 #ifdef CONFIG_XXX 条件编译包裹，保证功能裁剪的彻底性和运行时零开销。

#### 4.2.6 读写者锁

&emsp;&emsp;rb_rwmutex 作为一种支持多读单写的同步原语，采用了读写者锁的设计思想。其核心机制在于允许多个读者同时持有锁，但写者必须独占锁资源。

&emsp;&emsp;设计通过组合 rb_mutex 实现写锁的互斥性，并通过原子计数器或链表管理当前活跃的读者。当第一个读者加锁时，会获取写锁，最后一个读者解锁时释放写锁，从而保证写操作的原子性和一致性。

#### 4.2.7 读写信号量

&emsp;&emsp;rb_rwsem 作为一种支持优先级继承的读写信号量，扩展了传统信号量的功能，允许多个读者或单个写者对资源进行同步访问。

&emsp;&emsp;在实现上，rb_rwsem 维护了读者和写者的等待队列，并通过优先级继承机制动态调整持锁线程的优先级。加锁时，读者和写者根据当前锁状态和优先级策略分别进入相应队列，写者需等待所有读者释放后方可获得锁。

### 4.3 主要结构体设计

- **rb_mutex**：

  互斥锁的核心结构，记录当前持有者、等待队列（红黑树，按优先级排序）、自旋锁保护内部状态，以及等待队列用于阻塞/唤醒

  - 通过**自旋锁**或其他同步手段，保护自身状态在多核/并发环境下的安全
  - 需要有一个**等待队列**，保存所有等待该锁的任务。为了支持优先级继承，队列应能按**优先级排序(红黑树)**
  - 可扩展字段：如锁的唯一标识、调试信息、统计信息

- **rb_mutex_waiter**：

  表示一个等待该锁的任务，包含任务指针、优先级、红黑树节点（用于插入等待队列）和链表节点

  - 需包含**任务自身的指针、优先级信息**
  - 需要有**队列节点（红黑树节点）**，以便插入到锁的等待队列中
  - 可扩展字段：如等待原因、等待开始时间、调试辅助信息

- **rb_held_lock**：

  记录某个任务持有的锁及其最高等待者优先级，用于递归优先级继承和死锁检测

  - 需**有队列或树节点**，便于管理任务持有的多把锁
  - 可扩展字段：如持有时间、锁类型、死锁检测辅助信息

- **rb_task_info**：

  维护每个任务的锁相关信息，包括正在等待的锁、原始优先级、持有的所有锁集合（红黑树），以及用于全局哈希表的节点

  - 需有集合结构（如红黑树）管理该任务持有的所有锁，支持递归继承和死锁检测
  - 可扩展字段：如统计信息、调试辅助、全局哈希表节点



## 5. 开发计划与工作重要进展
### 5.1 总体概览

&emsp;&emsp;​	本项目基于Linux原生内核实现了**优先级继承链**机制，解决了实时场景下内核锁的优先级翻转问题，并通过**内核宏开关**模块化配置功能

#### 	5.1.1 开发目标期望

​			核心目标：设计通用的优先级继承链机制，保证实时系统的确定性和响应性

​			统一框架：分析并抽象`mutex`、`rwmutex`、`rwsem`共性，构建统一的优先级继承与链式传递框架，支持多层次锁依赖关系

​			可配置性：通过内核宏开关灵活启用/关闭优先级继承链特性，便于不同场景下的适配和调试

#### 	5.1.2 测试验证导向

​			mutex优先级继承验证：验证基本优先级继承功能

​			rwmutex优先级继承验证：检验读写锁场景下的优先级传递

​			rwsem优先级继承验证：确保信号量场景下的继承链有效

​			内核宏开关配置：在.config文件中设置选项，控制优先级继承链机制的启用

​			死锁检测验证：主动构造死锁场景，观察内核日志中死锁检测和链路追踪的详细输出

#### 5.1.3 有关自测与联调的设计思路

   <div style="text-align:center">
  <img src="./img/互斥锁测试设计.png" alt="图示" width="700">
  <br>
  <em>图 5.1.3 测试设计样例图</em>
</div>



​			**自测验证：**

​			从三个维度出发考虑测试设计的有效性、覆盖性和可维护复用性：

​			1.是否能解决简单的翻转问题？

​			测试的关键是看低优先级进程能不能抢占中优先级。以及低优先级释放锁后能否被中优先级抢占

​			2.是否维护了优先级继承链?

​			多个线程多个锁，测试优先级能否通过链进行传递（具体见左图样例）

​			3.是否能维护等待者队列?

​			测试某个锁或者信号量在拥有多个等待者时，能否动态地选取其中的最高优先级作为自己拥有者的优先级

​			**联调验证：**

​			最后通过以下方式得出时延测试结果——
​			记录高优先级线程从试图获取锁到实际取得锁之间的时间，用于比较我们编写的锁和原生锁的实时性，同时确保程序的正确			性

### 5.2 开发计划与工作预期

&emsp;&emsp;**开发的流程参考标准内核开发流程**：

 <div style="text-align:center">
  <img src="./img/开发流程图.png" alt="图示" width="1600">
  <br>
  <em>图 5.2.1 开发流程图</em>
</div>




#### 5.2.1 第一阶段 Linux发行版本与开发环境配置 

* 项目成果需要**合入 openEuler 主线**
* 更换了 4.19.325 内核 保证代码与 **openEuler 主线**兼容，满足了企业级稳定性和社区集成要求且**符合赛题**4.19版本要求

> 详细步骤参考**附录19.1**



#### 5.2.2 第二阶段 理论知识分析

- 调研内核锁优先级机制的理论基础，理解优先级继承、优先级翻转等核心概念及其在实时系统中的重要性

- 深入分析 Linux 内核RT patch补丁中 rtmutex 的实现，重点关注双红黑树数据结构在高效管理等待队列和优先级传递中的作用，以及核心加解锁流程和优先级链递归调整机制

- 对比研究 mutex、rwmutex、rwsem 等多种内核同步原语的特性，包括互斥、读写分离、优先级继承、休眠与自旋优化等机制，为后续设计提供理论和实现参考

> 详细内核源码调研参考**附录19.2**


#### 5.2.3 第三阶段 rbmutex基础模块开发

- 设计并优化互斥锁核心数据结构，明确任务、优先级及优先级继承状态的管理方式

-  实现基于红黑树的等待队列，支持按优先级高效插入、删除和批量唤醒，提升锁竞争场景下的性能

- 集成优先级继承机制，实现锁持有者优先级的动态提升与递归传播，确保高优先级任务及时获得资源

- 优化加锁/解锁流程，区分无竞争的快速路径和有竞争的慢速路径，提升常见场景下的执行效率

- 增强死锁检测与调试能力，扩展 lockdep 规则，支持锁状态跟踪和异常分析，提升系统健壮性



#### 5.2.4 第四阶段 扩展实现基于rbmutex的读写锁（信号量）并编写内核宏开关

-  在互斥锁基础上扩展数据结构，支持读写锁和信号量等多种同步原语，提升通用性

- 优化读锁获取与释放流程，实现无写锁时的快速获取和批量唤醒，提升读多写少场景下的性能

- 实现写锁阻塞与优先级继承，确保写任务在高并发场景下能及时获得资源，避免写者饥饿

- 完善锁释放与唤醒机制，确保资源释放后能高效唤醒合适的等待任务，提升系统响应速度

- 增加内核配置宏，便于功能开关和主线集成，满足社区和企业级需求



## 6. 功能实现

### 6.1 rbmutex优先级继承链实现

#### 6.1.1 任务信息结构体与链路管理

- 每个任务都维护一份独立的任务信息结构体`struct rb_task_info`，用于记录与**锁相关的调度信息**

- `original_prio` 字段**保存任务的原始优先级**，便于后续优先级恢复

- `waiting_on` 字段指向当前任务正在等待的` mutex`，实现任务间的依赖链路

- 所有任务通过**全局哈希表**与 rb_task_info 结构体关联

#### 6.1.2 优先级继承链

- 当高优先级任务请求一个被低优先级任务持有的 mutex 时，系统会触发优先级继承机制

- 继承链通过 rb_task_info->waiting_on 字段串联，形成任务依赖的链式结构，实现优先级的递归传递

**核心函数`propagate_priority`逻辑如下：**

- 检查并记录持有者的原始优先级（仅首次提升时保存）

- 计算当前应继承的最高优先级（包括所有等待者）

- 若持有者当前优先级低于应继承的优先级，则提升其优先级，并唤醒持有者任务

- 若持有者本身也在等待其他 mutex，则递归向上继续传递优先级，直至链路尽头

 &emsp;&emsp;这种递归传递机制，确保了**多级锁依赖场景**下，所有链路上的资源持有者都能及时获得高优先级，避免优先级反转

```c
function propagate_priority(owner, new_prio):
    info = ensure_task_info(owner)
    
    if info.original_prio < 0:
        // 首次被提升，记录原始优先级
        info.original_prio = owner.prio

    effective = get_effective_inherited_prio(info)
    effective = min(effective, new_prio) if effective > 0 else new_prio

    if owner.prio > effective:
        owner.prio = effective
        print("inherit priority to", owner.name, "=", effective)

    // 如果 owner 还在等待另一个锁，把继承继续传下去
    if info.waiting_on and info.waiting_on.owner:
        propagate_priority(info.waiting_on.owner, effective)
```
 <div style="text-align:center">
  <em> 6.1.2 优先级传递核心伪代码</em>
</div>



#### 6.1.3 优先级恢复

**当 mutex 被释放时，系统会调用优先级恢复逻辑：**

- 仅当任务的优先级曾被提升（original_prio 有效）时，才恢复为原始优先级，防止误降
- restore_priority() 只在确认不再阻塞任何任务后（task_still_blocking_others 返回 false）且持有锁集合 held_locks 已经空，才会真正降回 original_prio。

- 恢复后，清空 original_prio 字段，准备下一次继承

- 该机制保证了优先级提升仅在必要时生效，资源释放后系统调度公平性得以恢复
``` 
function restore_priority(task):
    info = get_task_info(task)
    if info is NULL:
        return

    if info.original_prio >= 0 and task.prio != info.original_prio:
        task.prio = info.original_prio
        info.original_prio = -1
        log("restore", task.name, "to original prio", task.prio)
```
 <div style="text-align:center">
  <em> 6.1.3 优先级恢复核心伪代码</em>
</div>



#### 6.1.4 优先级合并
在多锁的应用场景下，优先级传递时应考虑**优先级合并**问题，需要在多锁场景下继承与恢复正确的优先级
- 每次从 held_locks 红黑树中快速获取 top_waiter_prio 最小的值。

- 动态合并所有锁上的等待优先级。
``` 
function get_effective_inherited_prio(info):
    if info.held_locks is empty:
        return -1
    else:
        return info.held_locks最左节点的top_waiter_prio

```
 <div style="text-align:center">
  <em> 6.1.4 优先级合并动态计算优先级伪代码</em>
</div>


- 遍历哈希表 rb_task_table，找到系统中所有任务的task_info
- 如果该任务正在等待某个锁,并且这个锁的持有者正是当前任务
- 则说明有任务还依赖当前任务，不能恢复优先级
```
function task_still_blocking_others(task):
    for each rb_task_info in global_hash_table:
        if rb_task_info.waiting_on != NULL and rb_task_info.waiting_on.owner == task:
            return true
    return false
```
 <div style="text-align:center">
  <em> 6.1.5 优先级合并检查等待队列伪代码</em>
</div>


### 6.2 rbmutex基础结构

#### 6.2.1 结构体

**struct rb_mutex**

```c
struct rb_mutex {
    struct task_struct *owner;      // 当前持有该mutex的任务
    struct rb_root waiters;         // 等待该mutex的任务红黑树（按优先级排序）
    spinlock_t lock;                // 保护mutex内部数据结构的自旋锁
    wait_queue_head_t wait_queue;   // 等待队列头，用于阻塞等待的任务
};
```

说明：

- owner：指向当前持有该互斥锁的任务（线程），用于判断锁的归属

- waiters：采用红黑树（rb_tree）结构，管理所有等待该锁的任务，并根据优先级进行排序，保证高优先级任务优先获得锁

- lock：自旋锁，保护互斥锁内部的数据结构，防止并发访问导致的数据不一致

- wait_queue：Linux内核的等待队列，用于实现任务的阻塞与唤醒

**struct rb_mutex_waiter**

```c
struct rb_mutex_waiter {
    struct task_struct *task;   // 等待的任务
    int prio;                   // 该任务的优先级
    struct list_head list;      // 链表节点（备用，便于扩展或调试）
    struct rb_node node;        // 红黑树节点，用于插入到waiters红黑树
};
```
说明：

- task：指向等待该互斥锁的任务

- prio：记录该任务的优先级，便于在红黑树中进行优先级排序

- list：备用链表节点，方便后续扩展或调试

- node：红黑树节点，用于将该等待者插入到rb_mutex的waiters红黑树中

**struct rb_mutex_waiter**

```c
struct rb_task_info {
    struct task_struct *task;       // 关联的任务
    int original_prio;              // 任务的原始优先级（用于优先级继承后恢复）
    struct rb_mutex *waiting_on;    // 当前正在等待的mutex
    struct hlist_node hnode;        // 哈希表节点，用于全局任务信息表
};
```
说明：

- task：指向该任务本身。

- original_prio：记录优先级继承前的原始优先级，便于锁释放时恢复

- waiting_on：指向当前该任务正在等待的mutex，实现优先级继承链

- hnode：用于将rb_task_info插入到全局哈希表，便于快速查找和管理任务信息


#### 6.2.2 基本操作伪代码

 &emsp;&emsp;对外提供mutex风格的接口供其他模块或者函数调用
**rb_mutex_init**

```c
rb_mutex_init(mutex):
    mutex.owner ← NULL
    mutex.waiters ← ∅
    init_spin_lock(mutex.lock)
    init_wait_queue(mutex.wait_queue)

```

- 初始化一个 rbmutex 实例，设置 owner 为 NULL，初始化等待队列（红黑树）、自旋锁和内核等待队列

**rb_mutex_lock**

```c
rb_mutex_lock(mutex):
    info ← ensure_task_info(current)
    prepare waiter(self, current)

    spin_lock(mutex.lock)
    if mutex.owner = NULL then
        mutex.owner ← current
        info.waiting_on ← NULL
        spin_unlock(mutex.lock)
        return
    insert self into mutex.waiters
    info.waiting_on ← mutex
    propagate_priority(mutex.owner, current.prio)
    spin_unlock(mutex.lock)

    repeat
        prepare_to_wait(mutex.wait_queue, current)
        spin_lock(mutex.lock)
        if mutex.owner = NULL ∧ top_waiter(mutex)=self then
            remove self from mutex.waiters
            mutex.owner ← current
            info.waiting_on ← NULL
            spin_unlock(mutex.lock)
            break
        spin_unlock(mutex.lock)
        schedule()
    until false
    finish_wait(mutex.wait_queue, current)

```

- 获取互斥锁。如果锁空闲，当前任务直接获得锁

- 如果锁已被占用，将当前任务按优先级插入等待队列，并阻塞等待

- 在等待过程中，自动触发优先级继承机制，递归提升锁链上相关任务的优先级

**rb_mutex_unlock**

```c
rb_mutex_unlock(mutex):
    spin_lock(mutex.lock)
    if mutex.owner ≠ current then
        spin_unlock(mutex.lock)
        return
    mutex.owner ← NULL
    restore_priority(current)
    if mutex.waiters ≠ ∅ then
        wake_up_process(top_waiter(mutex).task)
    spin_unlock(mutex.lock)

```

- 释放互斥锁

- 如果有等待队列，唤醒优先级最高的等待者

- 锁释放时自动恢复当前任务的原始优先级（如有继承）

**rb_mutex_trylock**

```c
rb_mutex_trylock(mutex):
    spin_lock(mutex.lock)
    if mutex.owner = NULL then
        mutex.owner ← current
        ensure_task_info(current).waiting_on ← NULL
        spin_unlock(mutex.lock)
        return 1
    spin_unlock(mutex.lock)
    return 0
```

- 尝试获取互斥锁

- 如果锁空闲则立即获得锁并返回1，否则返回0，不阻塞当前任务

**rb_mutex_lock_timeout**

```c
rb_mutex_lock_timeout(mutex, timeout):
    info ← ensure_task_info(current)
    prepare waiter(self, current)
    deadline ← now + timeout

    if mutex.owner = current then
        return -EDEADLK

    spin_lock(mutex.lock)
    if mutex.owner = NULL then
        mutex.owner ← current
        info.waiting_on ← NULL
        spin_unlock(mutex.lock)
        return 0
    insert self into mutex.waiters
    info.waiting_on ← mutex
    propagate_priority(mutex.owner, current.prio)
    spin_unlock(mutex.lock)

    repeat
        prepare_to_wait(mutex.wait_queue, current)
        spin_lock(mutex.lock)
        if mutex.owner = NULL ∧ top_waiter(mutex)=self then
            remove self from mutex.waiters
            mutex.owner ← current
            info.waiting_on ← NULL
            spin_unlock(mutex.lock)
            break
        spin_unlock(mutex.lock)
        if now > deadline then
            remove self from mutex.waiters
            info.waiting_on ← NULL
            finish_wait(mutex.wait_queue, current)
            return -ETIMEDOUT
        schedule_timeout(10ms)
    until false
    finish_wait(mutex.wait_queue, current)
    return 0

```

- 在指定超时时间内尝试获取互斥锁，超时未获得锁则从等待队列移除并返回超时错误

​	防止任务因锁竞争而无限期阻塞，提升系统健壮性

#### 6.2.3其他细节与扩展

**在优先级继承和恢复相关函数中，主动与调度器交互**

```c
// 在 rb_mutex.c->propagate_priority 中
set_tsk_need_resched(owner);   // 标记需要调度
wake_up_process(owner);        // 如果在休眠，则唤醒立即重新调度

// 在 rb_mutex.c->restore_priority 中
set_tsk_need_resched(task);
wake_up_process(task);
```

* 在优先级提升时，调用 set_tsk_need_resched(owner) 和 wake_up_process(owner)，确保调度器能及时感知优先级变化，并立即唤醒高优先级任务

- 在优先级恢复时，同样调用上述接口，保证任务优先级恢复后能尽快重新参与调度

- 这样可以让高优先级任务更快获得 CPU，显著提升系统的实时性和响应速度，避免高优先级任务因调度器“滞后”而被低优先级任务延迟

**死锁**	

* **死锁检测机制**

  * 在加锁操作（如 rb_mutex_lock 或 rb_mutex_lock_timeout）中，系统会检测当前任务请求的锁是否会导致锁依赖环路

  * 具体做法是：沿着 rb_task_info->waiting_on 链递归遍历，检查是否存在环路（即某个任务最终又等待了自己持有的锁）

* **实现细节**

  - 检测到死锁时，系统会打印详细的锁依赖链路日志和死锁计数统计，便于开发者定位和分析死锁原因


  - 死锁检测函数通常返回特定错误码（如 -EDEADLK），调用者可据此采取相应措施

## 7. rbrwmutex的实现过程与细节

### 7.1 结构体设计

```c
struct rb_rwmutex {
    struct rb_mutex lock;      // 保护内部状态的互斥锁
    struct rb_mutex wr_lock;   // 写锁（独占）
    int readers;               // 当前持有读锁的线程数
};
```

- lock：用于保护readers计数和写锁的状态，防止并发修改。

- wr_lock：写锁，保证写操作的独占性。

- readers：当前持有读锁的线程数。

### 7.2 核心操作流程

**rb_rwmutex_init**

```c
void rb_rwmutex_init(struct rb_rwmutex *rw) {
    rb_mutex_init(&rw->lock);
    rb_mutex_init(&rw->wr_lock);
    rw->readers = 0;
}
```

- 初始化内部互斥锁和写锁，读者计数清零

**rb_rwmutex_read_lock**

```c
void rb_rwmutex_read_lock(struct rb_rwmutex *rw) {
    rb_mutex_lock(&rw->lock);
    if (rw->readers == 0) {
        // 第一个读者需要获得写锁，防止写者进入
        rb_mutex_lock(&rw->wr_lock);
    }
    rw->readers++;
    rb_mutex_unlock(&rw->lock);
}
```

- 第一个读者加锁时，先获得写锁，防止写者进入

- 读者计数加一，释放保护锁

**rb_rwmutex_read_unlock**

```c
void rb_rwmutex_read_unlock(struct rb_rwmutex *rw) {
    rb_mutex_lock(&rw->lock);
    rw->readers--;
    if (rw->readers == 0) {
        // 最后一个读者释放写锁
        rb_mutex_unlock(&rw->wr_lock);
    }
    rb_mutex_unlock(&rw->lock);
}
```

* 读者计数减一，最后一个读者释放写锁

**写锁加锁/解锁**

```c
void rb_rwmutex_write_lock(struct rb_rwmutex *rw) {
    rb_mutex_lock(&rw->wr_lock);
}

void rb_rwmutex_write_unlock(struct rb_rwmutex *rw) {
    rb_mutex_unlock(&rw->wr_lock);
}
```

* 写者直接竞争写锁，保证写操作的独占性

### 7.3 设计目标与思路

* **目标**：

  * 支持多读单写，保证写操作的独占性和读操作的并发性

  - 继承rb_mutex的优先级继承和死锁检测机制，提升实时性和健壮性

  - 结构简单，易于维护和扩展

* **思路**：

  1. 采用“第一个读者加写锁，最后一个读者释放写锁”的经典读写锁设计，防止写者饥饿
  2. 所有锁操作均基于rb_mutex，天然支持优先级继承链和死锁检测
  3. 通过内部lock保护读者计数，保证多核并发安全

## 8. rbrwsem的实现过程与细节

### 8.1 结构体设计

```c
struct rb_rwsem {
    struct rb_mutex lock;      // 保护内部状态
    struct rb_mutex wr_lock;   // 写锁（独占）
    int readers;               // 当前持有读锁的线程数
};
```

- lock：用于保护readers计数和写锁状态，防止并发修改

- wr_lock：写锁，保证写操作的独占性

- readers：当前持有读锁的线程数

### 8.2 核心操作流程

**rb_rwsem_init**

```c
void rb_rwsem_init(struct rb_rwsem *sem) {
    rb_mutex_init(&sem->lock);
    rb_mutex_init(&sem->wr_lock);
    sem->readers = 0;
}
```

* 初始化内部互斥锁和写锁，读者计数清零

**rb_rwsem_down_read**

```c
void rb_rwsem_down_read(struct rb_rwsem *sem) {
    rb_mutex_lock(&sem->lock);
    if (sem->readers == 0) {
        rb_mutex_lock(&sem->wr_lock);
    }
    sem->readers++;
    rb_mutex_unlock(&sem->lock);
}
```

- 第一个读者加锁时，先获得写锁，防止写者进入

- 读者计数加一，释放保护锁

**rb_rwsem_up_read**

```c
void rb_rwsem_up_read(struct rb_rwsem *sem) {
    rb_mutex_lock(&sem->lock);
    sem->readers--;
    if (sem->readers == 0) {
        rb_mutex_unlock(&sem->wr_lock);
    }
    rb_mutex_unlock(&sem->lock);
}
```

* 读者计数减一，最后一个读者释放写锁

**写锁加锁/解锁**

```c
void rb_rwsem_down_write(struct rb_rwsem *sem) {
    rb_mutex_lock(&sem->wr_lock);
}

void rb_rwsem_up_write(struct rb_rwsem *sem) {
    rb_mutex_unlock(&sem->wr_lock);
}
```

* 写者直接竞争写锁，保证写操作的独占性

### 8.3 设计目标与思路

* **目标**:

  * 实现多读单写的信号量机制，支持优先级继承和死锁检测

  - 适用于高并发、实时性要求高的内核场景

  - 结构简单，易于维护和扩展

* **思路**：

  1. 采用“第一个读者加写锁，最后一个读者释放写锁”的经典读写信号量设计，防止写者饥饿
  2. 所有锁操作均基于 rb_mutex，天然支持优先级继承链和死锁检测
  3. 通过内部 lock 保护读者计数，保证多核并发安全

## 9. 时延测试程序的介绍与使用
​	在锁的优先级继承机制中，与原生锁在时延方面的差别，主要指的是最高优先级任务从请求锁到实际获得锁的时间（即锁等待时延）这个时延也常被称为优先级反转时延或锁获取延迟
​	本节将给出关键代码部分的伪代码设计
主要思想是用spinlock保证高优先级线程获取锁和记录时间之间不被打断。

* 变量声明：

``` c
DEFINE_SPINLOCK(time_measure_lock);
static ktime_t h_block_start_time;
static ktime_t h_lock_acquire_time;
```

* 在高优先级线程中的应用：

``` c
int high_prio_thread(void *data)
{
    //省略代码

    spin_lock(&time_measure_lock);
    // 记录开始尝试获取锁的时间
    h_block_start_time = ktime_get();
    pr_alert("rbmutex H: Attempting to acquire lock at time: %lld ns\n", ktime_to_ns(h_block_start_time));
    if(!rb_mutex_trylock(&test_lock)){//记录H第一次试图获取锁的时间，测试程序的设计确保高优先级线程第一次上锁必失败
        spin_unlock(&time_measure_lock);
    }
    rb_mutex_lock(&test_lock);//这里线程会睡眠，直到获得锁
    // 记录获得锁的时间，高优先级线程获取锁后理应一直运行，故此处不适用锁
    h_lock_acquire_time = ktime_get();

    //省略代码

    // 计算阻塞时间
    ktime_t block_duration = ktime_sub(h_lock_acquire_time, h_block_start_time);
    pr_alert("rbmutex H: Block duration: %lld ns (%lld us)\n", 
            ktime_to_ns(block_duration), ktime_to_ns(block_duration) / 1000);
    
    //省略代码
} 
```

## 10. 内核宏开关

* 源文件存放在drivers/文件夹下，好处是对makefile的修改简单。源文件的头文件放在/include/linux下，
  这样测试程序便可以方便的包含锁的头文件。直接使用`#include <linux/rb_mutex.h>`即可。

* 然后创建并修改drivers/Kconfig，新建与drivers并列的menu。在配置内核时，将锁设置为编译进内核。
* 支持的内核编译选项：
* rb_mutex
* rb_rwmutex(依赖于rb_mutex)
* rb_rwsem



 <div style="text-align:center">
  <img src="./img/根目录.png" alt="图示" width="700">
  <br>
  <em>图 10.1 根目录</em>
</div> 


 <div style="text-align:center">
  <img src="./img/子目录.png" alt="图示" width="700">
  <br>
  <em>图 10.2 子目录</em>
</div> 	



## 11. 创新点

### 11.1 死锁机制

**递归链路检测与可视化链路日志**

- 死锁检测不仅仅是简单判断当前锁是否被自己持有，而是递归遍历 owner->waiting_on 链，检测是否存在环路（即死锁）

- 检测过程中，详细记录锁依赖链路，包括任务名、PID、锁地址等，便于后续分析

- 创新性地生成 Mermaid 流程图格式的链路日志，可直接用于可视化工具，极大提升了死锁调试的直观性和效率

**高效的数据结构与低开销检测**

- 利用每个任务的 rb_task_info->waiting_on 字段，链式串联锁依赖关系，递归检测环路，无需全局扫描所有锁和任务，检测效率高

- 检测深度有限制（如最大64层），防止异常情况下死锁检测本身导致系统卡死

 **死锁统计与接口导出**

- 死锁发生时，原子计数器统计死锁次数，可通过接口 rb_mutex_get_deadlock_count() 查询，便于系统监控和自动化测试

- 死锁检测返回专用错误码（如 RB_MUTEX_DEADLOCK_ERR），调用者可据此做出特殊处理（如报警、拒绝加锁等）

**与优先级继承链天然结合**

- 死锁检测逻辑与优先级继承链递归遍历共用同一套链路结构，既能递归提升优先级，也能递归检测死锁，实现机制复用，简化代码和维护

**详细日志与开发者友好**

- 死锁检测失败时，打印详细的链路日志，包括任务、锁依赖、链路路径，极大方便开发者定位和复现问题

- 支持递归锁检测和死锁链路的详细输出，便于复杂场景下的调试
### 11.2 哈希表映射task_struct结构
**可拓展的task结构体**
- 用额外的task_info结构体映射存储成员变量，替代task_struct作为可拓展的结构体使用，为后续的进一步开发留下了接口
- 使用哈希表保证从task_struct到task_info的查询时间为O(1)，尽可能降低系统开销
- 非侵入式改变task_struct结构体，不修改内核源码，保证了linux原生内核的稳定性与安全性



## 12. 测试结果——图片展示

### 12.1 **mutex 和 rb_mutex时延对比**

<div style="text-align:center">
 <img src="./img/mutex翻转现象.png" alt="图示" width="700">
 <br>
 <em>图 12.1.1 mutex翻转现象</em>
</div> 	



**Acquierd lcok at time** : 15194023862335 ns

**Attemping to acquire lock at time** : 15193090755464 ns

* **锁等待时延**=15194023862335 ns−15193090755464 ns=933106871 ns

​	换算成毫秒（ms）：**933.106871 ms**





<div style="text-align:center">
 <img src="./img/rb翻转通过.png" alt="图示" width="700">
 <br>
 <em>图 12.1.2 rbmutex继承链</em>
</div> 	





**Acquierd lcok at time** : 5587526912668 ns

**Attemping to acquire lock at time** : 5587004785347 ns

* **锁等待时延**=5587526912668 ns−5587004785347 ns=522,127,321ns

  换算成毫秒（ms）：**522.1 ms**
  
  

**经过相同测试程序比较，较原生锁时延降低了约 44.05%**



### 12.2 rwmutex 和 rb_rwmutex时延对比

<div style="text-align:center">
 <img src="./img/rwlock测试结果.png" alt="图示" width="700">
 <br>
 <em>图 12.2.1 rwlock测试结果</em>
</div> 	

* **RWLOCK R1**

**Acquired lock at time** : 1751268026526058000 ns

**Attempting to acquire lock at time** : 1751268026524606000 ns

- 锁等待时延 = 1751268026526058000 ns − 1751268026524606000 ns = 1,453,000 ns

换算成微秒（us）：1,453 μs

换算成毫秒（ms）：**1.45 ms**



* **RWLOCK R2**

**Acquired lock at time** : 1751268026527270000 ns

**Attempting to acquire lock at time** : 1751268026524965000 ns

- 锁等待时延 = 1751268026527270000 ns − 1751268026524965000 ns = 2,305,000 ns

换算成微秒（us）：2,305 μs

换算成毫秒（ms）：**2.31 ms**



<div style="text-align:center">
 <img src="./img/rbrwmutex测试结果1.png" alt="图示" width="700">
 <br>
 <em>图 12.2.2 rbrwmutex测试结果1</em>
</div> 	

<div style="text-align:center">
 <img src="./img/rbrwmutex测试结果2.png" alt="图示" width="700">
 <br>
 <em>图 12.2.3 rbrwmutex测试结果2</em>
</div> 	

**L1（rw_reader1）获取读锁时延**

**Attempting to acquire read lock at time:** 175126802652605800000 ns

**Acquired read lock at time**: 175126802652460500000 ns

* 锁等待时延 = 175126802652605800000 ns −175126802652460500000 ns =145,300,000ns

换算成毫秒（ms）：**145 ms**



**L2（rw_reader2）获取读锁时延**

**Attempting to acquire read lock at time**: 175126802652727000000 ns

**Acquired read lock at time**: 175126802652496500000 ns

- 锁等待时延 = 175126802652727000000 ns −175126802652496500000 ns = 230,500,000 ns 

换算成毫秒（ms）：**231 ms**



**L1（rw_reader1）释放读锁时延**

**Before read unlock at time**: 175126904733677600000 ns

**After read unlock at time**: 175126904733581440000 ns

- 释放操作耗时 = 175126904733677600000 ns − 175126904733581440000 ns = 96,160,000 ns

换算成毫秒（ms）：**96 ms**



**L2（rw_reader2）释放读锁时延**

**Before read unlock at time**: 175126904734268900000 ns

**After read unlock at time**: 175126904734084180000 ns

- 释放操作耗时 = 175126904734268900000 ns − 175126904734084180000 ns = 184,720,000

换算成毫秒（ms）：**185 ms**



**经过相同测试程序比较，较原生锁时延降低了约 26.85%**



### 12.3  rwsem 和 rb_rwsem时延对比

<div style="text-align:center">
 <img src="./img/rwsem测试结果.png" alt="图示" width="700">
 <br>
 <em>图 12.3.1 rwsem测试结果</em>
</div> 	

* **RWSEM R1:**

**Acquired lock at time** : 1751266823020632000 ns

**Attempting to acquire lock at time** : 1751266822516123000 ns

- **锁等待时延** = 1751266823020632000 ns − 1751266822516123000 ns = 504,509,000 ns

换算成毫秒（ms）：**504.5 ms**



* **RWSEM R2:**

**Acquired lock at time** : 1751266823020442000 ns

**Attempting to acquire lock at time** : 1751266822516179000 ns

- **锁等待时延** = 1751266823020442000 ns − 1751266822516179000 ns = 504,263,000 ns

换算成毫秒（ms）：**504.3 ms**



<div style="text-align:center">
 <img src="./img/rb_rwsem测试结果.png" alt="图示" width="700">
 <br>
 <em>图 12.3.2 rb_rwsem测试结果</em>
</div> 	

* **RWSEM-PI R1**

**Acquired lock at time** : 1751266823020442000 ns

**Attempting to acquire lock at time** : 1751267364690159000 ns

- 锁等待时延 = 1751267365104274000 ns − 1751267364690159000 ns =  377,115,000 ns

换算成毫秒（ms）：**377.1 ms**



* **RWSEM-PI R2**

**Acquired lock at time** : 1751266823020442000 ns

**Attempting to acquire lock at time** : 1751266822616179000 ns

- 锁等待时延 = 1751266823020442000 ns − 1751266822616179000 ns = 376,263,000 ns 

换算成毫秒（ms）：**376.3 ms**



**经过相同测试程序比较，较原生锁时延降低了约 25.29%**



### 12.4 死锁链路日志及其Mermaid 可视化

<div style="text-align:center">
 <img src="./img/rb_mutex死锁.png" alt="图示" width="1000">
 <br>
 <em>图 12.4 死锁机制</em>
</div> 	

**让死锁看得见、看得懂、查得块、修得准**

**图12.4说明**

- rbm_t1(pid=13375)：线程1，持有/等待某个锁。

- [lock 000000004e8bb1c0]：锁A的内存地址。

- rbm_t2(pid=13376)：线程2，持有/等待另一个锁。

- [lock 00000000bd0ed82d]：锁B的内存地址。

- rbm_t1(pid=13375)：回到线程1，形成环路（死锁)

- **Mermaid 可视化链**:

  > graph TD;
  >   T13375["rbm_t1(pid=13375)"];
  >   T13375-->|lock 000000004e8bb1c0|T13376;
  >   L000000004e8bb1c0["lock 000000004e8bb1c0"];
  >   T13376["rbm_t2(pid=13376)"];
  >   T13376-->|lock 00000000bd0ed82d|T13375;
  >   L00000000bd0ed82d["lock 00000000bd0ed82d"];
  >   T13375["rbm_t1(pid=13375)"]

  - 节点：T13375、T13376 表示线程，Lxxxx 表示锁

  - 箭头：T13375 -->|lock 000000004e8bb1c0| T13376 表示 T13375 等待 T13376 持有的锁

  - 环路：箭头最终回到起点，表示死锁




## 13. 效果呈现——视频+ppt演示

- 此模块内容附上百度网盘链接以展示基本功能实现效果。

- [!点击此处跳转视频1（精简版）!](https://pan.baidu.com/s/1ZIzziGzX2nPsHAJfGUcOSA?pwd=0531)
- 百度网盘提取码: 0531

- [!点击此处跳转视频2（讲解版）!](https://pan.baidu.com/s/12Rqxtuzu2J_XnAWs8-Yy_A?pwd=tv25)
- 百度网盘提取码: tv25


- [！ppt点这里直达 ！](./proj62-Linux%20锁优先级传递.pptx)
  

## 14. 开发中遇到的问题与解决方法

### 14.1 优先级继承链递归传递的正确性

- 问题：初期实现时，优先级继承只提升了直接持有锁的任务，未能递归传递到锁链上所有相关任务，导致多级锁依赖下仍可能发生优先级反转


   - 解决方法：引入 rb_task_info->waiting_on 字段，递归调用 propagate_priority，确保高优先级任务的优先级能沿锁依赖链传递到所有持有者，彻底解决优先级反转

### 14.2 死锁检测的高效性与可用性

- 问题：死锁检测如果全局遍历所有锁和任务，开销大且实现复杂，且难以定位具体死锁链路


   - 解决方法：采用链式递归检测（rb_mutex_detect_deadlock），只需沿当前加锁请求的 owner->waiting_on 链递归遍历，效率高并创新性地输出详细链路日志和 Mermaid 可视化格式，极大提升调试效率

### 14.3 递归锁与重复加锁检测

- 问题：任务重复加锁同一互斥锁时，容易导致死锁或逻辑错误


   - 解决方法：在加锁入口检测 mutex->owner == current，发现递归加锁立即返回错误并输出警告日志，防止死锁

### 14.4 内核模块符号导出与依赖管理

- 问题：多个模块间调用时，符号未正确导出或Makefile依赖未处理，导致编译或加载失败


   - 解决方法：通过 EXPORT_SYMBOL 导出所有核心接口，完善 Makefile 依赖关系，确保各模块可独立编译和正确链接

### 14.5 高并发下的性能与数据一致性

- 问题：高并发场景下，锁内部状态易被竞争访问，导致数据不一致或死锁检测失效


   - 解决方法：所有关键路径均加自旋锁保护，保证多核/多线程环境下的数据一致性和操作原子性

### 14.6 测试用例覆盖不全

- 问题：初期测试用例未覆盖优先级继承链、死锁、递归锁等极端场景，导致部分bug难以暴露


   - 解决方法：补充多种复杂场景的测试用例，包括多级锁依赖、死锁链路、优先级动态变化等，确保功能健壮性

### 14.7 日志与调试信息不足

- 问题：早期日志信息有限，难以定位复杂问题


   - 解决方法：增加详细日志输出，包括锁操作、优先级变化、死锁链路等，便于开发和维护

### 14.9 优先级恢复时机与调度器交互

- 问题：优先级设置后，进程未被按照优先级进行调度


   - 解决方法：采取schdule_timeout+改变进程状态字段的方式让出cpu，以便调度器进行基于优先级的调度

     


## 15. 分工和协作

| 成员身份   | 分工                                                         |
| ---------- | ------------------------------------------------------------ |
| 队长钟家意 | 事务协调，比赛资源检索与分配，代码编写，实验文档撰写         |
| 队员汪文琦 | 任务分析，比赛资源检索与分配，协调任务，代码编写，实验文档撰写 |
| 队员慕欣杭 | 任务分析，代码编写，日志撰写，协作库管理                     |

## 16. 情况说明

> 补丁发送到社区主线(可选)

因为我们的项目不够精美完善，还有待继续开发进行代码优化，所以暂未上传社区

**增量开发说明**：未发现往届开源作品，故未在他人作品基础上进行增量开发

## 17. 比赛心得与收获

### 17.1 心得体会

1. **团队协作的重要性**: 在整个项目开发过程中，我们深刻体会到了团队协作的力量。每个成员都发挥了自己的特长，相互配合，共同克服了许多困难。团队内部的沟通和协作，使得我们能够在有限的时间内高效地完成各项任务。
2. **系统化的项目管理**: 本次比赛对我们来说是一次非常宝贵的项目管理实践。从项目目标的设定、任务的分解，到进度的跟踪、风险的预判，我们逐步掌握了一套系统化的项目管理方法。这不仅提高了我们的工作效率，也增强了我们对项目整体把控的能力。
3. **技术积累与提升**: 通过本次项目开发，我们在Linux内核同步机制、并发控制、内核模块开发等方面的技术能力得到了显著提升。特别是在优先级继承链设计、死锁检测机制实现、内核数据结构（如红黑树、哈希表）应用、内核日志与调试、以及多线程/多核环境下的性能优化等方面，我们积累了丰富的实战经验。这些技术积累不仅提升了我们解决复杂系统级问题的能力，也为今后从事操作系统、内核开发等高端技术领域打下了坚实基础。
4. **面对挑战的勇气和韧性**: 在本次内核锁机制项目开发过程中，我们遇到了诸多技术难题和实现瓶颈。例如，如何实现递归的优先级继承链，如何高效检测和可视化死锁，如何保证多核环境下的数据一致性与高性能，以及如何设计健壮的测试用例覆盖极端并发场景。每一次遇到的挑战都促使我们不断查阅资料、分析源码、反复调试和优化方案。通过团队协作和坚持不懈的努力，我们不仅攻克了这些技术难关，也锻炼了面对复杂问题时的勇气和韧性，提升了独立思考和解决问题的能力。

### 17.2 比赛收获

1. **深刻理解了Linux内核锁机制的开发**: 在项目开发过程中，我们系统性地学习并实践了Linux内核中互斥锁、读写锁、信号量等多种同步原语的实现原理。通过查阅内核源码、分析调度与同步机制，我们不仅掌握了锁的基本用法，还深入理解了优先级继承、死锁检测、锁等待队列等高级特性。特别是在实现自定义rb_mutex时，我们亲自设计了数据结构、实现了递归优先级继承链和高效的死锁检测机制，全面体验了内核级锁开发的复杂性与严谨性。这一过程极大提升了我们对操作系统底层并发控制和实时性的理解，为后续深入内核开发打下了坚实基础。
2. **提升了实际动手能力**: 比赛过程中，我们不仅学习了很多理论知识，更重要的是将这些知识应用到了实际项目中。通过亲手实践，我们对这些技术有了更深刻的理解和体会。
3. **拓宽了技术视野**: 比赛中，我们接触到了许多前沿技术和工具，例如OpenEuler操作系统与4.19.325内核，Vscode远程连接服务器等。这些新知识和新技能拓宽了我们的技术视野，为我们今后的职业发展打下了坚实的基础。
4. **积累了宝贵的项目经验**: 通过这次比赛，我们积累了丰富的项目经验，从中学到了很多宝贵的教训和心得。这些经验不仅有助于我们在未来的项目中更好地应对各种挑战，也增强了我们的职业自信心。

------

## 18. 参考文献

1. https://gitee.com/EastNoMoney/linux-5.6/blob/master/Documentation/locking/rt-mutex-design.rst
2. [Utilization inversion and proxy execution](https://lwn.net/Articles/820575)
3. [CONFIG_RT_MUTEX_FULL](https://rt.wiki.kernel.org/index.php/Main_Page)
4. [Linux Futex PI](https://www.kernel.org/doc/Documentation/pi-futex.txt)

## 19. 附录

### 19.1 Openeuler系统安装与4.19.325内核更换

* #### 环境配置（基于Vmware Workstation 17.5及openEuler 20.04 SP4的环境配置）

  * **ISO镜像文件下载**

    在官网下载openEuler 20.04 SP4的镜像文件

    https://www.openeuler.openatom.cn/zh/download/archive/detail/?version=openEuler%2020.03%20LTS%20SP4

    选取Standard版本进行安装

  * **安装**

    安装链接参考这篇博客

    https://blog.csdn.net/2302_82189125/article/details/137759482

    注意选择linux版本建议选为 其他linux版本 4.x内核版本

  * **配置网卡**

    * **问题**

      在完成安装后使用yum指令进行相关的软件包下载，会提示无法解析域名

    * **问题分析**

      尝试`ping 8.8.8.8`，失败 网络未正常连接

    * **修复**

      关闭虚拟机，在vmware的虚拟机设置中确认虚拟机的相关设置是否正确

      ![image-20250624154847002](./img/image-20250624154847002.png)

      确定为NAT链接，且启动时链接选项被勾选。

      在终端输入指令 `ip link show`

      终端回显

      ```shell
       ens33: <BROADCAST,MULTICAST> mtu 1500 qdisc noop state DOWN mode DEFAULT group default qlen 1000
      ```

      可以看到state为DOWN，若你的不是，跳过这步

      终端输入指令`sudo ip link set ens33 up`来打开网卡

      使用`ip a`查看是否分配到ip

      在网卡下如ens33下是否有`inet xxx.xxx.xxx.xxx`的ip显示

      若没有，则需要启用DHCP，输入`sudo dhclient ens33`。

      再次进行ping测试，若成功则修复完成

    * ***（可选）*** 开启DHCP服务自动获取ip

      openEuler使用NetWorkManager管理网络

      使用`nmcli connection show`查看连接配置

      使用`nmcli connection modify "Wired connection 1" connection.autoconnect yes`开启该连接的自动连接

      使用`nmcli connection up "Wired connection 1"`启用网络连接

  * **安装图形界面**

    * 此处安装DDE桌面环境

      ```shell
      yum install dde
      ```

    * 设置以图形化方式启动系统

      ```shell
      systemctl set-default graphical.target
      ```

    * 重启系统

      ```shell
      reboot
      ```

  * **修改电源计划**

    * 修改电源熄屏时间

      ​	![image-20250624155420117](./img/image-20250624155420117.png)

  * **配置VSCODE ssh远程连接**

    * ifconfig查看ip信息

      在虚拟机的终端中输入指令`ifconfig`，若没有请安装`net-tools`软件包

      记录网卡的ip地址，即虚拟机的ip

      ![image-20250624155801123](./img/image-20250624155801123.png)	

    * 安装ssh服务并做注释修改

      在虚拟机上安装ssh服务`yum install openssh-server`

      打开`/etc/ssh/sshd_config`
      去掉这两条的注释

      ```c
      #Port 22
      ···
      #PubkeyAuthentication
      ```

    * 重新启动ssh服务

      ```shell
      systemctl restart sshd
      ```

    * powershell连接到虚拟机

      在主机的powershell中尝试用`ssh "username"@ipaddress`连接到虚拟机，出现以下终端画面表示成功

      ![image-20250624160121385](./img/image-20250624160121385.png)	

    * 配置vscode

      下载remote ssh插件，已下载则跳过，在远程连接选项中打开ssh的配置文件

      ![image-20250624160252197](./img/image-20250624160252197.png)修改hostname，此处identifyfile先不填，在下一步配置ssh密钥中再添加

    * 配置vscode报错

      ![image-20250624160317673](./img/image-20250624160317673.png)

    * 报错解决

      ```shell
      vim /etc/ssh/sshd_config
      ```

      去掉注释

      ```c
      #AllowTcpForwarding yes
      ```

      重启ssh服务

      ```shell
      systemctl restart sshd
      ```

    * 连接VSCODE

      出现如下画面，即右上角出现install时，连接成功，点击加号打开新终端

      ![image-20250624160529816](./img/image-20250624160529816.png)出现如下图片连接成功

      ![image-20250624160545676](./img/image-20250624160545676.png)如果还遇到其他错误，则可以CTRL+SHIFT+U查看输出，进行报错解决	

    * 配置免密登录

      在windows的powershell中输入`ssh -keygen -t rsa`,之后一路回车，生成密钥

      ![](./img/image-20250624160710362.png)完成后将该目录下的`id_rsa.pub`中的内容复制到虚拟机的/root/.ssh目录下，建议在vscode的终端中进行该步骤操作，可直接复制

      ![](./img/image-20250624160724152.png)	
      加入私钥路径，配置完成

* #### 4.19.325内核编译及安装

  * 查看当前内核版本

    ![](./img/image-20250624160951945.png)	

    为OE官方发布的内核，这里需要替换成linux标准内核

  * 下载相关包

    ```shell
    yum install -y gcc gcc-c++ make cmake unzip zlib-devel libffi-devel openssl-devel pciutils net-tools sqlite-devel lapack-devel openblas-devel gcc-gfortran ncurses-devel bison m4 flex bc
    sudo dnf install elfutils-libelf-devel ncurses-devel openssl-devel bc flex bison perl wget git gcc make dracut
    ```

  * 解压内核文件

    `tar -xvf linux-4.19.325.tar.xz`对内核文件进行解压

  * 配置编译选项

    进入解压后的目录，输入`make menuconfig`进行编译配置

  * 编译内核并构建

    ```shell
    make -j$(nproc) && make modules_install && make install
    
    update-grub  # 如果使用 grub
    
    reboot
    ```

    报错

    ```shell
    Cannot generate ORC metadata for CONFIG_UNWINDER_ORC=y, please install libelf-dev, libelf-devel or elfutils-libelf-devel
    ```

    解决

    ```shell
    sudo yum install elfutils-libelf-devel
    ```

    报错

    ```shell
    Error! Bad return status for module build on kernel: 4.19.325 (x86_64)
    
    Consult /var/lib/dkms/kmod-kvdo/6.2.2.24-10/build/make.log for more information
    ```

    这是 DKMS（动态内核模块支持）尝试为 kmod-kvdo 构建模块失败 所导致的错误，它 不会影响你正常安装和使用编译后的内核本身，但为了保持系统干净或避免未来警告，你可以按以下方法处理

    解决

    卸载kvdo

    ```shell
    sudo dnf remove kmod-kvdo kvdo
    ```

  * 生成 initramfs 文件

    ```shell
    sudo dracut -f /boot/initramfs-4.19.325.img 4.19.325
    ```

  * 更新grub引导项

    ```shell
    sudo grub2-mkconfig -o /boot/grub2/grub.cfg
    ```

  * 重启虚拟机并验证

    ```shell
    sudo reboot
    uname -r
    ```

    ![](./img/image-20250624161643708.png)	

​	

### 19.2 内核锁优先级机制实现研究(rtmutex)

#### 19.2.1 双红黑树的数据结构

* 红黑树在 rt_mutex 中的作用

  * 目的：高效管理所有等待同一把 rt_mutex 的任务（waiter），并且能快速找到优先级最高的等待者
  * 优势：红黑树是一种自平衡二叉查找树，插入、删除、查找的时间复杂度都是 O(logN)，比链表在大量等待者时更高效
  * 补充：链表参考文档 [链表实现](envr/rtmutex之链表实现.md)

* 相关结构体

  * **struct rb_root_cached**

    ```c
    struct rb_root_cached {
    
      struct rb_root rb_root;
    
      struct rb_node *rb_leftmost;
    
    };
    
    - rb_root：红黑树的根节点。
    
    - rb_leftmost：指向树中最左侧的节点（即优先级最高的 waiter），便于快速唤醒。
    ```

  * **struct rt_mutex**

    ```c
    struct rt_mutex {
    
      raw_spinlock_t   wait_lock;
    
      struct rb_root_cached waiters; *// 红黑树*
    
      struct task_struct *owner;
    
      *// ...*
    
    };
    ```

  * **struct rt_mutex_waiter**

    ```c
    struct rt_mutex_waiter {
    
      struct rb_node   tree_entry;   *// 用于插入到 rt_mutex 的 waiters 红黑树*
    
      struct rb_node   pi_tree_entry;  *// 用于插入到 owner task 的 pi_waiters 红黑树*
    
      struct task_struct *task;
    
      *// ...*
    
    };
    ```

* 红黑树的插入/删除/查找流程

  * **插入**

    - 当一个 task 需要等待某个 rt_mutex 时，会创建一个 rt_mutex_waiter
    - 该 waiter 的 tree_entry 作为节点，按优先级插入到 rt_mutex 的 waiters 红黑树
    - 插入时会维护红黑树的平衡性，并更新 rb_leftmost 指针

  * **删除**

    * 当锁 owner 释放锁时，需要唤醒优先级最高的 waiter
    * 通过 rb_leftmost 快速找到最左节点（最高优先级 waiter），将其从红黑树中删除

    * 删除后红黑树自动调整，rb_leftmost 也会被更新

  * **查找**

    * 查找优先级最高的 waiter 只需访问 rb_leftmost，时间复杂度 O(1)。

    * 其他查找操作（如按优先级查找某个 waiter）为 O(logN)。

      ![](./img/image-20250624192845349.png)	

  * 红黑树结构体成员讲解

    * **struct rb_root / struct rb_root_cached**

      定义在 include/linux/rbtree.h：

      ```c
      struct rb_root {
      
        struct rb_node *rb_node;
      
      };
      
      struct rb_root_cached {
      
        struct rb_root rb_root;
      
        struct rb_node *rb_leftmost;
      
      };
      ```

      - rb_node：红黑树的根节点。

      - rb_leftmost：指向树中最左侧的节点（通常是优先级最高的 waiter），便于快速查找。

    * **struct rb_node**

      ```c
      struct rb_node {
      
        unsigned long __rb_parent_color;
      
        struct rb_node *rb_right;
      
        struct rb_node *rb_left;
      
      };
      ```

      - *rb_parent_color：父节点指针和颜色信息（红/黑），用位操作节省空间。*

      - rb_right：右子节点指针。

      - rb_left：左子节点指针。

      每个 rt_mutex_waiter 结构体中都有一个 rb_node 成员（如 tree_entry 或 pi_tree_entry），用于插入到红黑树中。

#### 19.2.2 rtmutex核心函数

* rt_mutex_lock()

  ```c
  void __sched rt_mutex_lock(struct rt_mutex *lock)
  {
  	__rt_mutex_lock(lock, 0);
  }
  EXPORT_SYMBOL_GPL(rt_mutex_lock);
  
  static inline void __rt_mutex_lock(struct rt_mutex *lock, unsigned int subclass)
  {
  	rt_mutex_lock_state(lock, subclass, TASK_UNINTERRUPTIBLE);
  }
  
  static inline int __sched rt_mutex_lock_state(struct rt_mutex *lock,
  					      unsigned int subclass, int state)
  {
  	int ret;
  
  	mutex_acquire(&lock->dep_map, subclass, 0, _RET_IP_);
  	ret = __rt_mutex_lock_state(lock, state);
  	if (ret)
  		mutex_release(&lock->dep_map, 1, _RET_IP_);
  	return ret;
  }
  
  int __sched __rt_mutex_lock_state(struct rt_mutex *lock, int state)
  {
  	might_sleep();
  	return rt_mutex_fastlock(lock, state, NULL, rt_mutex_slowlock);
  }
  ```

  主流程：最终调用 rt_mutex_fastlock()，如果加锁失败则进入 rt_mutex_slowlock() 慢路径

* rt_mutex_unlock()

  ```c
  static void
  rt_mutex_enqueue(struct rt_mutex *lock, struct rt_mutex_waiter *waiter)
  {
  	struct rb_node **link = &lock->waiters.rb_root.rb_node;
  	struct rb_node *parent = NULL;
  	struct rt_mutex_waiter *entry;
  	bool leftmost = true;
  
  	while (*link) {
  		parent = *link;
  		entry = rb_entry(parent, struct rt_mutex_waiter, tree_entry);
  		if (rt_mutex_waiter_less(waiter, entry)) {
  			link = &parent->rb_left;
  		} else {
  			link = &parent->rb_right;
  			leftmost = false;
  		}
  	}
  
  	rb_link_node(&waiter->tree_entry, parent, link);
  	rb_insert_color_cached(&waiter->tree_entry, &lock->waiters, leftmost);
  }
  
  static void
  rt_mutex_dequeue(struct rt_mutex *lock, struct rt_mutex_waiter *waiter)
  {
  	if (RB_EMPTY_NODE(&waiter->tree_entry))
  		return;
  
  	rb_erase_cached(&waiter->tree_entry, &lock->waiters);
  	RB_CLEAR_NODE(&waiter->tree_entry);
  }
  ```

  将 waiter 插入/移除到 rt_mutex 的等待队列（红黑树）

* rt_mutex_enqueue() 和 rt_mutex_dequeue()

  ```c
  static int rt_mutex_adjust_prio_chain(struct task_struct *task,
  				      enum rtmutex_chainwalk chwalk,
  				      struct rt_mutex *orig_lock,
  				      struct rt_mutex *next_lock,
  				      struct rt_mutex_waiter *orig_waiter,
  				      struct task_struct *top_task)
  {
  	// ... 代码较长，已在前面详细展开 ...
  	// 递归遍历优先级继承链，提升 owner 及其上游 owner 的优先级
  }
  ```

  递归调整优先级继承链，处理多级优先级反转

* rt_mutex_setprio()

  ```c
  static void rt_mutex_setprio(struct task_struct *p, struct task_struct *pi_task)
  {
  	// 主要用于设置任务的优先级，通常在优先级继承时调用
  	// 代码在 sched/core.c 或 sched/rt.c 中实现
  }
  ```

  设置任务的优先级，配合优先级继承

* 与调度器、task_struct 的交互

  - 唤醒：rt_mutex_wake_waiter() 调用 wake_up_process() 唤醒等待者。

  - 优先级提升/恢复：rt_mutex_adjust_prio()、rt_mutex_setprio() 调用调度器相关接口，提升/恢复 owner 的优先级。

  - task_struct 关联：pi_waiters 记录所有等待该任务释放锁的 waiter，pi_blocked_on 指向当前任务正在等待的 waiter。

#### 19.2.3 rtmutex继承链实现验证

<div style="text-align:center">
 <img src="./img/rt继承证真.png" alt="图示" width="700">
 <br>
 <em>图 19.2.3 rtmutex继承链</em>
</div> 	

#### 19.2.4 分析现有mutex、rwmutex以及rwsem的锁或信号量特性

 **mutex**

* **核心特性**
  * **独占访问**：同一时刻仅允许一个线程持有锁，严格互斥
  * **休眠机制**：竞争失败时线程进入睡眠状态，由内核调度器管理唤醒，避免忙等待
  * **优先级继承**：支持优先级继承，防止低优先级线程持有锁时导致高优先级线程阻塞（优先级反转问题）
  
* **三级路径优化**
  * **快速路径**：无竞争时通过原子操作（`cmpxchg`）直接获取锁
  * **中速路径（乐观自旋）**：基于 MCS 锁实现自旋等待，减少上下文切换开销
  * **慢速路径**：竞争激烈时休眠并加入等待队列

**rwmutex**

* **核心特性**
  * **读写分离**：
    * **读锁（RLock）**：允许多个线程并发读，无互斥
    * **写锁（Lock）**：独占模式，阻塞所有读写操作
  
  * **公平性策略**：
    * **读者优先**：默认模式，可能引致写者饥饿
    * **写者优先**：Linux 4.16+ 支持 `RWSEM_WRITER_BIAS`，减少写者等待时间
  
* **性能优化**
  * **乐观自旋（OSQ）**：
    * 读多写少时，读者通过 MCS 队列自旋等待，减少休眠
    * 写者自旋受限（因需等待所有读者退出）
  
  * **非自旋标记（NONSPINNABLE）**：
    * 读者过多或等待超时时标记锁为不可自旋，强制进入休眠路径

**rwsem**

* **与 RWMutex 的差异**

  * **信号量语义**：`rwsem` 是**可睡眠的读写锁**，而 `rwlock`（自旋锁）仅适用于短临界区

  * **数据结构**：

    ```c
    struct rw_semaphore {
        atomic_long_t count;    // 分字段：读者数 + 写者标志
        atomic_long_t owner;   // 写者持有时的任务指针
        raw_spinlock_t wait_lock;
        struct list_head wait_list;  // 等待队列
    }[2](@ref)。
        
    count 按位划分：低比特标识写者（RWSEM_FLAG_WAITERS），高位记录读者数量
    ```

  **关键机制**

  * **批量唤醒**：释放读锁时，一次性唤醒等待队列中所有读者（即使队列中有写者插队）
  * **锁传递（Handoff）**：写者释放时若检测到等待队列，直接将锁传递给队首任务（通过 `MUTEX_FLAG_HANDOFF`）
  * **中断处理**：支持 `down_read_interruptible()`，允许睡眠期间响应信号
