#include "celestial.h"

#include <cmath>
#include <istream>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace {
constexpr double gravitational_constant = 6.674e-11;
constexpr double epsilon = 1e-6;

double positive(double value, const char* message) {
    if (!std::isfinite(value) || value <= 0.0) {
        throw std::invalid_argument(message);
    }
    return value;
}

double gravity(double mass, double radius) noexcept {
    return ((gravitational_constant * mass) / radius) / radius;
}
}

CelestialBody::CelestialBody(double mass, double radius)
    : mass_(positive(mass, "Mass must be positive")),
      radius_(positive(radius, "Radius must be positive")) {
    if (!std::isfinite(gravity(mass_, radius_))) {
        throw std::invalid_argument("Surface gravity is out of range");
    }
}

double CelestialBody::mass() const noexcept { return mass_; }
double CelestialBody::radius() const noexcept { return radius_; }
double CelestialBody::metric() const noexcept { return gravity(mass_, radius_); }
CelestialBody::operator double() const noexcept { return metric(); }

bool CelestialBody::operator==(const CelestialBody& other) const noexcept {
    return std::abs(metric() - other.metric()) <= epsilon;
}

std::ostream& operator<<(std::ostream& out, const CelestialBody& body) {
    body.print(out);
    return out;
}

std::istream& operator>>(std::istream& in, CelestialBody& body) {
    body.read(in);
    return in;
}

Star::Star(double mass, double radius, double temperature)
    : CelestialBody(mass, radius),
      temperature_(positive(temperature, "Temperature must be positive")) {}

const char* Star::stellarClass() const noexcept {
    if (temperature_ >= 30000) return "O";
    if (temperature_ >= 10000) return "B";
    if (temperature_ >= 7500) return "A";
    if (temperature_ >= 6000) return "F";
    if (temperature_ >= 5200) return "G";
    if (temperature_ >= 3700) return "K";
    return "M";
}

void Star::print(std::ostream& out) const {
    out << "Star: M=" << mass() << " kg R=" << radius() << " m T=" << temperature_
        << " K g=" << metric() << " m/s^2";
}

void Star::read(std::istream& in) {
    double mass, radius, temperature;
    if (in >> mass >> radius >> temperature) {
        try {
            *this = Star(mass, radius, temperature);
        } catch (const std::invalid_argument&) {
            in.setstate(std::ios::failbit);
        }
    }
}

Star* Star::clone() const { return new Star(*this); }

Planet::Planet(double mass, double radius, double temperature)
    : CelestialBody(mass, radius),
      temperature_(positive(temperature, "Temperature must be positive")) {}

bool Planet::isHabitable() const noexcept {
    const double g = metric();
    return std::abs(temperature_ - 290.0) < 60.0 && g >= 5.0 && g <= 15.0;
}

void Planet::print(std::ostream& out) const {
    out << "Planet: M=" << mass() << " kg R=" << radius() << " m T=" << temperature_
        << " K g=" << metric() << " m/s^2";
}

void Planet::read(std::istream& in) {
    double mass, radius, temperature;
    if (in >> mass >> radius >> temperature) {
        try {
            *this = Planet(mass, radius, temperature);
        } catch (const std::invalid_argument&) {
            in.setstate(std::ios::failbit);
        }
    }
}

Planet* Planet::clone() const { return new Planet(*this); }

Moon::Moon(double mass, double radius, double orbit_period, double rotation_period)
    : CelestialBody(mass, radius),
      orbit_period_(positive(orbit_period, "Orbital period must be positive")),
      rotation_period_(positive(rotation_period, "Rotation period must be positive")) {}

bool Moon::tidallyLocked() const noexcept {
    return std::abs(orbit_period_ - rotation_period_) < epsilon * orbit_period_;
}

void Moon::print(std::ostream& out) const {
    out << "Moon: M=" << mass() << " kg R=" << radius() << " m T_orbit=" << orbit_period_
        << " s T_rot=" << rotation_period_ << " s g=" << metric() << " m/s^2";
}

void Moon::read(std::istream& in) {
    double mass, radius, orbit_period, rotation_period;
    if (in >> mass >> radius >> orbit_period >> rotation_period) {
        try {
            *this = Moon(mass, radius, orbit_period, rotation_period);
        } catch (const std::invalid_argument&) {
            in.setstate(std::ios::failbit);
        }
    }
}

Moon* Moon::clone() const { return new Moon(*this); }

BodyCollection::BodyCollection(const BodyCollection& other) {
    BodyCollection copy;
    for (std::size_t i = 0; i < other.size_; ++i) {
        copy.add(*other.bodies_[i]);
    }
    swap(copy);
}

BodyCollection::BodyCollection(BodyCollection&& other) noexcept
    : bodies_(std::exchange(other.bodies_, nullptr)),
      size_(std::exchange(other.size_, 0)),
      capacity_(std::exchange(other.capacity_, 0)) {}

BodyCollection& BodyCollection::operator=(const BodyCollection& other) {
    if (this != &other) {
        BodyCollection copy(other);
        swap(copy);
    }
    return *this;
}

BodyCollection& BodyCollection::operator=(BodyCollection&& other) noexcept {
    if (this != &other) {
        BodyCollection moved(std::move(other));
        swap(moved);
    }
    return *this;
}

BodyCollection::~BodyCollection() {
    for (std::size_t i = 0; i < size_; ++i) {
        delete bodies_[i];
    }
    delete[] bodies_;
}

void BodyCollection::swap(BodyCollection& other) noexcept {
    std::swap(bodies_, other.bodies_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

void BodyCollection::grow() {
    constexpr auto max_elements = std::numeric_limits<std::size_t>::max() / sizeof(CelestialBody*);
    if (capacity_ >= max_elements) {
        throw std::length_error("Body collection is too large");
    }
    const auto new_capacity = capacity_ == 0 ? 1
        : (capacity_ > max_elements / 2 ? max_elements : capacity_ * 2);
    auto* expanded = new CelestialBody*[new_capacity];
    for (std::size_t i = 0; i < size_; ++i) {
        expanded[i] = bodies_[i];
    }
    delete[] bodies_;
    bodies_ = expanded;
    capacity_ = new_capacity;
}

void BodyCollection::add(const CelestialBody& body) {
    if (size_ == capacity_) {
        grow();
    }
    bodies_[size_] = body.clone();
    ++size_;
}

bool BodyCollection::remove(std::size_t index) noexcept {
    if (index >= size_) {
        return false;
    }
    delete bodies_[index];
    for (std::size_t i = index + 1; i < size_; ++i) {
        bodies_[i - 1] = bodies_[i];
    }
    bodies_[--size_] = nullptr;
    return true;
}

std::size_t BodyCollection::size() const noexcept { return size_; }

const CelestialBody& BodyCollection::at(std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Body index out of range");
    }
    return *bodies_[index];
}

double BodyCollection::totalMetric() const noexcept {
    double total = 0.0;
    for (std::size_t i = 0; i < size_; ++i) {
        total += bodies_[i]->metric();
    }
    return total;
}

TypeCounts BodyCollection::countTypes() const noexcept {
    TypeCounts result;
    for (std::size_t i = 0; i < size_; ++i) {
        const CelestialBody* body = bodies_[i];
        if (dynamic_cast<const Star*>(body) != nullptr) {
            ++result.stars;
        } else if (dynamic_cast<const Planet*>(body) != nullptr) {
            ++result.planets;
        } else if (dynamic_cast<const Moon*>(body) != nullptr) {
            ++result.moons;
        }
    }
    return result;
}
