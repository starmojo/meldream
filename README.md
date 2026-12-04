# meldream

Своя прошивка на основе [FMEL-1 v1.3](https://github.com/AntonioAltea/fmel-1/tree/v1.3).
Репозиторий проекта: [starmojo/meldream](https://github.com/starmojo/meldream).
Исходный коммит: `cb21b680568a1239c0705c5e6b33730241c50d97`.

## Текущее состояние

Подготовлена исходная база v1.3. Название на экранах USB rescue, сбоя и загрузчика обновлений
изменено на MELDREAM. Добавлены варианты инструментов и новые сэмплы; новые эффекты пока не добавлены.
Исходник поддерживает M-VAVE FM-1 и SMK-37 (Pro, Elite, MKE-P37);
целевое устройство Meldream ещё предстоит выбрать.
Спецификация и запланированные изменения: [SPEC.md](SPEC.md).

## Инструменты и управление

- **PRESETS**: FLUTE, CHOIR, CELLO, VIBES, SAX, PIANO, VIOLIN, ORGAN, ORCHESTRA.
- **ALGORITHM**: вариант текущего инструмента. У PIANO три отдельных набора записей:
  STEINWAY (исходный), KAWAI (рояль) и KNIGHT (вертикальное пианино).
- **SELECT**: темп 40–240 BPM на любой странице; прежнее управление натяжением ленты заменено.
- **HOME** на странице PLAY: следующий инструмент по кругу. Выбранный вариант пианино запоминается.
- **GLO → LIGHTS** (третья страница): BRIGHT — яркость фоновой подсветки 0–100%,
  AREA — ALL (всё), SETTINGS (кнопки разделов), KEYS (нотные клавиши), SYSTEM (OCT±, PLAY/REC, SAVE, HOLD).
  Активные индикаторы сохраняют свою яркость. На SMK-37 вместо нотных клавиш подсвечиваются RGB-пэды;
  SYSTEM также включает кнопки банков и стрелки. Настройки сохраняются автоматически; по умолчанию фон выключен.
- На SMK-37 K2 управляет темпом, K3 — вариантом. Первые шесть пэдов выбирают исходные семейства;
  новые инструменты доступны через HOME (PATCH). Нижние пэды выбирают слой с запомненным вариантом.

Violin — сольная скрипка, Organ — тихий регистр духового органа;
Orchestra — заранее сведённые ансамбль скрипок и труба (65/35), один сэмпловый голос на ноту.
Новые записи взяты из VCSL и VSCO 2 CE (CC0); точные версии и файлы закреплены в
`tools/gen_meldream_tapes.py`. Подробности авторства — в `LICENSING.md`.

В FM-1 мало flash: у исходной v1.3 свободно примерно 6 КБ. Чтобы сохранить все инструменты,
SAX перекодирован из упакованного PCM8 в block ADPCM, с новым зацикливанием.
Новые банки содержат по три корневые ноты, около 0.7 с на ноту при 5512 Гц, с петлёй;
это ограничивает верхние частоты и реалистичность звучания. Другие исходные записи не перекодированы.
Суммарно данные и контрольные точки занимают 469176 байт; итоговый размер прошивки проверяет сборщик JieLi.

Старые настройки FMEL-1 версий 6–15 загружаются с сохранением прежних номеров звуков.
Новый формат 16 хранит варианты и параметры всех 11 банков; обратный переход на FMEL-1
не переносит настройки этого формата.

Пересоздать сэмпловый заголовок: `python tools/gen_meldream_tapes.py` (нужен NumPy и интернет
при первом запуске; исходные WAV кешируются в игнорируемой папке `tapes/meldream/`).
Обычная сборка использует готовый `firmware/gen/mel_tapes.h` без скачивания сэмплов.

## Эмулятор в браузере

Собранный эмулятор находится в `build/emu/`. Из корня проекта запустите:

```sh
python -m http.server 8790 --bind 127.0.0.1 --directory build/emu
```

Откройте http://localhost:8790/ и нажмите **Switch on**, чтобы включить звук.
Клавиши инструмента нажимаются мышью или с компьютерной клавиатуры.
Ручки можно вращать колесом мыши или перетаскиванием: PRESETS выбирает инструмент,
ALGORITHM — вариант, SELECT — темп. Версия SMK-37: http://localhost:8790/smk37.html.
Сервер доступен только на этом компьютере; открывать HTML как файл не нужно.

На страницах PLAY и LAYER эмулятора включён эскиз Tunnels: медленно вращающиеся светящиеся порталы
с отдельной геометрией каждого инструмента, смешиванием слоёв через MIX и общей тёмной темой экрана. Это предпросмотр
только для эмулятора; на устройстве графика пока прежняя.
Скорость полёта зависит от высоты звучащих нот: C4 при OCTAVE 0 — быстрый полёт
(два портала в секунду), октава вверх удваивает скорость до предела C6. В аккорде
учитывается средняя высота с весом по уровню голосов; в тишине движение плавно замедляется.
FLUTE — круглые арки, CHOIR — стрельчатые своды, CELLO — овалы, VIBES — закрученные
скруглённые квадраты, SAX — смещённые кольца, PIANO — прямоугольный коридор,
VIOLIN — ромбы, ORGAN — открытые арки, ORCHESTRA — шестиугольники.
Формы и приглушённые родственные цвета плавно переходят друг в друга при выборе инструмента;
MIX смешивает и палитру, и геометрию двух слоёв.
Навигация «Индекс»: слева девять небольших меток и название выбранного инструмента;
PRESETS или HOME меняют выделение. Внизу — вариант звука (STEINWAY, KAWAI, KNIGHT
для PIANO; ORIGINAL для остальных). ALGORITHM меняет вариант; три метки под подписью
показывают выбранную запись пианино. На странице LAYER название второго слоя остаётся справа вверху.
Небольшая катушка в шапке медленно вращается во время звучания и останавливается в тишине.
В режиме LENGTH → 8 SECONDS под названием инструмента при игре появляется тонкий
индикатор оставшейся ленты. Он использует реальную позицию ленты, включая изменение её скорости;
в аккорде показывает ближайшее окончание ленты. В режиме AS HELD индикатор скрыт.
Справа внизу вертикально расположены значки реверберации, эха и вибрато.
Их видимость зависит от MIX; при обходе FX они приглушены. На SMK-37 учитывается фейдер FX.
Chorus и компрессор запланированы в [спецификации эффектов](specs/effects.md).

После изменения прошивки пересоберите WebAssembly командой `sh web/emu/build.sh`.
Для текущего Windows-окружения в Git Bash:
`ZIG=".venv-zig/Scripts/python.exe -m ziglang" sh web/emu/build.sh`.
Проверка обоих эмуляторов: `node tests/web_settings_test.mjs`.
Проверка туннелей, темы и воспроизведения звука: `node tests/web_tunnel_test.mjs`.
Проверка катушки и индикатора ленты: `node tests/web_tape_ui_test.mjs`.
Проверка видимости значков эффектов: `node tests/web_fx_icons_test.mjs`.

## Где вносить изменения

| Задача | Файлы |
| --- | --- |
| Инструменты и упаковка сэмплов | `tools/gen_tapes.py`, `firmware/gen/mel_tapes.h`, `firmware/src/mel.c` |
| Эффекты и их параметры | `firmware/src/mel_fx.c`, `firmware/src/mel.c`, `firmware/src/mel_ui.c` |
| Цвета, отрисовка и картинки | `firmware/src/mel_ui.c`, `assets/sprites/`, `tools/gen_sprites.py` |
| Сборка и пакеты обновления | `build.sh`, `tools/build.py`, `.github/workflows/release.yml` |

При дальнейшем добавлении звуков
потребуется проверить селектор, слои, сохранение настроек и использование flash/RAM;
при добавлении эффектов — также время обработки аудио. Ограничения процессора: [docs/RULES.md](docs/RULES.md).

## Сборка

Нужны Linux x86-64 (на Windows — WSL2), Python с Pillow, компилятор JieLi и SDK AC79.
В Linux: `sh tools/get_toolchain.sh`, затем установите SDK версии
`AC79NN_SDK_V1.2.1_2023-12-13` по пути `~/fw-AC79_AIoT_SDK`.
Установите Pillow командой `python3 -m pip install Pillow` и запустите `sh build.sh`.
Для SMK-37: `BOARD=smk37 sh build.sh`; модель задаётся `MODEL=pro`, `elite` или `mke`.
Проверка на компьютере с C-компилятором: `sh tests/run_host.sh`.
Полный набор проверок после сборки пакетов: `sh tests/run_tests.sh`.

Это версия для разработки, а не готовый релиз Meldream. Имена файлов `mel*.fwsc`, числовые идентификаторы
пакетов и идентификаторы хранилища пока унаследованы от FMEL-1. Перед первым релизом нужно выделить
идентификаторы Meldream и проверить переход сохранённых настроек на устройстве, обновить веб-установщик,
симулятор и workflows. Инструкция по созданию форка: [docs/MAKE-IT-YOURS.md](docs/MAKE-IT-YOURS.md).

Лицензии, авторство и условия использования сэмплов и рисунков сохранены в [LICENSING.md](LICENSING.md).

## Исходная документация FMEL-1 v1.3

Ниже — документация исходного проекта. Его ссылки на релизы, симулятор и установщик относятся
к FMEL-1; они не устанавливают Meldream.

<p><img src="web/emu/img/choir.png" width="240" alt="The choir tape"> <img src="web/emu/img/tape.png" width="240" alt="The LOFI page: the cassette"></p>

This is a personal project to create a few sounds I'm interested in for the M-VAVE FM-1 and SMK-37.

## What is this?
This firmware, based on [zvenson's dinghy](https://github.com/zvenson/dinghy), aims to reproduce Mellotron sounds and
color them with some basic FX and lo-fi tape effects. It also lets you mix two different Mellotron sounds together.

**[Try it in your browser](https://antonioaltea.github.io/fmel-1/)**: the same code the keyboard runs, in a simulator
(FM-1 or SMK-37). To install it, use the [web installer](https://antonioaltea.github.io/fmel-1/install/) (Chrome or
Edge; FM-1 or SMK-37) or download the newest [release](https://github.com/AntonioAltea/fmel-1/releases/latest).

It runs on the M-Vave FM-1 and the SMK-37 (Pro, Elite, MKE-P37). SMK-37 controls: [SMK37.md](SMK37.md).

## Sounds

A FLUTE, B CHOIR, C CELLO, D VIBES, E SAX: Mellotron M400S tapes. F PIANO: a Steinway B.

## New in 1.3

- Newer FM-1s with the UC25HQ80 flash chip (0xB36014) save settings and patterns to flash. Before, they kept them in RAM only, and lost them on power off. From Dinghy 0.5.

## New in 1.2

- FLUTE: 1.0's again: its 12 tapes in IMA ADPCM, each key its own level, no low-pass. With LOFI and FX out, it plays as 1.0 to the sample. (1.1's had a whoosh at the start of its low notes.)
- SAX: 8-bit PCM, now packed without loss: the same sound in 30 KB less.

## New in 1.1

- E SAX: Taijiguy's tenor sax tape. PIANO moves to F; saved settings follow it.
- PIANO: VCSL's samples played clean (was SLOOP's LOFI KEYS).
- SMK-37 support: 37 velocity keys, pads, faders, wheels, pedal.
- SETUP > VELOCITY (SMK-37): how far the softest note drops. 0%: 0 dB. 50%: -20 dB. 100%: -40 dB.
- Mod wheel (SMK-37, or MIDI CC 1): vibrato DEPTH, from the page's value to 100%, and its MIX to fully wet.
- OCT- and OCT+ held 5 s: restart into USB rescue mode.
- Tapes in block ADPCM (genkigenki's Erik37 format). Flute and sax in 8-bit PCM.
- Installer and simulator: FM-1 / SMK-37 selector.
- REC held 1 s clears the pattern (was SEL held, in step recording).
- SEQ steps play at full level (SMK-37); playing over them does not change it.
- AGE adds no hiss. HISS is the only hiss control.

## Disclaimer

This is a hobby project, not an official M-VAVE thing. Install at your own risk. If something goes wrong,
the installer's "If something goes wrong" section shows how to get back to the official firmware. Holding OCT- and
OCT+ for 5 s restarts the keyboard into USB rescue mode.

## The tapes

FMEL-1 plays real Mellotron tapes: the samples Bernie Kornowicz (Taijiguy) recorded from his 1973 Mellotron M400S,
serial #500, with new tapes and frames, and shared on his site [leisureland.us](https://web.archive.org/web/2023/http://leisureland.us/) (via the Wayback Machine).

They are his work, not mine, and not under this repository's GPL licence. His terms, in his own words
([KVR, 4 May 2021](https://www.kvraudio.com/forum/viewtopic.php?t=561309)): "they are free to use, but cannot be used
in any commercial, for profit software." FMEL-1 is free and not for profit, so it carries them: packed at 11025 Hz,
a few seconds of each, as block ADPCM in genkigenki's [Erik37](https://github.com/genkigenki/erik37) format (the flute
as IMA ADPCM, the sax as packed 8-bit PCM) in `firmware/gen/mel_tapes.h`, and so inside every build (`mel*.fwsc`, the web version).

So: share FMEL-1 freely, but don't sell it, nor anything with these tapes in it. Thank you, Bernie.

The sixth sound, F PIANO, is not a Mellotron tape: it is four keys of a Steinway B from Versilian Studios'
[VCSL](https://github.com/sgossner/VCSL) (public domain, CC0), as [SLOOP](https://github.com/isod89/sloop-fm1) cut
them, played clean: an octave up from the keys, 1 s of each at 22050 Hz as 8-bit PCM (cleaner than the tapes' ADPCM), each
key's own decay going on as it rings; about 88 KB.

To pack the tapes again (another selection, other lengths), fetch his originals (from his old site, via the Wayback
Machine) and run the packer:

    tools/get_tapes.sh                                  # into tapes/, which git ignores
    tools/get_piano.sh                                  # the piano (SLOOP's), also into tapes/
    tools/gen_tapes.py firmware/gen/mel_tapes.h

## Credits

- Drawings by my friend Javi
- [Dinghy](https://github.com/zvenson/dinghy) by zvenson: the firmware FMEL-1 grew out of
- genkigenki: the SMK-37 board layer ([fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37)), the first SMK-37
  build of FMEL-1, the tapes' block ADPCM ([Erik37](https://github.com/genkigenki/erik37))
- [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (@kurogedelic), Hügelton Instruments: the FM-1
  platform underneath
- [SLOOP](https://github.com/isod89/sloop-fm1) by isod89: its changes to that platform
- [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) by Leo Kuroshita: the rescue, if an update goes
  wrong
- The Mellotron M400S tapes by Bernie Kornowicz (Taijiguy), from his site [leisureland.us](https://web.archive.org/web/2023/http://leisureland.us/) (via the Wayback Machine) (see above)
- The browser version follows the emulators of X0X, Felucca and FoMni
- The EQ: Felucca's SPEAKER EQ (FLAT, LOWCUT, BASS+), as it is there
- The reverbs: HALL after Felucca's, PLATE Jon Dattorro's after FoMni's (Charles Vestal)
- SELECT as the hand on the tape's reel: the idea is GHOULBOX's crank (jasonpersinger, [ghoulbox-fm1-dungeon-synth](https://github.com/jasonpersinger/ghoulbox-fm1-dungeon-synth))
- [Terminus](https://terminus-font.sourceforge.net) by Dimitar Zhekov: the screen's font (SIL OFL 1.1)
- [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK): the boot files a build is packaged with
