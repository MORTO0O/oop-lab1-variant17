#include "fraction_tree.h"
#include <iostream>

int main() {
    FractionTree tree;
    tree.insert(Fraction(3, 4));
    tree.insert(Fraction(1, 4));
    tree.insert(Fraction(1, 2));
    tree.insert(Fraction(5, 6));
    tree.insert(Fraction(1));
    const AllFractions all;
    std::cout << "In-order (size followed by fractions):\n" << tree.select(all);
    const FractionRange range(Fraction(1, 2), Fraction(1));
    auto selection = tree.select(range);
    std::cout << "Selected [1/2, 1):\n" << selection;
    tree.erase(Fraction(3, 4));
    std::cout << "Same selection after erasing 3/4:\n" << selection;
}
