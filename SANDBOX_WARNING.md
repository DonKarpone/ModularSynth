# Предупреждение Sandbox

## Проблема
При сборке проекта появляется предупреждение:
```
Sandbox: ditto(75566) deny(1) file-read-data /Users/.../NewProject.component
```

## Причина
Скрипт сборки пытается автоматически установить Audio Unit плагин в `~/Library/Audio/Plug-Ins/Components/`, но приложение работает в sandbox режиме и не имеет доступа к этой директории.

## Решение

### Вариант 1: Игнорировать (для Standalone)
Это предупреждение **не критично** для Standalone приложения. Приложение должно работать нормально.

### Вариант 2: Отключить автоматическую установку плагинов
В Xcode можно отключить скрипт, который копирует плагины:
1. Откройте проект в Xcode
2. Выберите target "ModularSynthOSX - Standalone Plugin"
3. Перейдите в "Build Phases"
4. Найдите скрипт "Copy AU Plugin" и отключите его (или удалите)

### Вариант 3: Установить плагины вручную
После сборки можно вручную скопировать плагины:
```bash
# Audio Unit
cp -R Builds/MacOSX/build/Debug/NewProject.component ~/Library/Audio/Plug-Ins/Components/

# VST3 (если собран)
cp -R Builds/MacOSX/build/Debug/NewProject.vst3 ~/Library/Audio/Plug-Ins/VST3/
```

## Важно
Standalone приложение (`NewProject.app`) работает независимо от этого предупреждения и не требует установки плагинов.
