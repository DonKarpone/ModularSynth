# ModularSynth

Полифонический модульный синтезатор для macOS в стиле Minimoog, построенный на JUCE.

## Требования

- macOS (10.15 или новее)
- CMake 3.22 или новее
- Xcode с поддержкой C++17
- JUCE (последняя стабильная версия)

## Логика работы синтезатора

### Цепочка звука (signal flow)

1. **Осцилляторы** — три VCO (Osc 1, Osc 2, Osc 3) с выбором формы волны (Sine, Saw, Square, Triangle, Mixed), диапазоном (32′–2′) и частотой/детюном. Осциллятор 1 дополнительно имеет тумблер **SYNC** (сброс фазы при note-on) и не имеет отдельной ручки частоты в UI.
2. **Смешивание** — уровни Osc 2, Osc 3, суб-осциллятора (Noise/Sub) и общая амплитуда (VOL) задаются в блоке **MIXER**.
3. **Огибающая (ADSR)** — атака, спад, сустейн (и фиксированный release) управляют амплитудой ноты и (через **CONTOUR**) модулируют фильтр.
4. **Фильтр** — один Low-Pass фильтр с частотой среза (**CUTOFF**), резонансом (**EMPHASIS**) и глубиной модуляции огибающей (**Amount of Contour**). Фильтр обрабатывает суммарный сигнал голосов.
5. **Выход** — громкость задаётся ручкой **VOLUME** в секции Output; применяется Master Volume и мягкое ограничение (tanh).

### Управление высотой тона

- **TUNE** (CONTROLLERS) — сдвиг высоты осциллятора 1 в полутонах.
- **Pitch Bend** — колесо BEND (± полутоны; диапазон задаётся ручкой **RANGE** 2–24 полутона). Колесо возвращается в центр при отпускании.
- **Mod Wheel** — колесо MOD (0–1); вместе с тумблерами **Osc Mod** / **Filter Mod** и ручкой **MOD MIX** модулирует высоту тона (вибрато) или частоту среза фильтра.
- **Glide** — время портаменто между нотами (0 = выкл).

### Режимы и выход

- **Polyphonic** — при выключении синтезатор работает в моно (одна нота за раз; при новой ноте предыдущая отпускается).
- **Unison** и **Voice Detune** — зарезервированы для будущего режима унисона (несколько голосов на ноту с детюном).
- **A-440** — кнопка воспроизведения эталонного тона A4 (440 Hz) для настройки.

### Пресеты

- Банк из четырёх пресетов: **Init**, **Bass**, **Lead**, **Pad**. Переключение через комбобокс **PRESET**.
- Сохранение и загрузка пользовательских пресетов в файл (кнопки Save/Load, формат `.modularpreset`).

---

## Интерфейс (секции UI)

| Секция | Содержимое |
|--------|------------|
| **PRESET** | Выбор пресета (Init/Bass/Lead/Pad), кнопки Save/Load |
| **CONTROLLERS** | TUNE, GLIDE, MOD MIX; тумблеры Osc Mod, Filter Mod |
| **OSCILLATOR BANK** | Три ряда: RANGE + WAVEFORM + SYNC (Osc 1) / FREQUENCY (Osc 2, 3) для каждого осциллятора |
| **MIXER** | Уровни Osc 2, Osc 3, Noise/Sub, общая амплитуда (VOL) |
| **MODIFIER** | Блок **FILTER**: ряд 1 — CUTOFF, EMPHASIS, Amount of Contour; ряд 2 — ATTACK, DECAY, SUSTAIN. Блок **LOUDNESS COUNTER**: ATTACK, DECAY, SUSTAIN (те же параметры огибающей). Визуализация огибающей внизу |
| **OUTPUT** | VOLUME, UNISON, кнопка A-440, VOICE DETUNE, POLYPHONIC |
| **Колёса** | RANGE (2–24 полутонов для BEND), колесо BEND (pitch bend), колесо MOD |
| **Клавиатура** | Виртуальная MIDI-клавиатура; над ней — осциллограф и индикатор уровня выхода |

Ручки выполнены в едином стиле (шкала вокруг ручки, указатель-точка). Колеса BEND и MOD отрисованы в виде колёс с белой полоской-указателем текущей позиции.

---

## Структура проекта

