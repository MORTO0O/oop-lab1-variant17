#include "temperature_set.h"
#include <iostream>

int main() {
    TemperatureSet a, b;
    a += Temperature(0, Unit::Celsius);
    const bool inserted = a.add(Temperature(32, Unit::Fahrenheit));
    a += Temperature(100, Unit::Celsius);
    b += Temperature(273.15, Unit::Kelvin);
    b += Temperature(290, Unit::Kelvin);
    std::cout << std::boolalpha << "32 F added as a new value: " << inserted << '\n'
              << "A = " << a << "\nB = " << b
              << "\nA | B = " << (a | b) << "\nA & B = " << (a & b)
              << "\nA - B = " << (a - b) << '\n';
}
