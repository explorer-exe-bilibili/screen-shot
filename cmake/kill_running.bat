@echo off
setlocal
:: 进程不存在时 taskkill 返回 128，显式吞掉，避免阻塞构建
taskkill /F /T /IM screen-shot.exe >nul 2>&1
exit /b 0