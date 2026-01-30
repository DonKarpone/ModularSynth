#!/bin/bash
# Скрипт для добавления файлов Oscillator в Xcode проект
# ВНИМАНИЕ: Это временное решение. Лучше использовать Projucer для перегенерации проекта.

echo "Для правильной работы проекта необходимо:"
echo "1. Откройте файл NewProject.jucer в Projucer (вручную)"
echo "2. Нажмите Cmd+S (Save Project)"
echo "3. Projucer автоматически перегенерирует Xcode проект"
echo ""
echo "Или откройте проект в Xcode и добавьте файлы Oscillator.cpp и Oscillator.h вручную:"
echo "- Перетащите файлы из Source/ в группу Source в Xcode"
echo "- Убедитесь, что они добавлены в target 'NewProject'"
