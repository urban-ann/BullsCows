# Быки и коровы

C++17, Qt 6 (Widgets, Network, Test), CMake.

## Правила
Каждый загадывает 4 разные цифры и по очереди угадывает число соперника.
Зелёный - цифра на своём месте, жёлтый - есть, но не на месте, серый - нет.

## Сборка
Проще всего открыть CMakeLists.txt в Qt Creator. Или в терминале Qt:

    cmake -S . -B build -DCMAKE_PREFIX_PATH=<путь к Qt>
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

Программа: build/bin (в Visual Studio: build/bin/Release).
Для запуска на Windows вне Qt Creator выполните `windeployqt bullscows.exe`.

## Игра из разных сетей
Напрямую через интернет домашний компьютер обычно не виден. Варианты:

1. Tailscale на обоих устройствах: гость вводит Tailscale-адрес хоста.
2. TCP-туннель (например, `ngrok tcp 5555`): гость вводит выданные адрес и порт.
3. Белый IP у хоста и проброс порта на роутере.

Один игрок жмёт «Создать игру», второй - «Подключиться».

## Переменные окружения
`BC_HOST` (по умолчанию 127.0.0.1) и `BC_PORT` (5555).

    Linux/macOS:  BC_HOST=100.64.0.1 BC_PORT=5555 ./bullscows
    PowerShell:   $env:BC_HOST="100.64.0.1"; .\bullscows.exe

## Требования задания
- GUI: app/main.cpp
- CMake: CMakeLists.txt
- динамическая библиотека: logic/ (bclogic)
- unit-тесты: tests/test.cpp
- переменные окружения: BC_HOST, BC_PORT
- сеть: QTcpServer / QTcpSocket
- кроссплатформенность: только Qt и стандартная библиотека
