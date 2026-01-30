# Инструкции по сборке после добавления новых файлов

После добавления новых исходных файлов (Oscillator.h/cpp) в проект, необходимо перегенерировать Xcode проект:

## Вариант 1: Использование Projucer (рекомендуется)

1. Откройте файл `NewProject.jucer` в Projucer
2. Нажмите "Save Project" (или Cmd+S)
3. Projucer автоматически перегенерирует Xcode проект с новыми файлами
4. Соберите проект в Xcode или через xcodebuild

## Вариант 2: Использование CMake

Если вы используете CMake для сборки, файлы уже добавлены в CMakeLists.txt:

```bash
cmake -B build -G Xcode -DJUCE_DIR=/path/to/juce/modules
cmake --build build --config Debug
```

## Текущий статус

Файлы `Oscillator.h` и `Oscillator.cpp` уже добавлены в:
- ✅ `NewProject.jucer` 
- ✅ `CMakeLists.txt`
- ❌ Xcode проект (требуется регенерация через Projucer)

После регенерации проекта через Projucer, сборка должна пройти успешно.
