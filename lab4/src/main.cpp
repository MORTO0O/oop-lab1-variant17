#include "celestial.h"
#include <iostream>

int main() {
    BodyCollection bodies;
    bodies.add(Star(1.989e30, 6.957e8, 5778));
    bodies.add(Planet(5.972e24, 6.371e6, 288));
    bodies.add(Moon(7.342e22, 1.7374e6, 2.36e6, 2.36e6));
    bodies.add(Planet(6.39e23, 3.3895e6, 210));
    std::cout << std::boolalpha;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const auto& body = bodies.at(i);
        std::cout << body;
        if (const auto* star = dynamic_cast<const Star*>(&body)) {
            std::cout << " class=" << star->stellarClass();
        } else if (const auto* planet = dynamic_cast<const Planet*>(&body)) {
            std::cout << " habitable=" << planet->isHabitable();
        } else if (const auto* moon = dynamic_cast<const Moon*>(&body)) {
            std::cout << " tidally_locked=" << moon->tidallyLocked();
        }
        std::cout << '\n';
    }
    const auto counts = bodies.countTypes();
    std::cout << "Stars: " << counts.stars << ", planets: " << counts.planets
              << ", moons: " << counts.moons << '\n'
              << "Sum of surface gravities: " << bodies.totalMetric() << " m/s^2\n";
}
