# 实验四 · 第一题　文件系统资源统计

在 xv6 中实现 `int fsinfo(struct fsinfo *info)`，让用户程序查询根文件系统的数据块与 inode 使用情况。本次测试使用 `fsinfo-lab` 分支的 `74a718c`，基于原版 xv6 的 `de247db`。

## 实现

用户程序 [user/fsinfo.c](../../../user/fsinfo.c) 调用 `fsinfo()`，打印四项指标并检查空闲数是否超过总数。用户态和内核共用 [kernel/fsinfo.h](../../../kernel/fsinfo.h) 中的结构体。

`user/usys.pl` 生成系统调用入口，`kernel/syscall.c` 将编号 22 分发给 [sys_fsinfo()](../../../kernel/sysfile.c)。它通过 `argaddr()` 取得用户地址，调用 [getfsinfo()](../../../kernel/fs.c) 收集数据，最后由 `copyout()` 将结果写入用户空间。成功返回 0，无法写入时返回 -1。

| 指标 | 字段 | 统计方法 |
| --- | --- | --- |
| 数据块总数 | `total_blocks` | 读取超级块的 `sb.nblocks` |
| 空闲数据块数 | `free_blocks` | 通过 `BBLOCK` 定位位图，只统计块号区间 `[sb.size - sb.nblocks, sb.size)` 内为 0 的位 |
| 可分配 inode 总数 | `total_inodes` | 从 `sb.ninodes` 中扣除保留的 0 号 inode |
| 空闲 inode 数 | `free_inodes` | 通过 `IBLOCK` 定位磁盘 inode 表，统计编号 1 至 `sb.ninodes - 1` 中 `type == 0` 的记录 |

扫描时每个缓冲块只读取一次，读取后立即调用 `brelse()`。统计过程不会修改文件系统。由于各块分别加锁，其他进程同时写入时，四项统计可能来自稍有差异的时刻。

## 运行与验证

在仓库根目录执行 `make qemu`，进入 xv6 shell 后依次执行以下命令。测试开始时根目录中没有 `fstest`。

```sh
fsinfo
echo hello > fstest
fsinfo
rm fstest
fsinfo
```

| 阶段 | 数据块总数 | 空闲数据块 | 可分配 inode | 空闲 inode |
| --- | ---: | ---: | ---: | ---: |
| 初始状态 | 1954 | 1171 | 199 | 179 |
| 创建并写入 | 1954 | 1170 | 199 | 178 |
| 删除文件 | 1954 | 1171 | 199 | 179 |

本次镜像共 2000 块，启动块、超级块、日志区、inode 区和位图分别占 1、1、30、13 和 1 块，剩余 1954 个数据块。镜像共有 200 个 inode 槽位，扣除 0 号后可分配 199 个。

`echo` 写入的内容连同换行符共 6 字节，能放入一个 1024 字节的数据块。根目录已有可用目录项，因此本次创建只消耗一个 inode 和一个数据块。删除时文件已关闭，最后一个目录项被移除，两项空闲数均恢复初值。每个阶段的四项输出均与直接读取 `fs.img` 的统计结果一致。

## 运行记录

[完整终端日志](fsinfo.log) 与以下三张截图来自同一次 QEMU 会话。

### 初始状态

![首次查询文件系统资源](01-initial.png)

### 创建并写入文件

![创建 fstest 后空闲数据块与 inode 各减少一个](02-created.png)

### 删除文件

![删除 fstest 后空闲数据块与 inode 均恢复](03-deleted.png)
