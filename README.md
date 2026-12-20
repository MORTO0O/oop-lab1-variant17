# Лабораторная работа № 4. Полиморфная коллекция небесных тел

Корнеев Егор Алексеевич, М8О-203Б-25. Вариант 18.

[Исходный код и инструкция](lab4/) · [Тесты](lab4/tests/) · [Отчёт в PDF](lab4/report/report.pdf) · [Все лабораторные работы](https://github.com/MORTO0O/oop-lab1-variant17#readme)

Для сборки этой работы перейдите в `lab4`. В корне остался проект ЛР1.

```bash
cd lab4
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```
