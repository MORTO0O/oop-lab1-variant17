#include "fraction_tree.h"
#include <gtest/gtest.h>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>

static FractionTree balanced() {
    FractionTree tree;
    for (int value : {4, 2, 6, 1, 3, 5, 7}) {
        tree.insert(Fraction(value));
    }
    return tree;
}

static std::string contents(const FractionSelection& selection) {
    std::ostringstream stream;
    for (std::size_t i = 0; i < selection.size(); ++i) {
        if (const auto record = selection.at(i).lock()) {
            stream << record->numerator() << ' ';
        }
    }
    return stream.str();
}

TEST(FractionTest, NormalizesSignGcdAndZero) {
    EXPECT_EQ(Fraction(2, -4), Fraction(-1, 2));
    EXPECT_EQ(Fraction(-2, -4), Fraction(1, 2));
    EXPECT_EQ(Fraction(0, -4), Fraction(0, 1));
    EXPECT_THROW(Fraction(1, 0), std::invalid_argument);
}

TEST(FractionTest, ComparesExtremeThirtyTwoBitComponentsExactly) {
    constexpr auto small = std::numeric_limits<std::int32_t>::min();
    constexpr auto large = std::numeric_limits<std::int32_t>::max();
    const Fraction positive(small, -1);
    EXPECT_EQ(positive.numerator(), 2147483648LL);
    EXPECT_TRUE(Fraction(large, 1) < positive);
    EXPECT_TRUE(Fraction(small, large) < Fraction(-1));
}

TEST(TreeTest, EmptyTreeHasZeroSizeAndHeight) {
    FractionTree tree;
    EXPECT_EQ(tree.size(), 0);
    EXPECT_EQ(tree.height(), 0);
    EXPECT_TRUE(tree.find(Fraction(1)).expired());
    EXPECT_TRUE(tree.select(AllFractions()).empty());
}

TEST(TreeTest, InsertionRejectsEquivalentFraction) {
    FractionTree tree;
    EXPECT_TRUE(tree.insert(Fraction(3, 6)));
    EXPECT_FALSE(tree.insert(Fraction(2, 4)));
    EXPECT_EQ(tree.size(), 1);
    EXPECT_EQ(tree.height(), 1);
}

TEST(TreeTest, SearchReturnsTreeRecordForEquivalentKey) {
    FractionTree tree;
    ASSERT_TRUE(tree.insert(Fraction(1, 2)));
    const Fraction key(4, 8);
    const auto found = tree.find(key).lock();
    ASSERT_NE(found, nullptr);
    EXPECT_NE(found.get(), &key);
    EXPECT_EQ(*found, key);
    EXPECT_TRUE(tree.find(Fraction(1, 3)).expired());
}

TEST(TreeTest, HeightAndBothTraversalOrders) {
    const auto tree = balanced();
    EXPECT_EQ(tree.height(), 3);
    EXPECT_EQ(contents(tree.select(AllFractions())), "1 2 3 4 5 6 7 ");
    EXPECT_EQ(contents(tree.reverseOrder()), "7 6 5 4 3 2 1 ");
}

TEST(TreeTest, ErasesLeafAndPreservesOrder) {
    auto tree = balanced();
    auto old = tree.find(Fraction(1));
    ASSERT_TRUE(tree.erase(Fraction(1)));
    EXPECT_TRUE(old.expired());
    EXPECT_TRUE(tree.find(Fraction(1)).expired());
    EXPECT_EQ(tree.size(), 6);
    EXPECT_EQ(contents(tree.select(AllFractions())), "2 3 4 5 6 7 ");
}

TEST(TreeTest, ErasesNodeWithOneChild) {
    FractionTree tree;
    ASSERT_TRUE(tree.insert(Fraction(2)));
    ASSERT_TRUE(tree.insert(Fraction(1)));
    ASSERT_TRUE(tree.erase(Fraction(2)));
    EXPECT_EQ(tree.height(), 1);
    EXPECT_EQ(contents(tree.select(AllFractions())), "1 ");
}

TEST(TreeTest, TwoChildEraseTransfersSuccessorAndKeepsItsRightChild) {
    FractionTree tree;
    for (int value : {4, 2, 8, 6, 9, 7}) {
        ASSERT_TRUE(tree.insert(Fraction(value)));
    }
    auto removed = tree.find(Fraction(4));
    auto successor = tree.find(Fraction(6));
    ASSERT_TRUE(tree.erase(Fraction(4)));
    EXPECT_TRUE(removed.expired());
    EXPECT_FALSE(successor.expired());
    EXPECT_EQ(successor.lock(), tree.find(Fraction(6)).lock());
    EXPECT_EQ(tree.size(), 5);
    EXPECT_EQ(contents(tree.select(AllFractions())), "2 6 7 8 9 ");
}

