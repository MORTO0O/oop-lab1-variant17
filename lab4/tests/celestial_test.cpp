#include "celestial.h"
#include <gtest/gtest.h>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>

TEST(CelestialTest, UsesAbstractPolymorphicBase) {
    EXPECT_TRUE(std::is_abstract_v<CelestialBody>);
    EXPECT_TRUE(std::has_virtual_destructor_v<CelestialBody>);
}

TEST(CelestialTest, ComputesSurfaceGravityOfEachType) {
    EXPECT_NEAR(Star(1.989e30, 6.957e8, 5778).metric(), 274.26, 0.15);
    EXPECT_NEAR(Planet(5.972e24, 6.371e6, 288).metric(), 9.82, 0.02);
    EXPECT_NEAR(Moon(7.342e22, 1.7374e6, 1, 1).metric(), 1.62, 0.01);
}

TEST(CelestialTest, ClassifiesStarByTemperature) {
    EXPECT_STREQ(Star(1, 1, 5778).stellarClass(), "G");
    EXPECT_STREQ(Star(1, 1, 30000).stellarClass(), "O");
    EXPECT_STREQ(Star(1, 1, 3000).stellarClass(), "M");
}

TEST(CelestialTest, PlanetChecksBothHabitabilityConditions) {
    EXPECT_TRUE(Planet(5.972e24, 6.371e6, 288).isHabitable());
    EXPECT_FALSE(Planet(5.972e24, 6.371e6, 350).isHabitable());
    EXPECT_FALSE(Planet(1, 1, 290).isHabitable());
}

TEST(CelestialTest, MoonChecksRelativePeriodDifference) {
    EXPECT_TRUE(Moon(1, 1, 1000000, 1000000.5).tidallyLocked());
    EXPECT_FALSE(Moon(1, 1, 1000000, 1000100).tidallyLocked());
}

TEST(CelestialTest, DispatchesStreamingThroughBaseReference) {
    Planet planet;
    CelestialBody& body = planet;
    std::istringstream input("5.972e24 6.371e6 288");
    EXPECT_TRUE(static_cast<bool>(input >> body));
    EXPECT_NEAR(body.metric(), 9.82, 0.02);
    std::ostringstream stream;
    stream << body;
    EXPECT_NE(stream.str().find("Planet: "), std::string::npos);
    EXPECT_NE(stream.str().find("T=288 K"), std::string::npos);
}

TEST(CelestialTest, BadInputLeavesOldObject) {
    Star star(8, 2, 5778);
    const double original = star.metric();
    std::istringstream input("100 0 3000");
    input >> star;
    EXPECT_TRUE(input.fail());
    EXPECT_DOUBLE_EQ(star.metric(), original);
    EXPECT_STREQ(star.stellarClass(), "G");
}

TEST(CelestialTest, ExplicitConversionAndEqualityUseGravity) {
    Star star(1.0e12, 2, 5778);
    Planet planet(4.0e12, 4, 288);
    EXPECT_DOUBLE_EQ(static_cast<double>(star), star.metric());
    EXPECT_TRUE(star == planet);
    EXPECT_TRUE(star != Planet(8.0e12, 4, 288));
}

TEST(CelestialTest, RejectsInvalidPhysicalDimensions) {
    EXPECT_THROW(Star(0, 1, 5778), std::invalid_argument);
    EXPECT_THROW(Planet(1, -1, 288), std::invalid_argument);
    EXPECT_THROW(Moon(1, 1, 1, 0), std::invalid_argument);
}

TEST(CollectionTest, DynamicCastCountsAllThreeTypes) {
    BodyCollection bodies;
    bodies.add(Star());
    bodies.add(Planet());
    bodies.add(Moon());
    bodies.add(Planet());
    const auto counts = bodies.countTypes();
    EXPECT_EQ(counts.stars, 1);
    EXPECT_EQ(counts.planets, 2);
    EXPECT_EQ(counts.moons, 1);
    EXPECT_NE(dynamic_cast<const Planet*>(&bodies.at(1)), nullptr);
    EXPECT_EQ(dynamic_cast<const Star*>(&bodies.at(1)), nullptr);
}

TEST(CollectionTest, SumsMetricsAndHandlesEmptyCollection) {
    BodyCollection bodies;
    EXPECT_DOUBLE_EQ(bodies.totalMetric(), 0.0);
    EXPECT_FALSE(bodies.remove(0));
    EXPECT_THROW(bodies.at(0), std::out_of_range);
    Star star(1.0e12, 2, 5778);
    Planet planet(4.0e12, 4, 288);
    bodies.add(star);
    bodies.add(planet);
    EXPECT_DOUBLE_EQ(bodies.totalMetric(), star.metric() + planet.metric());
}

TEST(CollectionTest, ClonesIndependentlyAndPreservesDynamicType) {
    BodyCollection original;
    original.add(Star());
    original.add(Moon());
    BodyCollection copy(original);
    BodyCollection assigned;
    assigned = original;
    ASSERT_TRUE(original.remove(0));
    EXPECT_EQ(copy.size(), 2);
    EXPECT_EQ(assigned.size(), 2);
    EXPECT_NE(dynamic_cast<const Star*>(&copy.at(0)), nullptr);
    EXPECT_NE(&copy.at(1), &assigned.at(1));
}

TEST(CollectionTest, MoveTransfersOwnership) {
    BodyCollection original;
    original.add(Moon());
    BodyCollection moved(std::move(original));
    EXPECT_EQ(original.size(), 0);
    EXPECT_EQ(moved.size(), 1);
    original = std::move(moved);
    EXPECT_EQ(moved.size(), 0);
    EXPECT_EQ(original.countTypes().moons, 1);
}

class CountedBody final : public CelestialBody {
public:
    explicit CountedBody(int& destroyed) : CelestialBody(1, 1), destroyed_(&destroyed) {}
    ~CountedBody() override { ++*destroyed_; }
    void print(std::ostream&) const override {}
    void read(std::istream&) override {}
    CountedBody* clone() const override { return new CountedBody(*this); }
private:
    int* destroyed_;
};

TEST(CollectionTest, DestroysDerivedObjectsExactlyOnce) {
    int destroyed = 0;
    CountedBody source(destroyed);
    {
        BodyCollection bodies;
        bodies.add(source);
        bodies.add(source);
        ASSERT_TRUE(bodies.remove(0));
        EXPECT_EQ(destroyed, 1);
    }
    EXPECT_EQ(destroyed, 2);
}
