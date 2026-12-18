# Лабораторная работа № 4. Регистратор температуры

## Описание

Программа-регистратор получает температуру через последовательный порт (COM/tty), сохраняет сырые измерения в `raw.csv` и вычисляет средние значения за календарный час (`hourly.csv`) и календарные сутки (`daily.csv`).

В комплект входит имитатор `simulator`, подключённый через пару виртуальных портов.

## Файлы проекта

- `main.cpp` — цикл регистратора
- `serial.hpp`, `serial.cpp` — интерфейс и реализация порта (Windows и Linux)
- `decoder.hpp` — сборка строк и проверка числа
- `storage.hpp`, `storage.cpp` — файлы и статистика
- `simulator.cpp` — имитатор
- `README.md` — этот файл

## Сборка

### MinGW-w64 (Windows)

```powershell
g++ -std=c++17 main.cpp serial.cpp storage.cpp -o logger.exe
g++ -std=c++17 simulator.cpp serial.cpp -o simulator.exe

### Linux (g++)

```bash
g++ -std=c++17 main.cpp serial.cpp storage.cpp -o logger
g++ -std=c++17 simulator.cpp serial.cpp -o simulator