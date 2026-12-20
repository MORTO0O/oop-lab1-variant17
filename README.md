# Объектно-ориентированное программирование

МАИ · М8О-203Б-25 · Корнеев Егор Алексеевич

Каждая работа находится в отдельной ветке. В столбце «Код» открывается каталог с инструкцией по сборке и запуску тестов.

| ЛР | Вариант | Тема | Код | Отчёт |
|---:|---:|---|---|---|
| 1 | 17 | Максимумы строк и минимумы столбцов | [main](https://github.com/MORTO0O/oop-lab1-variant17/tree/main/) | [PDF](https://github.com/MORTO0O/oop-lab1-variant17/blob/main/report/report.pdf) |
| 2 | 18 | Класс Matrix и возведение матрицы в степень | [lab2-variant18](https://github.com/MORTO0O/oop-lab1-variant17/tree/lab2-variant18/lab2) | [PDF](https://github.com/MORTO0O/oop-lab1-variant17/blob/lab2-variant18/lab2/report/report.pdf) |
| 3 | 13 | Множество температур | [lab3-variant13](https://github.com/MORTO0O/oop-lab1-variant17/tree/lab3-variant13/lab3) | [PDF](https://github.com/MORTO0O/oop-lab1-variant17/blob/lab3-variant13/lab3/report/report.pdf) |
| 4 | 18 | Полиморфная коллекция небесных тел | [lab4-variant18](https://github.com/MORTO0O/oop-lab1-variant17/tree/lab4-variant18/lab4) | [PDF](https://github.com/MORTO0O/oop-lab1-variant17/blob/lab4-variant18/lab4/report/report.pdf) |
| 5 | 7 | Дерево дробей и умные указатели | [lab5-variant7](https://github.com/MORTO0O/oop-lab1-variant17/tree/lab5-variant7/lab5) | [PDF](https://github.com/MORTO0O/oop-lab1-variant17/blob/lab5-variant7/lab5/report/report.pdf) |
| 6 | 7 | Кинотеатр и контейнеры STL | [lab6-variant7](https://github.com/MORTO0O/oop-lab1-variant17/tree/lab6-variant7/lab6) | [PDF](https://github.com/MORTO0O/oop-lab1-variant17/blob/lab6-variant7/lab6/report/report.pdf) |

Для ЛР1 команды выполняются в корне репозитория. Для остальных работ после переключения ветки перейдите в каталог с номером работы. Например, для ЛР4 выполните `git switch lab4-variant18` и `cd lab4`.

## ЛР1. Матрицы, семейство C, вариант 17

Программа на C++20 создаёт матрицу целых чисел, заполняет её заданным значением, печатает максимумы строк и минимумы столбцов. В [отчёте](report/report.pdf) приведены примеры и ключевые фрагменты кода.

### Сборка и проверка

Открой PowerShell в каталоге этой работы. Нужны компилятор C++20, CMake, Ninja и Git. При первой сборке CMake получает GoogleTest 1.18.0 с GitHub.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake --build build
ctest --test-dir build --output-on-failure
& .\build\lab1.exe
```

Введи строки `1`, `2 3`, `2`, `7`, `3`, `4`, `0`. Программа создаст матрицу 2 × 3, заполнит её семёрками, покажет матрицу, два максимума и три минимума, затем завершится.

В `matrix_ops.cpp` функция `matrix_create` выделяет массив указателей и каждую строку отдельно. `matrix_delete` сначала освобождает строки, затем массив указателей. Функции `matrix_row_max` и `matrix_col_min` начинают сравнение с первого элемента соответствующей строки или столбца. Два теста `OfficialExample` для матрицы `[[3,1,4],[5,2,0]]` проверяют ответы `[4,5]` и `[3,1,0]`.
