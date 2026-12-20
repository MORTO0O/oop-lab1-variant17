#include "fraction_tree.h"

#include <limits>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <utility>

std::size_t Fraction::live_ = 0;

Fraction::Fraction(std::int32_t numerator, std::int32_t denominator)
    : numerator_(numerator), denominator_(denominator) {
    if (denominator_ == 0) {
        throw std::invalid_argument("A fraction cannot have denominator zero");
    }
    if (denominator_ < 0) {
        numerator_ = -numerator_;
        denominator_ = -denominator_;
    }
    const auto gcd = std::gcd(numerator_, denominator_);
    numerator_ /= gcd;
    denominator_ /= gcd;
    ++live_;
}

Fraction::Fraction(const Fraction& other) noexcept
    : numerator_(other.numerator_), denominator_(other.denominator_) {
    ++live_;
}

Fraction::Fraction(Fraction&& other) noexcept : Fraction(other) {}
Fraction::~Fraction() { --live_; }
std::int64_t Fraction::numerator() const noexcept { return numerator_; }
std::int64_t Fraction::denominator() const noexcept { return denominator_; }

bool Fraction::operator<(const Fraction& other) const noexcept {
    return numerator_ * other.denominator_ < other.numerator_ * denominator_;
}

bool Fraction::operator==(const Fraction& other) const noexcept {
    return numerator_ == other.numerator_ && denominator_ == other.denominator_;
}

std::size_t Fraction::liveCount() noexcept { return live_; }

std::ostream& operator<<(std::ostream& out, const Fraction& value) {
    return out << value.numerator_ << ' ' << value.denominator_;
}

FractionRange::FractionRange(const Fraction& lower, const Fraction& upper)
    : lower_(lower), upper_(upper) {
    if (upper_ < lower_) {
        throw std::invalid_argument("Fraction range bounds are reversed");
    }
}

bool FractionRange::matches(const Fraction& value) const noexcept {
    return !(value < lower_) && value < upper_;
}

bool AllFractions::matches(const Fraction&) const noexcept { return true; }

