#pragma once

#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Film {
    int id;
    std::string title;
    std::string genre;
};

struct Show {
    int id;
    int film_id;
    std::string time;
    int base_price;
};

class Ticket {
public:
    Ticket(int id, int show_id, std::string kind)
        : id(id), show_id(show_id), kind(std::move(kind)) {}
    virtual ~Ticket() = default;
    virtual long long price(int base) const = 0;

    const int id;
    const int show_id;
    const std::string kind;
};

class RegularTicket final : public Ticket {
public:
    using Ticket::Ticket;
    long long price(int base) const override;
};

class ChildTicket final : public Ticket {
public:
    using Ticket::Ticket;
    long long price(int base) const override;
};

class VipTicket final : public Ticket {
public:
    using Ticket::Ticket;
    long long price(int base) const override;
};

struct TicketView {
    int id;
    int show_id;
    std::string kind;
    std::string title;
    std::string genre;
    std::string time;
    long long price;
};

class Criterion {
public:
    virtual ~Criterion() = default;
    virtual bool matches(const TicketView& row) const = 0;
};

class ByGenre final : public Criterion {
public:
    explicit ByGenre(std::string genre);
    bool matches(const TicketView& row) const override;
private:
    std::string genre_;
};

class ByTime final : public Criterion {
public:
    explicit ByTime(std::string time);
    bool matches(const TicketView& row) const override;
private:
    std::string time_;
};

class Cinema {
    friend class Commands;
    friend class Queries;
    std::map<int, Film> films_;
    std::map<int, Show> shows_;
    std::map<int, std::unique_ptr<Ticket>> tickets_;
};

enum class Mode { Add, Edit };

class Commands {
public:
    explicit Commands(Cinema& data) : data_(data) {}
    void save(Film film, Mode mode = Mode::Add);
    void save(Show show, Mode mode = Mode::Add);
    void save(std::unique_ptr<Ticket> ticket, Mode mode = Mode::Add);
    void remove_film(int id);
    void remove_show(int id);
    void remove_ticket(int id);
    std::size_t remove_if(const Criterion& criterion);
private:
    Cinema& data_;
};

class Queries {
public:
    explicit Queries(const Cinema& data) : data_(data) {}
    const Film& film(int id) const;
    const Show& show(int id) const;
    TicketView ticket(int id) const;
    const std::map<int, Film>& films() const { return data_.films_; }
    const std::map<int, Show>& shows() const { return data_.shows_; }
    std::vector<TicketView> tickets() const;
    std::vector<TicketView> select(const Criterion& criterion) const;
    std::size_t count(const Criterion& criterion) const;
    long long revenue() const;
    std::vector<TicketView> top(int n) const;
private:
    TicketView view(const Ticket& ticket) const;
    const Cinema& data_;
};
