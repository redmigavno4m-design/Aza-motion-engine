# README.md — Santa Lemo-Opuscar Video Engine

Детерминированный пайплайн генерации вертикальных (`1080×1920`) и горизонтальных (`1920×1080`) видео **чистым кодом** — без нейросетевых видеомоделей и без Blender.

## Порядок сборки
```text
раскадровка → озвучка → музыка → анимация → микс (−14 LUFS) → MP4
```

## Стек технологий
- **JavaScript / Node.js 20+** — контракт `window.render(t)`, локальный сервер и захват кадров (`core/render.mjs`).
- **HTML / CSS / Canvas 2D** — графика, персонажи, типографика субтитров и стили.
- **Python 3** — синтез/обработка аудио, генерация текстур и нормализация громкости (`core/mix.py`).
- **ffmpeg** — сборка H.264/AAC MP4 и анализ звука.
- **Shell** — автоматизация установки и запуска (`setup.sh`).

## Структура репозитория
```text
├── styles/<style>/STYLE.md          # Визуальные правила стиля
├── styles/<style>/demo/index.html   # Реализация через window.render(t)
├── styles/<style>/demo/storyboard.json
├── core/check_contract.mjs          # Проверка контракта Node.js
├── core/render.mjs                  # Playwright/Chromium -> ffmpeg
├── core/mix.py                      # Нормализация звука до -14 LUFS
├── plugin/skills/santa-opuscar/scripts/setup.sh
├── DIRECTOR.md                      # Режиссура, ритм и субтитры
├── TECHNIQUE.md                     # Архитектура рендеринга
├── AGENTS.md                        # Инструкции AI-агентам
├── GEMINI.md                        # Контекст и правила для Gemini
└── MAINTAINING.md                   # Поддержка и релизы
```

## Быстрый старт
```sh
# 1. Проверить окружение (Node.js 20+, ffmpeg, Python 3)
sh plugin/skills/santa-opuscar/scripts/setup.sh deps

# 2. Установить Playwright для захвата кадров из браузера
npm install -D playwright && npx playwright install chromium

# 3. Проверить контракт сцены
npm run check

# 4. Отрендерить MP4 с нормализацией звука до -14 LUFS
npm run render -- --out output/santa_rendered.mp4 --audio audio.wav --lufs -14
```

## Сборка только аудио-микса (−14 LUFS)
```sh
python3 core/mix.py --in raw.mp4 --out output/final_14lufs.mp4
```
