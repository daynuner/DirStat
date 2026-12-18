# QDirStat

Анализатор занятого места на диске в духе WinDirStat. Qt 6, C++20.

![Тёмная тема](screenshots/dark.png)
![Светлая тема](screenshots/light.png)


## Сборка

Нужны Qt 6.4+ (Widgets, Concurrent) и компилятор с C++20.

Linux / macOS:

```bash
mkdir build && cd build && qmake6 ../QDirStat.pro && make -j
```

Windows (Developer Command Prompt, Qt в `PATH`):

```bat
mkdir build && cd build && qmake ..\QDirStat.pro && nmake
```

Или откройте `QDirStat.pro` в Qt Creator и нажмите Ctrl+R.


## Клавиши

| Клавиши | Действие |
|---|---|
| Ctrl+O | Открыть папку |
| F5 | Пересканировать |
| Enter | Показать в файловом менеджере |
| Ctrl+C | Скопировать путь |
| Del / Shift+Del | В корзину / удалить насовсем |