```
NewProject/
├── Source/
│   ├── PluginProcessor.h/cpp    # Процессор: параметры, голоса, фильтр, LFO, арпеджиатор
│   ├── PluginEditor.h/cpp       # Редактор: все панели и привязка к параметрам
│   ├── SynthVoice.h/cpp         # Один голос: осцилляторы, огибающая, портаменто
│   ├── VoiceManager.h/cpp      # Полифония: аллокация голосов, моно/поли
│   ├── Oscillator.h/cpp         # Осциллятор с BLEP (анти-алиасинг)
│   ├── ADSREnvelope.h/cpp       # Огибающая ADSR
│   ├── LowPassFilter.h/cpp     # Низкочастотный фильтр
│   ├── LFO.h/cpp                # Низкочастотный осциллятор (внутреннее использование)
│   ├── Arpeggiator.h/cpp        # Арпеджиатор
│   ├── EnvelopeDisplay.h/cpp    # Визуализация огибающей
│   ├── WaveformSelector.h/cpp  # Выбор формы волны (UI)
│   └── HardwareLookAndFeel.h/cpp # Стиль ручек, колёс, панелей
├── CMakeLists.txt
├── NewProject.jucer             # Конфигурация Projucer
└── README.md
```

## Сборка проекта

### Вариант 1: CMake

```bash
cmake -B build -DJUCE_DIR=/path/to/juce
cmake --build build --config Release
```

Для Xcode:

```bash
cmake -B build -G Xcode -DJUCE_DIR=/path/to/juce
open build/ModularSynth.xcodeproj
```

### Вариант 2: Projucer

Откройте `NewProject.jucer` в Projucer и сгенерируйте нужный формат.

### Вариант 3: Готовый Xcode (Builds/MacOSX)

Готовый проект: **`Builds/MacOSX/ModularSynthOSX.xcodeproj`**.

- Схема **ModularSynthOSX - Standalone Plugin**: приложение в  
  **`Builds/MacOSX/build/Debug/NewProject.app`** (или Release).
- Схемы **AU**, **VST3** и т.д. собирают соответствующие плагины.

Полная пересборка:

```bash
cd Builds/MacOSX
xcodebuild -project ModularSynthOSX.xcodeproj -scheme "ModularSynthOSX - Standalone Plugin" -configuration Debug clean build
```

Запуск собранного приложения:

```bash
open Builds/MacOSX/build/Debug/NewProject.app
```

(Выполнять из корня проекта `NewProject/`.)

## Форматы плагина

- **Standalone** — автономное приложение с виртуальной клавиатурой
- **AU** — Audio Unit
- **VST3** — VST3 (если включено в конфигурации)

## Конфигурация

### MIDI

- Приём MIDI нот и CC.
- Виртуальная клавиатура в Standalone передаёт ноты в процессор.

### Аудио

- Стерео выход; sample rate и buffer size задаются хостом.

## Архитектура

- **Model (DSP)**: `PluginProcessor` — параметры, `VoiceManager` (голоса), фильтр, LFO. Без аллокаций в audio thread.
- **View (UI)**: `PluginEditor` — панели, ручки, колёса, клавиатура; привязка через `AudioProcessorValueTreeState::SliderAttachment` и т.п.
- **Стиль**: `HardwareLookAndFeel` — отрисовка ручек (шкала, MIN/MAX, указатель), колёс (полоска-указатель), линейных слайдеров.

---

## Настройка стиля ручек и колёс

### Цвета ручек

В **`Source/HardwareLookAndFeel.h`** в блоке «Rotary knob»:

| Константа | Назначение |
|-----------|------------|
| `knobSilverLightVal` | Светлый тон корпуса |
| `knobSilverMidVal`   | Средний тон градиента |
| `knobSilverDarkVal`  | Тёмный тон (края) |
| `knobRimVal`         | Обод (bezel) |
| `knobPointerVal`     | Цвет указателя (точка на ручке) |

Формат: **`0xAARRGGBB`**.

### Форма и шкала ручек

В **`Source/HardwareLookAndFeel.cpp`**, функция **`drawRotarySlider`**:

- Радиус шкалы: `scaleRadius`, `scaleOuter`
- Деления и подписи MIN/MAX
- Размер и положение точки-указателя: `dotRadius`, `dotDist`
- Центральная «шайба»: `screwR`

Колёса BEND и MOD рисуются в **`drawLinearSlider`** при `slider.getComponentID() == "pitchWheel"` или `"modWheel"` (тёмный корпус, серебристые полосы, белая полоска-указатель).

---

## Примечания

- Требуется JUCE 7.0+ для `juce.cmake` (при сборке через CMake).
- При «залипании» старой версии — полностью закрыть приложение, сделать Clean Build и собрать заново.
