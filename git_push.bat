@echo off
chcp 65001>nul
echo ============= Git快速备份 =============
git add .
git diff --cached --quiet
if %errorlevel% equ 0 (
    echo ✅无文件变更，退出
    pause
    exit /b 0
)

set "ct=%date% %time%"
set "ct=%ct::=.%"
git commit -m "auto save %ct%"
if %errorlevel% neq 0 (
    echo ❌commit提交失败
    pause
    exit /b 1
)

echo 正在推送远程仓库...
git push
if %errorlevel% equ 0 (
    echo ✅上传成功！
) else (
    echo ❌上传推送失败！网络问题或者远程仓库错误。
    echo 【注意】代码已经保存在本地，网络好之后重新运行本脚本即可推送。
)

pause
