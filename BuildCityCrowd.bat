@echo off
setlocal
REM CityCrowd Windows UE5.8 一键构建入口
REM 双击本文件即可：清理旧中间产物、生成VS项目、构建CityCrowdEditor。
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\build_windows_ue58.ps1" -Clean
set BUILD_RESULT=%ERRORLEVEL%
echo.
if not "%BUILD_RESULT%"=="0" (
    echo 构建失败。完整日志位于 CityCrowd\Saved\BuildLogs\CityCrowdEditor-Win64.log
) else (
    echo 构建成功。现在可双击 CityCrowd\CityCrowd.uproject 打开编辑器。
)
pause
exit /b %BUILD_RESULT%
