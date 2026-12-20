#include "temperature_set.h"

#include <cmath>
#include <utility>

Temperature::Temperature(double value, Unit unit) {
    if (!std::isfinite(value)) {
        throw TemperatureError{"Temperature must be finite"};
    }
    if ((unit == Unit::Kelvin && value < 0.0) ||
        (unit == Unit::Celsius && value < -273.15) ||
        (unit == Unit::Fahrenheit && value < -459.67)) {
        throw TemperatureError{"Temperature is below absolute zero"};
    }

    switch (unit) {
    case Unit::Celsius: value += 273.15; break;
    case Unit::Fahrenheit: value = (value - 32.0) * (5.0 / 9.0) + 273.15; break;
    case Unit::Kelvin: break;
    default: throw TemperatureError{"Unknown temperature unit"};
    }

    constexpr double scale = 1'000'000.0;
    if (value < 1e10) {
        value = std::round(value * scale) / scale;
    }
    kelvin_ = value == 0.0 ? 0.0 : value;
}

double Temperature::kelvin() const noexcept { return kelvin_; }

bool Temperature::operator==(const Temperature& other) const noexcept {
    return kelvin_ == other.kelvin_;
}

std::ostream& operator<<(std::ostream& out, const Temperature& value) {
    return out << value.kelvin_ << " K";
}

TemperatureSet::TemperatureSet(const TemperatureSet& other)
    : data_(other.capacity_ == 0 ? nullptr : new Temperature[other.capacity_]),
      size_(other.size_), capacity_(other.capacity_) {
    for (std::size_t i = 0; i < size_; ++i) {
        data_[i] = other.data_[i];
    }
}

TemperatureSet::TemperatureSet(TemperatureSet&& other) noexcept {
    swap(other);
}

TemperatureSet& TemperatureSet::operator=(const TemperatureSet& other) {
    if (this != &other) {
        TemperatureSet copy(other);
        swap(copy);
    }
    return *this;
}

TemperatureSet& TemperatureSet::operator=(TemperatureSet&& other) noexcept {
    if (this != &other) {
        TemperatureSet moved(std::move(other));
        swap(moved);
    }
    return *this;
}

TemperatureSet::~TemperatureSet() { delete[] data_; }

void TemperatureSet::swap(TemperatureSet& other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

std::size_t TemperatureSet::find(const Temperature& value) const noexcept {
    for (std::size_t i = 0; i < size_; ++i) {
        if (data_[i] == value) {
            return i;
        }
    }
    return size_;
}

void TemperatureSet::grow() {
    constexpr auto max_elements = static_cast<std::size_t>(-1) / sizeof(Temperature);
    if (capacity_ >= max_elements) {
        throw TemperatureError{"Temperature set is too large"};
    }
    const auto new_capacity = capacity_ == 0 ? 1
        : (capacity_ > max_elements / 2 ? max_elements : capacity_ * 2);
    auto* expanded = new Temperature[new_capacity];
    for (std::size_t i = 0; i < size_; ++i) {
        expanded[i] = data_[i];
    }
    delete[] data_;
    data_ = expanded;
    capacity_ = new_capacity;
}

bool TemperatureSet::add(const Temperature& value) {
    if (contains(value)) {
        return false;
    }
    if (size_ == capacity_) {
        grow();
    }
    data_[size_++] = value;
    return true;
}

bool TemperatureSet::remove(const Temperature& value) noexcept {
    const auto position = find(value);
    if (position == size_) {
        return false;
    }
    for (std::size_t i = position + 1; i < size_; ++i) {
        data_[i - 1] = data_[i];
    }
    --size_;
    return true;
}

bool TemperatureSet::contains(const Temperature& value) const noexcept {
    return find(value) != size_;
}

bool TemperatureSet::operator()(const Temperature& value) const noexcept { return contains(value); }
std::size_t TemperatureSet::size() const noexcept { return size_; }
bool TemperatureSet::empty() const noexcept { return size_ == 0; }

TemperatureSet& TemperatureSet::operator+=(const Temperature& value) {
    add(value);
    return *this;
}

TemperatureSet& TemperatureSet::operator-=(const Temperature& value) noexcept {
    remove(value);
    return *this;
}

TemperatureSet TemperatureSet::operator|(const TemperatureSet& other) const {
    TemperatureSet result(*this);
    for (std::size_t i = 0; i < other.size_; ++i) {
        result.add(other.data_[i]);
    }
    return result;
}

TemperatureSet TemperatureSet::operator&(const TemperatureSet& other) const {
    TemperatureSet result;
    for (std::size_t i = 0; i < size_; ++i) {
        if (other.contains(data_[i])) {
            result.add(data_[i]);
        }
    }
    return result;
}

TemperatureSet TemperatureSet::operator-(const TemperatureSet& other) const {
    TemperatureSet result;
    for (std::size_t i = 0; i < size_; ++i) {
        if (!other.contains(data_[i])) {
            result.add(data_[i]);
        }
    }
    return result;
}

bool TemperatureSet::operator==(const TemperatureSet& other) const noexcept {
    if (size_ != other.size_) {
        return false;
    }
    for (std::size_t i = 0; i < size_; ++i) {
        if (!other.contains(data_[i])) {
            return false;
        }
    }
    return true;
}

bool TemperatureSet::operator!=(const TemperatureSet& other) const noexcept {
    return !(*this == other);
}

std::ostream& operator<<(std::ostream& out, const TemperatureSet& set) {
    out << "{ ";
    for (std::size_t i = 0; i < set.size_; ++i) {
        if (i != 0) {
            out << ", ";
        }
        out << set.data_[i];
    }
    return out << (set.empty() ? "}" : " }");
}
