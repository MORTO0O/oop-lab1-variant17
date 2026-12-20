# Лабораторная работа № 3. Множество температур

Корнеев Егор Алексеевич, М8О-203Б-25. Вариант 13.

[Исходный код и инструкция](lab3/) · [Тесты](lab3/tests/) · [Отчёт в PDF](lab3/report/report.pdf) · [Все лабораторные работы](https://github.com/MORTO0O/oop-lab1-variant17#readme)

Для сборки этой работы перейдите в `lab3`. В корне остался проект ЛР1.

```bash
cd lab3
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```
