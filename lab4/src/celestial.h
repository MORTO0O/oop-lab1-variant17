#pragma once

#include <cstddef>
#include <iosfwd>

class CelestialBody {
public:
    virtual ~CelestialBody() = default;
    virtual double metric() const noexcept;
    virtual void print(std::ostream& out) const = 0;
    virtual void read(std::istream& in) = 0;
    virtual CelestialBody* clone() const = 0;

    explicit operator double() const noexcept;
    bool operator==(const CelestialBody& other) const noexcept;

protected:
    CelestialBody(double mass, double radius);
    CelestialBody(const CelestialBody&) = default;
    CelestialBody& operator=(const CelestialBody&) = default;
    double mass() const noexcept;
    double radius() const noexcept;

private:
    double mass_;
    double radius_;
};

std::ostream& operator<<(std::ostream& out, const CelestialBody& body);
std::istream& operator>>(std::istream& in, CelestialBody& body);

class Star final : public CelestialBody {
public:
    Star(double mass = 1.0, double radius = 1.0, double temperature = 5778.0);
    const char* stellarClass() const noexcept;
    void print(std::ostream& out) const override;
    void read(std::istream& in) override;
    Star* clone() const override;
private:
    double temperature_;
};

class Planet final : public CelestialBody {
public:
    Planet(double mass = 1.0, double radius = 1.0, double temperature = 290.0);
    bool isHabitable() const noexcept;
    void print(std::ostream& out) const override;
    void read(std::istream& in) override;
    Planet* clone() const override;
private:
    double temperature_;
};

class Moon final : public CelestialBody {
public:
    Moon(double mass = 1.0, double radius = 1.0,
         double orbit_period = 1.0, double rotation_period = 1.0);
    bool tidallyLocked() const noexcept;
    void print(std::ostream& out) const override;
    void read(std::istream& in) override;
    Moon* clone() const override;
private:
    double orbit_period_;
    double rotation_period_;
};

struct TypeCounts {
    std::size_t stars = 0;
    std::size_t planets = 0;
    std::size_t moons = 0;
};

class BodyCollection {
public:
    BodyCollection() noexcept = default;
    BodyCollection(const BodyCollection& other);
    BodyCollection(BodyCollection&& other) noexcept;
    BodyCollection& operator=(const BodyCollection& other);
    BodyCollection& operator=(BodyCollection&& other) noexcept;
    ~BodyCollection();

    void swap(BodyCollection& other) noexcept;
    void add(const CelestialBody& body);
    bool remove(std::size_t index) noexcept;
    std::size_t size() const noexcept;
    const CelestialBody& at(std::size_t index) const;
    double totalMetric() const noexcept;
    TypeCounts countTypes() const noexcept;

private:
    void grow();
    CelestialBody** bodies_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
