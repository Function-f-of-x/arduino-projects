@echo off
chcp 65001 >nul

set /p projectName="Введите название нового STMxESP проекта: "
set "projectName=%projectName: =_%"
set "scriptDir=%~dp0"
set "templateDir=%scriptDir%STMxESP"
set "sketchesDir=%scriptDir%..\!Sketches\STMxESP"
set "targetDir=%sketchesDir%\%projectName%"

if exist "%targetDir%" (
    echo.
    echo Ошибка: папка %projectName% уже существует!
    echo.
    pause
    exit /b
)

xcopy "%templateDir%" "%targetDir%\" /E /I /Q

code "%targetDir%\ESP"
code "%targetDir%\STM"

echo.
echo Проект %projectName% создан и открыт в VS Code!
echo.
pause@echo off 