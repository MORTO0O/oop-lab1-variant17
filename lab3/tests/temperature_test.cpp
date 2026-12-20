#include "temperature_set.h"
#include <gtest/gtest.h>
#include <limits>
#include <sstream>
#include <utility>

static Temperature k(double value) { return Temperature(value, Unit::Kelvin); }

TEST(TemperatureTest, CanonicalizationProducesSameKey) {
    EXPECT_EQ(Temperature(0, Unit::Celsius), Temperature(32, Unit::Fahrenheit));
    EXPECT_EQ(Temperature(0, Unit::Celsius), k(273.15));
    EXPECT_EQ(Temperature(100, Unit::Celsius), Temperature(212, Unit::Fahrenheit));
    EXPECT_DOUBLE_EQ(Temperature(-40, Unit::Fahrenheit).kelvin(), 233.15);
}

TEST(TemperatureTest, RejectsInvalidTemperatures) {
    EXPECT_THROW(k(-1), TemperatureError);
    EXPECT_THROW(k(-0.0000001), TemperatureError);
    EXPECT_THROW(Temperature(-273.1500001, Unit::Celsius), TemperatureError);
    EXPECT_THROW(Temperature(-459.6700001, Unit::Fahrenheit), TemperatureError);
    EXPECT_DOUBLE_EQ(Temperature(-273.15, Unit::Celsius).kelvin(), 0.0);
    EXPECT_DOUBLE_EQ(k(0).kelvin(), 0.0);
    EXPECT_THROW(k(std::numeric_limits<double>::quiet_NaN()), TemperatureError);
    EXPECT_THROW(k(std::numeric_limits<double>::infinity()), TemperatureError);
    EXPECT_DOUBLE_EQ(Temperature(-459.67, Unit::Fahrenheit).kelvin(), 0.0);
}

TEST(TemperatureSetTest, EmptySetHasNoMembers) {
    const TemperatureSet set;
    EXPECT_TRUE(set.empty());
    EXPECT_EQ(set.size(), 0);
    EXPECT_FALSE(set.contains(k(1)));
}

TEST(TemperatureSetTest, AddRejectsCanonicalDuplicate) {
    TemperatureSet set;
    EXPECT_TRUE(set.add(Temperature(0, Unit::Celsius)));
    EXPECT_FALSE(set.add(Temperature(32, Unit::Fahrenheit)));
    EXPECT_EQ(set.size(), 1);
}

TEST(TemperatureSetTest, RemoveShiftsAndPreservesOrder) {
    TemperatureSet set;
    (set += k(10)) += k(20);
    set += k(30);
    EXPECT_TRUE(set.remove(k(20)));
    EXPECT_FALSE(set.remove(k(20)));
    std::ostringstream stream;
    stream << set;
    EXPECT_EQ(stream.str(), "{ 10 K, 30 K }");
}

TEST(TemperatureSetTest, MembershipOperatorsUseCanonicalKey) {
    TemperatureSet set;
    set += Temperature(0, Unit::Celsius);
    EXPECT_TRUE(set(k(273.15)));
    EXPECT_EQ(set(k(273.15)), set.contains(k(273.15)));
    set -= Temperature(32, Unit::Fahrenheit);
    EXPECT_TRUE(set.empty());
}

TEST(TemperatureSetTest, CopiesOwnIndependentArrays) {
    TemperatureSet original;
    original += k(10);
    TemperatureSet copy(original);
    TemperatureSet assigned;
    assigned += k(15);
    assigned = original;
    original += k(20);
    copy -= k(10);
    EXPECT_EQ(original.size(), 2);
    EXPECT_EQ(assigned.size(), 1);
    EXPECT_TRUE(assigned(k(10)));
    EXPECT_TRUE(copy.empty());
}

TEST(TemperatureSetTest, MoveLeavesSourceEmptyAndReusable) {
    TemperatureSet original;
    original += k(10);
    TemperatureSet moved(std::move(original));
    EXPECT_TRUE(original.empty());
    EXPECT_TRUE(moved(k(10)));
    original = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_TRUE(original(k(10)));
    TemperatureSet& alias = original;
    original = alias;
    original = std::move(alias);
    EXPECT_TRUE(original(k(10)));
}

TEST(TemperatureSetTest, MathematicalOperationsPreserveOperands) {
    TemperatureSet a, b;
    (a += k(10)) += k(20);
    (b += k(20)) += k(30);
    EXPECT_EQ((a | b).size(), 3);
    EXPECT_TRUE((a | b)(k(30)));
    EXPECT_EQ((a & b).size(), 1);
    EXPECT_TRUE((a & b)(k(20)));
    EXPECT_EQ((a - b).size(), 1);
    EXPECT_TRUE((a - b)(k(10)));
    EXPECT_EQ(a.size(), 2);
    EXPECT_EQ(b.size(), 2);
}

TEST(TemperatureSetTest, EqualityDoesNotDependOnInsertionOrder) {
    TemperatureSet a, b;
    (a += k(10)) += k(20);
    (b += k(20)) += k(10);
    EXPECT_EQ(a, b);
    EXPECT_FALSE(a != b);
    b -= k(10);
    EXPECT_NE(a, b);
}

TEST(TemperatureSetTest, EmptyPrintUsesBraces) {
    std::ostringstream stream;
    stream << TemperatureSet();
    EXPECT_EQ(stream.str(), "{ }");
}

TEST(TemperatureSetTest, KeepsAThousandUniqueValues) {
    TemperatureSet set;
    for (int i = 0; i < 1000; ++i) {
        ASSERT_TRUE(set.add(k(i)));
    }
    for (int i = 0; i < 1000; ++i) {
        EXPECT_FALSE(set.add(k(i)));
        EXPECT_TRUE(set(k(i)));
    }
    EXPECT_EQ(set.size(), 1000);
}
