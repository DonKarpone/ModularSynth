# ModularSynth

Полифонический модульный синтезатор для macOS в стиле Minimoog, построенный на JUCE.

---

## Что сделано

- **Звуковой тракт:** три VCO (формы волны, диапазоны 32′–2′), суб-осциллятор, микшер (MIXER), огибающие ADSR для громкости (LOUDNESS COUNTER) и для модуляции фильтра (FILTER + CONTOUR), низкочастотный фильтр (CUTOFF, EMPHASIS), выход с мастер-громкостью (0–100%), нормализованные уровни и мягкое ограничение (tanh).
- **Управление:** TUNE, GLIDE, Mod Wheel с маршрутами Osc Mod / Filter Mod и MOD MIX, Pitch Bend с настраиваемым диапазоном (2–24 полутонов), SYNC осциллятора 1.
- **Режимы:** полифония/моно (POLYPHONIC), заготовки Unison и Voice Detune.
- **Пресеты:** 14 пресетов (Init, Bass, Lead, Pad, Pluck, Strings, Brass, Organ и др.), сохранение/загрузка в `.modularpreset`.
- **Интерфейс:** панели в стиле Minimoog (ручки, колёса BEND/MOD, виртуальная клавиатура), осциллограф и индикатор уровня, визуализация огибающей, MIDI Learn для привязки CC к параметрам, кнопка A-440.
- **Арпеджиатор:** секция ARPEGGIATOR справа от MODIFIER — режимы Up, Down, UpDown, Random, Custom; темп (BPM), gate, диапазон октав (1–4), синхронизация с хостом.
- **Плагин:** Standalone, AU, VST3; состояние (включая MIDI Learn) сохраняется в хост.

---

## Скриншот

Скриншот интерфейса отображается ниже. Чтобы добавить или заменить его:

1. Сделайте скриншот приложения (например, Cmd+Shift+4 в macOS).
2. Сохраните изображение в папку проекта: **`docs/screenshot.png`**  
   (создайте папку `docs/`, если её нет).
3. Закоммитьте файл в Git:
   ```bash
   mkdir -p docs
   # Скопируйте ваш скриншот в docs/screenshot.png
   git add docs/screenshot.png
   git commit -m "Add screenshot"
   git push
   ```

Формат Markdown для отображения:
```markdown
![ModularSynth](docs/screenshot.png)
```

- `docs/screenshot.png` — относительный путь от README.md (на GitHub/GitLab скрин отобразится автоматически).
- Поддерживаемые форматы: PNG, JPG, GIF.

![ModularSynth](docs/screenshot.png)

---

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

### Арпеджиатор

- **Секция ARPEGGIATOR** (справа от MODIFIER): при включении (ON) зажатые ноты воспроизводятся пошагово.
- **Режимы:** Up (снизу вверх), Down (сверху вниз), UpDown (вверх-вниз), Random, Custom.
- **Параметры:** TEMPO (60–300 BPM), GATE (длина ноты, 10–100% шага), OCTAVES (1–4), HOST SYNC (темп от DAW).
- При отпускании всех клавиш арпеджиатор останавливает звук.

### Режимы и выход

- **Polyphonic** — при выключении синтезатор работает в моно (одна нота за раз; при новой ноте предыдущая отпускается).
- **Unison** и **Voice Detune** — зарезервированы для будущего режима унисона (несколько голосов на ноту с детюном).
- **A-440** — кнопка воспроизведения эталонного тона A4 (440 Hz) для настройки.

### Пресеты

- Банк из **14 пресетов**: Init, Bass, Lead, Pad, Pluck, Strings, Brass, Organ, Synth Bass 2, Dark Pad, Bell, PWM Lead, Sub Boom, Arp Pluck. Переключение через комбобокс **PRESET**.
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
| **ARPEGGIATOR** | ON/OFF, MODE (Up/Down/UpDown/Random/Custom), TEMPO, GATE, OCTAVES, HOST SYNC |
| **OUTPUT** | VOLUME, UNISON, кнопка A-440, VOICE DETUNE, POLYPHONIC |
| **Колёса** | RANGE (2–24 полутонов для BEND), колесо BEND (pitch bend), колесо MOD |
| **Клавиатура** | Виртуальная MIDI-клавиатура; над ней — осциллограф и индикатор уровня выхода |

Ручки выполнены в едином стиле (шкала вокруг ручки, указатель-точка). Колеса BEND и MOD отрисованы в виде колёс с белой полоской-указателем текущей позиции.

---

## Структура проекта

```
NewProject/
├── Source/
│   ├── PluginProcessor.h/cpp    # Процессор: параметры, голоса, фильтр, LFO
│   ├── PluginEditor.h/cpp       # Редактор: все панели и привязка к параметрам
│   ├── SynthVoice.h/cpp         # Один голос: осцилляторы, огибающая, портаменто
│   ├── VoiceManager.h/cpp       # Полифония: аллокация голосов, моно/поли
│   ├── Oscillator.h/cpp         # Осциллятор с BLEP (анти-алиасинг)
│   ├── ADSREnvelope.h/cpp       # Огибающая ADSR
│   ├── LowPassFilter.h/cpp      # Низкочастотный фильтр
│   ├── LFO.h/cpp                # Низкочастотный осциллятор (вибрато, Mod Wheel)
│   ├── Arpeggiator.h/cpp        # Арпеджиатор (Up, Down, UpDown, Random, Custom)
│   ├── EnvelopeDisplay.h/cpp    # Визуализация огибающей
│   ├── WaveformSelector.h/cpp   # Выбор формы волны (UI)
│   └── HardwareLookAndFeel.h/cpp # Стиль ручек, колёс, панелей
├── docs/
│   └── screenshot.png            # Скриншот интерфейса (отображается в README)
├── CMakeLists.txt
├── NewProject.jucer              # Конфигурация Projucer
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
  **`Builds/MacOSX/build/Debug/ModularSynthOSX.app`** (или Release).
- Схемы **AU**, **VST3** и т.д. собирают соответствующие плагины.

Полная пересборка:

```bash
cd Builds/MacOSX
xcodebuild -project ModularSynthOSX.xcodeproj -scheme "ModularSynthOSX - Standalone Plugin" -configuration Debug clean build
```

Запуск собранного приложения:

```bash
open Builds/MacOSX/build/Debug/ModularSynthOSX.app
```

(Выполнять из корня проекта.)

## Иконка приложения (Standalone)

Иконка задаётся в `ModularSynth.icns`. Чтобы обновить:
1. Подготовьте PNG 1024×1024.
2. Сохраните как `icon_source.png` в корне проекта.
3. Выполните `./make_icon.sh` — будет пересоздан `ModularSynth.icns`.
4. Пересоберите проект и добавьте `.icns` в Copy Bundle Resources цели Standalone в Xcode.

## Форматы плагина

- **Standalone** — автономное приложение с виртуальной клавиатурой
- **AU** — Audio Unit
- **VST3** — VST3 (если включено в конфигурации)

## Конфигурация

### MIDI

- Приём MIDI нот и CC.
- Виртуальная клавиатура в Standalone передаёт ноты в процессор.

### Аудио

- **Стерео выход** (L/R с одинаковым моно-сигналом); sample rate и buffer size задаются хостом.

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
