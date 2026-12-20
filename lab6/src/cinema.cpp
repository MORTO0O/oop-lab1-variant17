#include "cinema.h"
#include <algorithm>
#include <iterator>
#include <numeric>

namespace {

void check_text(const std::string& value) {
    if (value.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("empty title or genre");
    }
}

void check_time(const std::string& time) {
    auto digit = [](char c) { return c >= '0' && c <= '9'; };
    if (time.size() != 5 || time[2] != ':' || !digit(time[0]) || !digit(time[1])
        || !digit(time[3]) || !digit(time[4]) || time.substr(0, 2) > "23" || time[3] > '5') {
        throw std::invalid_argument("expected HH:MM from 00:00 to 23:59");
    }
}

template<class T>
void store(std::map<int, T>& table, int id, T record, Mode mode) {
    if (id <= 0) {
        throw std::invalid_argument("id must be positive");
    }
    bool exists = table.contains(id);
    if (mode == Mode::Add && exists) {
        throw std::invalid_argument("duplicate id");
    }
    if (mode == Mode::Edit && !exists) {
        throw std::invalid_argument("cannot edit a missing record");
    }
    table.insert_or_assign(id, std::move(record));
}

template<class T>
void remove_record(std::map<int, T>& table, int id) {
    if (table.erase(id) == 0) {
        throw std::out_of_range("record not found");
    }
}

}

long long RegularTicket::price(int base) const {
    return base;
}

long long ChildTicket::price(int base) const {
    return (base + 1LL) / 2;
}

long long VipTicket::price(int base) const {
    return 2LL * base;
}

ByGenre::ByGenre(std::string genre) : genre_(std::move(genre)) {
    check_text(genre_);
}

bool ByGenre::matches(const TicketView& row) const {
    return row.genre == genre_;
}

ByTime::ByTime(std::string time) : time_(std::move(time)) {
    check_time(time_);
}

bool ByTime::matches(const TicketView& row) const {
    return row.time == time_;
}

void Commands::save(Film film, Mode mode) {
    check_text(film.title);
    check_text(film.genre);
    store(data_.films_, film.id, std::move(film), mode);
}

void Commands::save(Show show, Mode mode) {
    check_time(show.time);
    if (show.base_price <= 0) {
        throw std::invalid_argument("price must be positive");
    }
    if (!data_.films_.contains(show.film_id)) {
        throw std::invalid_argument("film not found");
    }
    store(data_.shows_, show.id, std::move(show), mode);
}

void Commands::save(std::unique_ptr<Ticket> ticket, Mode mode) {
    if (!ticket || !data_.shows_.contains(ticket->show_id)) {
        throw std::invalid_argument("missing ticket or show");
    }
    int id = ticket->id;
    store(data_.tickets_, id, std::move(ticket), mode);
}

void Commands::remove_film(int id) {
    if (std::ranges::any_of(data_.shows_, [id](const auto& item) {
        return item.second.film_id == id;
    })) {
        throw std::invalid_argument("film still has shows");
    }
    remove_record(data_.films_, id);
}

void Commands::remove_show(int id) {
    if (std::ranges::any_of(data_.tickets_, [id](const auto& item) {
        return item.second->show_id == id;
    })) {
        throw std::invalid_argument("show still has tickets");
    }
    remove_record(data_.shows_, id);
}

void Commands::remove_ticket(int id) {
    remove_record(data_.tickets_, id);
}

std::size_t Commands::remove_if(const Criterion& criterion) {
    auto rows = Queries(data_).select(criterion);
    for (const auto& row : rows) {
        remove_ticket(row.id);
    }
    return rows.size();
}

const Film& Queries::film(int id) const {
    return data_.films_.at(id);
}

const Show& Queries::show(int id) const {
    return data_.shows_.at(id);
}

TicketView Queries::view(const Ticket& ticket) const {
    const Show& session = show(ticket.show_id);
    const Film& movie = film(session.film_id);
    return {ticket.id, ticket.show_id, ticket.kind, movie.title, movie.genre,
            session.time, ticket.price(session.base_price)};
}

TicketView Queries::ticket(int id) const {
    return view(*data_.tickets_.at(id));
}

std::vector<TicketView> Queries::tickets() const {
    std::vector<TicketView> rows;
    rows.reserve(data_.tickets_.size());
    std::ranges::transform(data_.tickets_, std::back_inserter(rows), [this](const auto& item) {
        return view(*item.second);
    });
    return rows;
}

std::vector<TicketView> Queries::select(const Criterion& criterion) const {
    auto rows = tickets();
    std::erase_if(rows, [&](const TicketView& row) { return !criterion.matches(row); });
    return rows;
}

std::size_t Queries::count(const Criterion& criterion) const {
    return std::ranges::count_if(data_.tickets_, [&](const auto& item) {
        return criterion.matches(view(*item.second));
    });
}

long long Queries::revenue() const {
    return std::accumulate(data_.tickets_.begin(), data_.tickets_.end(), 0LL,
        [this](long long sum, const auto& item) {
            const Ticket& ticket = *item.second;
            return sum + ticket.price(show(ticket.show_id).base_price);
        });
}

std::vector<TicketView> Queries::top(int n) const {
    if (n < 0) {
        throw std::invalid_argument("N must be non-negative");
    }
    auto rows = tickets();
    std::stable_sort(rows.begin(), rows.end(), [](const TicketView& a, const TicketView& b) {
        return a.price > b.price;
    });
    if (static_cast<std::size_t>(n) < rows.size()) {
        rows.resize(n);
    }
    return rows;
}