TEST(TreeTest, ErasingAbsentKeyDoesNotChangeTree) {
    auto tree = balanced();
    EXPECT_FALSE(tree.erase(Fraction(8)));
    EXPECT_EQ(tree.size(), 7);
    EXPECT_EQ(contents(tree.select(AllFractions())), "1 2 3 4 5 6 7 ");
}

TEST(TreeTest, RangeSelectionIsHalfOpenAndSorted) {
    FractionTree tree;
    for (const Fraction& value : {Fraction(3, 4), Fraction(1, 4), Fraction(1),
                                  Fraction(1, 2), Fraction(5, 6)}) {
        ASSERT_TRUE(tree.insert(value));
    }
    const auto selection = tree.select(FractionRange(Fraction(1, 2), Fraction(1)));
    ASSERT_EQ(selection.size(), 3);
    ASSERT_FALSE(selection.at(0).expired());
    ASSERT_FALSE(selection.at(1).expired());
    ASSERT_FALSE(selection.at(2).expired());
    EXPECT_EQ(*selection.at(0).lock(), Fraction(1, 2));
    EXPECT_EQ(*selection.at(1).lock(), Fraction(3, 4));
    EXPECT_EQ(*selection.at(2).lock(), Fraction(5, 6));
}

TEST(TreeTest, CriteriaAreIndependentAndDoNotModifyTree) {
    const auto tree = balanced();
    const auto all = tree.select(AllFractions());
    const auto some = tree.select(FractionRange(Fraction(2), Fraction(4)));
    EXPECT_EQ(contents(some), "2 3 ");
    EXPECT_EQ(all.size(), 7);
    EXPECT_TRUE(tree.select(FractionRange(Fraction(100), Fraction(101))).empty());
    EXPECT_EQ(tree.size(), 7);
    EXPECT_EQ(tree.height(), 3);
    EXPECT_EQ(contents(tree.select(AllFractions())), contents(all));
}

TEST(TreeTest, MovableAndNotCopyable) {
    EXPECT_FALSE(std::is_copy_constructible_v<FractionTree>);
    EXPECT_FALSE(std::is_copy_assignable_v<FractionTree>);
    auto tree = balanced();
    auto existing = tree.find(Fraction(6));
    FractionTree moved(std::move(tree));
    EXPECT_EQ(tree.size(), 0);
    EXPECT_EQ(moved.size(), 7);
    tree = std::move(moved);
    EXPECT_EQ(moved.size(), 0);
    EXPECT_EQ(tree.size(), 7);
    EXPECT_FALSE(existing.expired());
}

TEST(SelectionTest, CopiesOwnArraysAndShareOnlyWeakReferences) {
    auto tree = balanced();
    auto original = tree.select(FractionRange(Fraction(2), Fraction(4)));
    auto copy = original;
    original.append(tree.find(Fraction(5)));
    ASSERT_EQ(copy.size(), 2);
    EXPECT_EQ(original.size(), 3);
    ASSERT_TRUE(tree.erase(Fraction(2)));
    EXPECT_TRUE(original.at(0).expired());
    EXPECT_TRUE(copy.at(0).expired());
    EXPECT_FALSE(copy.at(1).expired());
}

TEST(SelectionTest, MovesLeaveEmptyAndSupportAssignment) {
    const auto tree = balanced();
    auto selected = tree.select(AllFractions());
    FractionSelection copied;
    copied = selected;
    FractionSelection moved(std::move(selected));
    EXPECT_TRUE(selected.empty());
    EXPECT_EQ(selected.capacity(), 0);
    selected = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(contents(selected), contents(copied));
}

TEST(SelectionTest, ChecksBoundsAndPrintsExpiredEntries) {
    auto tree = balanced();
    const auto selected = tree.select(FractionRange(Fraction(2), Fraction(4)));
    ASSERT_EQ(selected.size(), 2);
    EXPECT_THROW(selected.at(2), std::out_of_range);
    ASSERT_TRUE(tree.erase(Fraction(2)));
    std::ostringstream stream;
    stream << selected;
    EXPECT_EQ(stream.str(), "2\nexpired\n3 1\n");
}

TEST(TreeTest, LiveInstancesDropOnEraseAndDestruction) {
    EXPECT_EQ(Fraction::liveCount(), 0);
    FractionSelection selection;
    {
        auto tree = balanced();
        EXPECT_EQ(Fraction::liveCount(), 7);
        selection = tree.select(AllFractions());
        ASSERT_TRUE(tree.erase(Fraction(4)));
        EXPECT_EQ(Fraction::liveCount(), 6);
        EXPECT_TRUE(selection.at(3).expired());
    }
    EXPECT_EQ(Fraction::liveCount(), 0);
    ASSERT_EQ(selection.size(), 7);
    for (std::size_t i = 0; i < selection.size(); ++i) {
        EXPECT_TRUE(selection.at(i).expired());
    }
}
