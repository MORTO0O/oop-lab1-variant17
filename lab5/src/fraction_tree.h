#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>

class Fraction {
public:
    explicit Fraction(std::int32_t numerator, std::int32_t denominator = 1);
    Fraction(const Fraction& other) noexcept;
    Fraction(Fraction&& other) noexcept;
    Fraction& operator=(const Fraction&) = default;
    Fraction& operator=(Fraction&&) = default;
    ~Fraction();

    std::int64_t numerator() const noexcept;
    std::int64_t denominator() const noexcept;
    bool operator<(const Fraction& other) const noexcept;
    bool operator==(const Fraction& other) const noexcept;
    static std::size_t liveCount() noexcept;
    friend std::ostream& operator<<(std::ostream& out, const Fraction& value);

private:
    std::int64_t numerator_;
    std::int64_t denominator_;
    static std::size_t live_;
};

class FractionCriterion {
public:
    virtual ~FractionCriterion() = default;
    virtual bool matches(const Fraction& value) const = 0;
};

class FractionRange final : public FractionCriterion {
public:
    FractionRange(const Fraction& lower, const Fraction& upper);
    bool matches(const Fraction& value) const noexcept override;

private:
    Fraction lower_;
    Fraction upper_;
};

class AllFractions final : public FractionCriterion {
public:
    bool matches(const Fraction& value) const noexcept override;
};

class FractionSelection {
public:
    FractionSelection() noexcept = default;
    FractionSelection(const FractionSelection& other);
    FractionSelection(FractionSelection&& other) noexcept;
    FractionSelection& operator=(const FractionSelection& other);
    FractionSelection& operator=(FractionSelection&& other) noexcept;
    ~FractionSelection() = default;

    void swap(FractionSelection& other) noexcept;
    void append(std::weak_ptr<const Fraction> value);
    std::weak_ptr<const Fraction> at(std::size_t index) const;
    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;
    friend std::ostream& operator<<(std::ostream& out, const FractionSelection& selection);

private:
    void grow();
    std::unique_ptr<std::weak_ptr<const Fraction>[]> data_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

class FractionTree {
public:
    FractionTree() noexcept;
    ~FractionTree();
    FractionTree(const FractionTree&) = delete;
    FractionTree& operator=(const FractionTree&) = delete;
    FractionTree(FractionTree&& other) noexcept;
    FractionTree& operator=(FractionTree&& other) noexcept;

    bool insert(const Fraction& value);
    bool erase(const Fraction& key) noexcept;
    std::weak_ptr<const Fraction> find(const Fraction& key) const noexcept;
    std::size_t size() const noexcept;
    std::size_t height() const noexcept;
    FractionSelection select(const FractionCriterion& criterion) const;
    FractionSelection reverseOrder() const;

private:
    struct Node;
    std::unique_ptr<Node>& findSlot(const Fraction& key) noexcept;
    static std::size_t heightOf(const Node* node) noexcept;
    static void collect(const Node* node, const FractionCriterion* criterion,
                        bool reverse, FractionSelection& selection);
    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};
