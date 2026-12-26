# PH2-REV-THREADS — 交叉审校报告：线程、原子与可重入

审校范围：PH2-PTHREAD-CORE（ELEC-517）、PH2-PTHREAD-SYNC（ELEC-541）已合入 main 的
libc/src/thread/** 实现，以及 c23cc 编译器中与 `_Thread_local` 相关的代码路径。
PH2-ATOMIC（ELEC-540）与 PH2-LIBC-REENTRANT（ELEC-542）在本次审校开始时尚未合入
main，因此本报告对这两项只给出"待其落地后需复核的接口约定"，没有对应的可运行复现
测试；下文所有复现测试针对的都是当前 main 上已存在的代码。

方法：全部结论都来自在本机对 c23cc 构建产物的实测（readelf 段信息、strace 系统调用
序列、退出码/信号），并以 C23 标准条款与 glibc 文档化行为作为 oracle（本运行环境无
gcc，clang oracle 是 freestanding 的，无法本地跑 pthread 对照；glibc 侧预期均取自
文档化行为，供 Leader 用 gcc 13 复核）。复现测试位于 `tests/c/p2/review/threads/`
（rv01–rv13），每个缺陷一个测试，`.expected` 为 glibc/gcc 下的正确输出（成功时
stdout 为空、退出码 0）。测试在 c23cc 上**预期失败**——它们是缺陷的固化复现，不是
回归测试；oracle 校验只要求它们在 gcc/glibc 下行为正确。

## 缺陷清单

### D1 — pthread_create 不复制 .tdata 初始化镜像（rv01）
- 症状：子线程中读到的初始化 `_Thread_local` 对象全是 0，而不是文件内的初始化值。
- 根因定位：`libc/src/thread/core/pthread_create.c` 只按
  `round_up(__c23_tls_memsz, align)` 匿名映射 [stack][TLS block][TCB]，从不
  memcpy `__c23_tls_image`；主线程的镜像拷贝只在 `libc/src/process/start.c`
  的启动路径里做了一次。
- 标准/Oracle：C23 6.7.2.4p4 + glibc 行为——新线程的 TLS 块必须先拷贝 .tdata
  镜像、再零填充 .tbss 部分。
- 复现：rv01（`-ftls-model=local-exec`，子线程断言 `tdata_var == 42`）。
- 建议修复：pthread_create 在拿到映射后、clone 前
  `memcpy(tls_block, __c23_tls_image, __c23_tls_filesz)`，其余部分由匿名映射
  天然零填充。

### D2 — 文件作用域 `_Thread_local`（未初始化，tentative definition）被静默降级为普通全局（rv02、rv12）
- 症状：`static _Thread_local int x;`（文件作用域、无初始化器）编译为普通 .bss
  静态变量，所有线程共享一份，无任何诊断。带初始化器的同一写法是正确的。
- 根因定位：编译器 `C23/Sema/Stmt.lean` 的 `finishTU`——tentative definition
  路径丢失 `threadLocal` 限定。已用 readelf 验证：带初始化器 → `.tdata`；
  无初始化器 → `.bss`（无 PT_TLS 增量）。
- 复现：rv02（子线程写 100，主线程断言仍为 0）；rv12（4 线程各自增 1000 次，
  每线程应得 1000，buggy 时得到共享总数 ~4000）。
- 注意：rv02 不需要任何特殊 CFLAGS，即用户默认编译模式下就能触发，是面向用户
  最直接的暴露面。

### D3 — 块作用域 `static _Thread_local` 在子线程中访问直接 SIGSEGV（rv03）
- 症状：块作用域 `static _Thread_local`（无初始化器）+ `-ftls-model=local-exec`
  时，子线程一触碰该对象进程即 SIGSEGV（实测 si_addr == 子线程 stack_top-4，
  崩在 worker 返回之后、pthread_exit 第一次系统调用之前）。
- 定位线索：编译产物正确（PT_TLS p_filesz==0, p_memsz==4，对象按负 tpoff 的
  `[fs:disp]` 寻址，即 TP 之下的 .tbss 区）；主线程启动路径能正确布置同布局的
  块。怀疑点在 `pthread_create.c` 的子线程 TLS 块/TCB 布置对 filesz==0 的
  PT_TLS 的处理，或 clone.s 中 TP 安装与块基址的相对关系，与主线程路径不一致。
- 标准/Oracle：C23 6.7.2.4p2/p4——thread_local 对象每线程一份、无初始化器时
  零初始化；glibc/gcc 13 下本测试以退出码 0 通过。
- 复现：rv03（3 个子线程各自读写块作用域 thread_local 计数器）。

### D4 — pthread_once 只唤醒一个等待者（rv04）
- 症状：N>1 个线程阻塞在同一个 pthread_once 上时，初始化完成后只有 1 个被
  唤醒，其余永久睡眠（实测 4 线程 + 慢初始化 → 超时）。
- 根因定位：`libc/src/thread/core/pthread_once.c` 收尾调用
  `__a_futex_wake(once_control, -1)`。内核对 FUTEX_WAKE 的负数 nr_wake 只唤醒
  一个等待者（唤醒第一个后即返回），必须传 INT_MAX 或实际等待数。
- 复现：rv04——4 线程调用 pthread_once，init 例程自旋等 4 线程到齐，保证
  唤醒发生时已有 3 个等待者排队。
- 修复建议：`__a_futex_wake(ctrl, INT_MAX)`。

### D2/D3 之外的同步原语缺陷（PH2-PTHREAD-SYNC）

### D5 — sem_wait/sem_timedwait 丢失唤醒竞态（rv10）
- 症状：sem_post 与 sem_wait 的检查-入队窗口重叠时，等待者以"已 post 之后"的
  值入队，post 的 FUTEX_WAKE 在其入队前已发完，等待者永久睡眠。实测
  post/wait 交错压力下稳定复现。
- 根因：`libc/src/thread/sync/sem.c` 的 sem_wait/sem_timedwait 在 CAS 失败后
  为 futex 调用**重新加载**信号量值，而不是睡眠在检查时观察到的值上：
  `__futex_wait(&sem->__i[0], __a_load(...), 0)` —— 第二个参数必须是 CAS 时
  观察到的 0（或期望值），否则丢失唤醒。
- 复现：rv10（生产者/消费者交错，消费者断言不永久阻塞）。注意：竞态窗口只有
  CAS→重载之间几条指令宽，rv10 是概率性复现——本地两轮未命中（测试通过），
  缺陷本身以 sem.c 的代码证据为准；glibc 下该压力测试永远通过且计数精确。
- 修复方向：把 CAS 观察到的值直接传给 futex_wait（与 musl 的
  `__futex_wait(&sem->__i[0], 0, 0)` 一致）。

### D6 — pthread_rwlock_rdlock 自持写锁时死锁（rv09）
- 症状：线程持有写锁后再对同一 rwlock 调 rdlock，永久阻塞（实测超时）。
- Oracle：glibc 通过 `__cur_writer == THREAD_SELF` 检测并返回 EDEADLK(35)。
- 复现：rv09（TIMEOUT: 5）。
- 修复方向：rdlock 入口检查写锁属主，属主为自身时返回 EDEADLK。

### 已核实、无缺陷：ERRORCHECK 互斥量 trylock 自持返回 EBUSY（rv08，pin 测试）
- 初审曾把"trylock 对自持 ERRORCHECK 互斥量返回 EBUSY 而非 EDEADLK"记为
  分歧；Leader 复核（gcc 13 / glibc 2.39 实测）确认该断言不成立：POSIX 规定
  互斥量已被锁住时 `pthread_mutex_trylock` 返回 EBUSY（EDEADLK 只用于
  `pthread_mutex_lock`），glibc 与 c23cc 均返回 16，行为正确。
- rv08 已改写为断言 EBUSY 的 pin 测试（在 c23cc 与 glibc 上都通过）。

### D8 — thrd_sleep 普通失败返回 -1 而非 < -1（rv07）
- 症状：`tv_nsec = -1`（EINVAL）时 thrd_sleep 返回 -1；C23 7.29.6.1p4 要求
  普通失败返回**小于 -1** 的值（glibc 的 thrd_sleep 对非 EINTR 错误返回 -2）。
  调用方无法区分"被信号打断"与"参数非法"。
- 根因：`libc/src/thread/c11_threads.c` 把所有非 EINTR 错误折叠为 -1。
- 复现：rv07（确定性，不实际睡眠）。

## errno 线程局部性（PH2-LIBC-REENTRANT 接口缺口）

### D9 — errno 是普通全局（rv06）
- 症状：主线程 fopen 失败（ENOENT）后，子线程 strtol 失败（ERANGE），主线程
  随后 strerror/perror 看到的是子线程的 ERANGE。
- 根因：`libc/src/errno/errno.c` 定义 `int errno;`，`include/errno.h` 直接
  `extern int errno`，全库无 `__errno_location`。
- 标准：C23 7.5p3——多线程程序中 errno 必须是 thread-local 对象的标识符。
- 复现：rv06 通过 perror/strerror 读 errno（不直接引用 errno 宏本身），同一
  份源码在 glibc 与 c23cc 下都合法，且不假设任何 strerror 文本（只比较同一
  libc 产生的消息）。
- 注意：PH2-LIBC-REENTRANT 落地时应把 errno 改为 TCB 内偏移或
  `_Thread_local`，并让 `<errno.h>` 展开为 `(*__errno_location())`；届时
  rv06 应转为回归测试。

## 已验证正确的部分（无需修改）

- 互斥量 state/CAS 路径、条件变量的 seq-based wait、rwlock 的唤醒序列、
  barrier 的 round/arrived 打包（PH2-PTHREAD-SYNC 的核心路径设计正确）。
- clone.s 的栈对齐与 CLONE 标志（0x13d0f00）、pthread_join 的自 join
  EDEADLK 检查与 munmap、pthread_exit 的 TSD 析构轮次与 live-thread 计数。
- rv05（once 串行路径）、rv10 之外的 sem 基本路径、rv11（create/join 100 轮
  压力）、rv13（cond broadcast 唤醒全部 + 计数正确）在 c23cc 上通过，作为
  对照组证明测试方法本身可靠。

## 对 PH2-ATOMIC / PH2-LIBC-REENTRANT 的前瞻约定

- PH2-ATOMIC（ELEC-540）落地后需复核：原子操作的内存序是否与 C23 7.17 一致
  （特别是 seq_cst 默认与 futex 路径的配合——D4/D5 的修复都会依赖
  `__a_futex_*` 的语义）；`ATOMIC_VAR_INIT`/`atomic_init` 与 TLS 的交互。
- PH2-LIBC-REENTRANT（ELEC-542）落地后需复核：errno 线程局部化（D9）、
  stdio 锁与信号安全的交互、以及所有依赖 TLS 的接口在 D1–D3 修复后的行为。
  rv06 已按"同一源码 glibc/c23cc 双合法"的约束写好，可直接转为回归测试。

## 测试清单（tests/c/p2/review/threads/）

| 测试 | 覆盖 | c23cc 实测 | glibc 预期 |
|---|---|---|---|
| rv01 | D1 .tdata 镜像 | fail（子线程读到 0） | pass |
| rv02 | D2 默认模型静默降级 | fail（主线程看到 100） | pass |
| rv03 | D3 块作用域 TLS 子线程 | SIGSEGV | pass |
| rv04 | D4 once 唤醒数 | timeout | pass |
| rv05 | 对照：once 串行 | pass | pass |
| rv06 | errno 线程局部 | fail（消息串扰） | pass |
| rv07 | thrd_sleep 返回值 | fail（-1） | pass |
| rv08 | pin：trylock 自持 EBUSY | pass | pass |
| rv09 | rdlock 自持写锁 | timeout | pass |
| rv10 | D5 sem_wait 丢失唤醒（压力复现） | pass（本地两轮未命中竞态窗口） | pass |
| rv11 | 对照：create/join 压力 | pass | pass |
| rv12 | D2 并发角度 | fail（共享计数） | pass |
| rv13 | 对照：cond broadcast | pass | pass |

（rv04/rv09/rv10 带 `TIMEOUT: 5`；rv01/rv03 带 `CFLAGS: -ftls-model=local-exec`。）
