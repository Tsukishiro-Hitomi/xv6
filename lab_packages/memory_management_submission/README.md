# 内存管理实验提交材料

本包包含实验三内存管理的三个实验：

- `experiment1/`：页表区间审计与 `vmquery`
- `experiment2/`：按需分配、`vmreserve`、`vmdiscard` 和内核拷贝
- `experiment3/`：COW、引用计数和隔离验证

每个实验目录包含报告 PDF、报告源码、测试源码、运行日志，以及 `source/` 下的独立源码快照。`source/` 目录还提供合并补丁，便于核对实现。

报告源码使用 XeLaTeX 编译；测试源码复制到 `user/` 并加入 `UPROGS` 后即可编译进 xv6 镜像。
