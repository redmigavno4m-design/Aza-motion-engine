# MAINTAINING.md — Поддержка и развитие проекта

## 1. Добавление нового стиля
1. Создай каталог `styles/<style-name>/`.
2. Добавь `STYLE.md` (палитра, контуры, композиция, анимация, правила типографики).
3. Создай `demo/storyboard.json` и `demo/index.html`, экспортирующий детерминированный `window.render(t)`.
4. Проверь контракт командой `npm run check`.

## 2. Проверка перед коммитом / релизом
- [ ] `node --check core/render.mjs` и `node --check core/check_contract.mjs` проходят без ошибок.
- [ ] `npm run check` возвращает `OK`.
- [ ] В репозитории нет временных файлов (`*.wav`, `output/*.mp4`, `__pycache__/`).
- [ ] В коде, истории и конфигах нет API-ключей или GitHub-токенов.
- [ ] Тестовый ролик проверен через `ffprobe` (`h264`, `aac`, `48000 Hz`, целевая громкость `−14 LUFS`).

## 3. Обновление зависимостей
- **Node.js**: поддерживать LTS `>=20`.
- **Playwright**: при обновлении переустановить браузер (`npx playwright install chromium`).
- **ffmpeg**: проверять поддержку `libx264`, `aac` и фильтра `loudnorm`.

## 4. Типичные проблемы и решения
| Симптом | Причина | Решение |
|---|---|---|
| `missing window.render(t)` | Функция не привязана к `window` | Объявить `window.render = function render(t) { ... }` |
| Обрезаются субтитры | Слишком крупный кегль | Уменьшить `font-size` или разбить фразу на 2 строки |
| Звук слишком тихий / громкий | Не выполнен микс | Прогнать через `python3 core/mix.py --in ... --out ...` |
| Слишком тяжёлый MP4 | Сильное зерно при низком CRF | Поднять CRF до `24–27` с `-preset fast -movflags +faststart` |
| `Playwright is not installed` | Не стоят npm-пакеты | `npm install -D playwright && npx playwright install chromium` |

## 5. Версионирование
Использовать SemVer (`MAJOR.MINOR.PATCH`):
- `PATCH` — правки стилей, субтитров, таймингов и документации.
- `MINOR` — новые стили, скрипты `core/` или GitHub Actions workflow.
- `MAJOR` — изменение контракта `window.render(t)` или структуры `storyboard.json`.
