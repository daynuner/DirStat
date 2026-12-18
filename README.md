# QDirStat

Анализатор занятого места на диске в духе WinDirStat. Qt 6, C++20.

![Тёмная тема](screenshots/dark.png)
![Светлая тема](screenshots/light.png)

## Скачать

Готовые сборки для Linux (AppImage), Arch Linux (`pacman -U`), Windows и macOS — на странице [Releases](../../releases).

## Сборка

Нужны Qt 6.4+ (Widgets, Concurrent) и компилятор с C++20.

Linux / macOS:

```bash
mkdir build && cd build && qmake6 ../QDirStat.pro && make -j
```

Arch Linux (пакет pacman):

```bash
cd packaging/arch && makepkg -si
```

Windows (Developer Command Prompt, Qt в `PATH`):

```bat
mkdir build && cd build && qmake ..\QDirStat.pro && nmake
```

Или откройте `QDirStat.pro` в Qt Creator и нажмите Ctrl+R.

## Релиз

После пуша тега GitHub Actions соберёт пакеты и опубликует релиз:

```bash
git tag v1.0.0 && git push origin v1.0.0
```

## Клавиши

| Клавиши | Действие |
|---|---|
| Ctrl+O | Открыть папку |
| F5 | Пересканировать |
| Enter | Показать в файловом менеджере |
| Ctrl+C | Скопировать путь |
| Del / Shift+Del | В корзину / удалить насовсем |
