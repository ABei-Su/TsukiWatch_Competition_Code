# 更新记录

## 2026-12-22

- 修复上位机收到未知类型帧时中断接收的问题。原帧格式及已知类型保持不变。
- 在 host_pc 目录运行 `python -m unittest discover -s tests` 可检查分包、未知类型、CRC 错误与长度边界。
