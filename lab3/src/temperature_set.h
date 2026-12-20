#pragma once

#include <cstddef>
#include <iostream>

struct TemperatureError {
    const char* message;
};

enum class Unit { Celsius, Fahrenheit, Kelvin };

class Temperature {
public:
    Temperature() noexcept = default;
    Temperature(double value, Unit unit);
    double kelvin() const noexcept;
    bool operator==(const Temperature& other) const noexcept;
    friend std::ostream& operator<<(std::ostream& out, const Temperature& value);

private:
    double kelvin_ = 0.0;
};

class TemperatureSet {
public:
    TemperatureSet() noexcept = default;
    TemperatureSet(const TemperatureSet& other);
    TemperatureSet(TemperatureSet&& other) noexcept;
    TemperatureSet& operator=(const TemperatureSet& other);
    TemperatureSet& operator=(TemperatureSet&& other) noexcept;
    ~TemperatureSet();
    void swap(TemperatureSet& other) noexcept;

    bool add(const Temperature& value);
    bool remove(const Temperature& value) noexcept;
    bool contains(const Temperature& value) const noexcept;
    bool operator()(const Temperature& value) const noexcept;
    std::size_t size() const noexcept;
    bool empty() const noexcept;

    TemperatureSet& operator+=(const Temperature& value);
    TemperatureSet& operator-=(const Temperature& value) noexcept;
    TemperatureSet operator|(const TemperatureSet& other) const;
    TemperatureSet operator&(const TemperatureSet& other) const;
    TemperatureSet operator-(const TemperatureSet& other) const;
    bool operator==(const TemperatureSet& other) const noexcept;
    bool operator!=(const TemperatureSet& other) const noexcept;
    friend std::ostream& operator<<(std::ostream& out, const TemperatureSet& set);

private:
    std::size_t find(const Temperature& value) const noexcept;
    void grow();
    Temperature* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