FractionSelection::FractionSelection(const FractionSelection& other)
    : size_(other.size_), capacity_(other.capacity_) {
    if (capacity_ != 0) {
        data_ = std::make_unique<std::weak_ptr<const Fraction>[]>(capacity_);
        for (std::size_t i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }
}

FractionSelection::FractionSelection(FractionSelection&& other) noexcept
    : data_(std::move(other.data_)),
      size_(std::exchange(other.size_, 0)),
      capacity_(std::exchange(other.capacity_, 0)) {}

FractionSelection& FractionSelection::operator=(const FractionSelection& other) {
    if (this != &other) {
        FractionSelection copy(other);
        swap(copy);
    }
    return *this;
}

FractionSelection& FractionSelection::operator=(FractionSelection&& other) noexcept {
    if (this != &other) {
        data_ = std::move(other.data_);
        size_ = std::exchange(other.size_, 0);
        capacity_ = std::exchange(other.capacity_, 0);
    }
    return *this;
}

void FractionSelection::swap(FractionSelection& other) noexcept {
    data_.swap(other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

void FractionSelection::grow() {
    constexpr auto max_elements =
        std::numeric_limits<std::size_t>::max() / sizeof(std::weak_ptr<const Fraction>);
    if (capacity_ >= max_elements) {
        throw std::length_error("Selection is too large");
    }
    const auto new_capacity = capacity_ == 0 ? 1
        : (capacity_ > max_elements / 2 ? max_elements : capacity_ * 2);
    auto expanded = std::make_unique<std::weak_ptr<const Fraction>[]>(new_capacity);
    for (std::size_t i = 0; i < size_; ++i) {
        expanded[i] = std::move(data_[i]);
    }
    data_ = std::move(expanded);
    capacity_ = new_capacity;
}

void FractionSelection::append(std::weak_ptr<const Fraction> value) {
    if (size_ == capacity_) {
        grow();
    }
    data_[size_++] = std::move(value);
}

std::weak_ptr<const Fraction> FractionSelection::at(std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Selection index out of range");
    }
    return data_[index];
}

std::size_t FractionSelection::size() const noexcept { return size_; }
std::size_t FractionSelection::capacity() const noexcept { return capacity_; }
bool FractionSelection::empty() const noexcept { return size_ == 0; }

std::ostream& operator<<(std::ostream& out, const FractionSelection& selection) {
    out << selection.size_ << '\n';
    for (std::size_t i = 0; i < selection.size_; ++i) {
        if (const auto record = selection.data_[i].lock()) {
            out << *record << '\n';
        } else {
            out << "expired\n";
        }
    }
    return out;
}

struct FractionTree::Node {
    explicit Node(const Fraction& value) : record(std::make_shared<Fraction>(value)) {}
    std::shared_ptr<const Fraction> record;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
};

FractionTree::FractionTree() noexcept = default;
FractionTree::~FractionTree() = default;

FractionTree::FractionTree(FractionTree&& other) noexcept
    : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {}

FractionTree& FractionTree::operator=(FractionTree&& other) noexcept {
    if (this != &other) {
        root_ = std::move(other.root_);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

std::unique_ptr<FractionTree::Node>& FractionTree::findSlot(const Fraction& key) noexcept {
    auto* slot = &root_;
    while (*slot) {
        Node& current = **slot;
        if (key < *current.record) {
            slot = &current.left;
        } else if (*current.record < key) {
            slot = &current.right;
        } else {
            break;
        }
    }
    return *slot;
}

bool FractionTree::insert(const Fraction& value) {
    auto& slot = findSlot(value);
    if (slot) {
        return false;
    }
    slot = std::make_unique<Node>(value);
    ++size_;
    return true;
}

bool FractionTree::erase(const Fraction& key) noexcept {
    auto& slot = findSlot(key);
    if (!slot) {
        return false;
    }
    if (slot->left && slot->right) {
        auto* successor = &slot->right;
        while ((*successor)->left) {
            successor = &(*successor)->left;
        }
        auto removed = std::move(*successor);
        slot->record = std::move(removed->record);
        *successor = std::move(removed->right);
    } else {
        auto removed = std::move(slot);
        slot = removed->left ? std::move(removed->left) : std::move(removed->right);
    }
    --size_;
    return true;
}

std::weak_ptr<const Fraction> FractionTree::find(const Fraction& key) const noexcept {
    const Node* current = root_.get();
    while (current) {
        if (key < *current->record) {
            current = current->left.get();
        } else if (*current->record < key) {
            current = current->right.get();
        } else {
            return current->record;
        }
    }
    return {};
}

std::size_t FractionTree::size() const noexcept { return size_; }

std::size_t FractionTree::heightOf(const Node* node) noexcept {
    if (node == nullptr) {
        return 0;
    }
    const auto left = heightOf(node->left.get());
    const auto right = heightOf(node->right.get());
    return 1 + (left > right ? left : right);
}

std::size_t FractionTree::height() const noexcept { return heightOf(root_.get()); }

void FractionTree::collect(const Node* node, const FractionCriterion* criterion,
                           bool reverse, FractionSelection& selection) {
    if (node == nullptr) {
        return;
    }
    collect((reverse ? node->right : node->left).get(), criterion, reverse, selection);
    if (criterion == nullptr || criterion->matches(*node->record)) {
        selection.append(node->record);
    }
    collect((reverse ? node->left : node->right).get(), criterion, reverse, selection);
}

FractionSelection FractionTree::select(const FractionCriterion& criterion) const {
    FractionSelection result;
    collect(root_.get(), &criterion, false, result);
    return result;
}

FractionSelection FractionTree::reverseOrder() const {
    FractionSelection result;
    collect(root_.get(), nullptr, true, result);
    return result;
}
