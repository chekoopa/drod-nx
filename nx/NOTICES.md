# Уведомления для проверки DROD-NX 0.9.39 и утилиты Windows

В Setup 0.9.39 сверены 20 DLL и PYD из CPython. Для определения языка
Windows добавились `_ctypes.pyd` и `libffi-8.dll`. Уведомление libffi
включено в Python.txt.

Список URL и SHA-256 исходных документов находится в `sources.txt`.
Для mpdecimal, Nouveau, патча newlib и SIMD сохранены блоки уведомлений.
Контрольные суммы в списке относятся к исходным файлам целиком.

| Компонент | Документы и происхождение |
|---|---|
| DROD-NX | Самостоятельный код порта, установщика, инструментов сборки и оба значка hbmenu — [MIT](../licenses/DROD-NX-MIT.txt), © 2027 Mikhail Chekan. Переводы и игровые ресурсы исключены. |
| Caravel DROD | Файлы с префиксом src из ревизии 3cd4e847, включая MPL 1.1 с Exhibit A. LEGAL перечисляет библиотеки оригинальной поставки. |
| Metakit, JsonCpp, заголовки curl | mk-license.terms, json-LICENSE, curl-COPYING из архивов сборки |
| libnx 4.12.0, SDL 2.28.5, SDL_ttf 2.22.0, SDL_mixer 2.0.4 | libnx, SDL2, SDL2_ttf, SDL2_mixer-COPYING. Для микшера взят файл из архива сборки. |
| Графика | FreeType, HarfBuzz, Mesa20, Nouveau, libjpeg-turbo, libjpeg-IJG, libjpeg-SIMD и libpng |
| Звук | Tremor, libogg, opus, opusfile и libmodplug. Декодер mpg123 исключён. |
| Данные и среда Switch | Expat, bzip2, zlib, newlibNX, newlibPatch, GCC и GCC-runtime |
| Windows | Python и Tk из локального CPython, Tcl, PyInstaller, MinGW-runtime из MSYS2, OpenSSL, pyexpat, liblzma, Unicode и mpdecimal |

## Сверка для Setup 0.9.33

Архивы и патчи сверены по SHA-256 из [рецептов Switch](https://github.com/devkitPro/pacman-packages/tree/03d0d7cc1d81b1a544f00b04fc748f0b8474d107/switch)
и [рецепта newlib](https://github.com/devkitPro/pacman-packages/blob/904af6a999c0e0af07be54b7120291efd649d364/devkita64/newlib/PKGBUILD).

- Nouveau 1.0.1-2. Включены уведомления из пяти файлов devkitPro.
- newlib 4.6.0.20260123-4. COPYING.NEWLIB совпал побайтно с newlibNX.
  В newlibPatch добавлены четыре разных уведомления из исходников C и заголовков патча.
- libmodplug 0.8.9.0-2. COPYING совпал с libmodplug.txt. Патч затрагивает
  загрузчики ABC, MID и PAT.
- Для CPython 3.11.5 взят COPYING XZ 5.2.5 согласно [списку зависимостей Windows](https://github.com/python/cpython/blob/v3.11.5/PCbuild/get_externals.bat).
  Версия unicodedata в сборочном Python равна 14.0.0. Unicode.txt из ICU 72.1
  остаётся справочным документом.

## Изменения в 0.9.34

Значки Classic и Expanded созданы для порта программой `nx/icons.py`.
Они не используют стандартный значок libnx или игровые изображения.

Декодер Tremor сохранён. В `Tremor.txt` включено уведомление Xiph.org
Foundation с условиями BSD-3-Clause и отказом от гарантий. В рецепте
devkitPro указана LGPL, патчей в нём нет. Сверка точной версии остаётся
открытой.

## Setup 0.9.35 для Windows 10 и 11 x64

Утилита использует [системную UCRT](https://learn.microsoft.com/en-us/cpp/windows/universal-crt-deployment?view=msvc-170).
Сборка исключает сторонние каталоги из PATH. Проверка готового EXE
запрещает ucrtbase.dll, api-ms-* и ext-ms-* и сравнивает DLL и PYD
с установленным CPython. В этой версии совпали 18 файлов, включая
VCRUNTIME140.dll. Условия поставки кода Microsoft в сборке CPython
описаны в Python.txt, раздел «Additional Conditions for this Windows
binary build». Файл UCD14.txt содержит уведомление о данных Unicode
14.0.0 и ссылку на условия использования.

## Открытые вопросы

- Для сверки Tremor 1.2.1-2 нужен архив libvorbisidec-1.2.1.tar.bz2
  с SHA-256 `1afbc18e0104ca8c9e9943cfcfa995ea0100bf246c425962770d455d4ad03c65`.
  Для SDL2 и HarfBuzz также остаются расхождения меток пакетов с исходниками.
- Перед публикацией согласовать условия для получателей Windows-сборки
  с разделом о Microsoft в Python.txt и проверить порядок их принятия.
- Подтвердить происхождение русских строк интерфейса.

Комплект остаётся кандидатом для проверки перед публикацией.
