@echo off
chcp 65001 >nul
cd /d "%~dp0\host_pc"
echo ???? TsukiWatch ??? Demo ??...
"C:\Users\SuYanPei\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" -m tsukiwatch_pc.app --demo
pause