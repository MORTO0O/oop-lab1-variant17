#include "menu.h"
#include <algorithm>
#include <charconv>
#include <iomanip>
#include <sstream>

Registry default_registry() {
    Registry registry;
    registry.add_type<RegularTicket>("regular");
    registry.add_type<ChildTicket>("child");
    registry.add_type<VipTicket>("vip");
    registry.add_filter<ByGenre>("genre");
    registry.add_filter<ByTime>("time");
    return registry;
}

namespace {

using Words = std::vector<std::string>;

void help(std::ostream& out, const Registry& registry) {
    out << "add/edit film ID TITLE GENRE\n"
        << "add/edit show ID FILM_ID HH:MM BASE_PRICE\n"
        << "add/edit ticket ID SHOW_ID TYPE\n"
        << "get/del TABLE ID | list TABLE | TABLE = film, show, ticket\n"
        << "find/count/erase FILTER VALUE | sum | top N | help | exit\n"
        << "Types:";
    for (const auto& item : registry.types) {
        out << ' ' << item.first;
    }
    out << "\nFilters:";
    for (const auto& item : registry.filters) {
        out << ' ' << item.first;
    }
    out << '\n';
}

Words split(const std::string& line) {
    std::istringstream input(line);
    Words words;
    while (input >> std::ws && !input.eof()) {
        std::string word;
        if (!(input >> std::quoted(word))) {
            throw std::invalid_argument("unclosed quote");
        }
        words.push_back(std::move(word));
    }
    return words;
}

void check_size(const Words& words, std::size_t expected) {
    if (words.size() != expected) {
        throw std::invalid_argument("wrong number of arguments");
    }
}

int number(const std::string& text) {
    int value;
    const char* end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::invalid_argument("expected an integer");
    }
    return value;
}

void print(std::ostream& out, const Film& film) {
    out << "film " << film.id << ' ' << std::quoted(film.title) << ' ' << film.genre << '\n';
}

void print(std::ostream& out, const Show& show) {
    out << "show " << show.id << ' ' << show.film_id << ' ' << show.time
        << ' ' << show.base_price << '\n';
}

void print(std::ostream& out, const TicketView& row) {
    out << "ticket " << row.id << ' ' << row.show_id << ' ' << row.kind
        << ' ' << std::quoted(row.title) << ' ' << row.genre << ' ' << row.time
        << " price=" << row.price << '\n';
}

void print_tickets(std::ostream& out, const std::vector<TicketView>& rows) {
    std::ranges::for_each(rows, [&](const auto& row) { print(out, row); });
    out << "rows = " << rows.size() << '\n';
}

void save(const Words& words, Commands& write, const Registry& registry) {
    Mode mode = words[0] == "add" ? Mode::Add : Mode::Edit;
    const auto& table = words.at(1);
    if (table == "film") {
        check_size(words, 5);
        write.save(Film{number(words[2]), words[3], words[4]}, mode);
    } else if (table == "show") {
        check_size(words, 6);
        write.save(Show{number(words[2]), number(words[3]), words[4], number(words[5])}, mode);
    } else if (table == "ticket") {
        check_size(words, 5);
        auto factory = registry.types.find(words[4]);
        if (factory == registry.types.end()) {
            throw std::invalid_argument("unknown ticket type");
        }
        write.save(factory->second(number(words[2]), number(words[3])), mode);
    } else {
        throw std::invalid_argument("unknown table");
    }
}

void by_id(const Words& words, std::ostream& out, Commands& write, const Queries& read) {
    check_size(words, 3);
    int id = number(words[2]);
    bool get = words[0] == "get";
    if (words[1] == "film") {
        if (get) print(out, read.film(id));
        else write.remove_film(id);
    } else if (words[1] == "show") {
        if (get) print(out, read.show(id));
        else write.remove_show(id);
    } else if (words[1] == "ticket") {
        if (get) print(out, read.ticket(id));
        else write.remove_ticket(id);
    } else {
        throw std::invalid_argument("unknown table");
    }
    if (!get) out << "ok\n";
}

void list(const Words& words, std::ostream& out, const Queries& read) {
    check_size(words, 2);
    if (words[1] == "film") {
        for (const auto& item : read.films()) print(out, item.second);
        out << "rows = " << read.films().size() << '\n';
    } else if (words[1] == "show") {
        for (const auto& item : read.shows()) print(out, item.second);
        out << "rows = " << read.shows().size() << '\n';
    } else if (words[1] == "ticket") {
        print_tickets(out, read.tickets());
    } else {
        throw std::invalid_argument("unknown table");
    }
}

}

void run_menu(std::istream& in, std::ostream& out, Commands& write,
              const Queries& read, const Registry& registry) {
    help(out, registry);
    std::string line;
    while (std::getline(in, line)) {
        try {
            if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);
            Words words = split(line);
            if (words.empty()) continue;
            const auto& command = words[0];
            if (command == "exit") {
                check_size(words, 1);
                break;
            } else if (command == "help") {
                check_size(words, 1);
                help(out, registry);
            } else if (command == "add" || command == "edit") {
                save(words, write, registry);
                out << "ok\n";
            } else if (command == "get" || command == "del") {
                by_id(words, out, write, read);
            } else if (command == "list") {
                list(words, out, read);
            } else if (command == "sum") {
                check_size(words, 1);
                out << "sum = " << read.revenue() << '\n';
            } else if (command == "top") {
                check_size(words, 2);
                print_tickets(out, read.top(number(words[1])));
            } else if (command == "find" || command == "count" || command == "erase") {
                check_size(words, 3);
                auto factory = registry.filters.find(words[1]);
                if (factory == registry.filters.end()) {
                    throw std::invalid_argument("unknown filter");
                }
                auto filter = factory->second(words[2]);
                if (command == "find") print_tickets(out, read.select(*filter));
                if (command == "count") out << "count = " << read.count(*filter) << '\n';
                if (command == "erase") out << "removed = " << write.remove_if(*filter) << '\n';
            } else {
                throw std::invalid_argument("unknown command");
            }
        } catch (const std::out_of_range&) {
            out << "error: missing record or argument\n";
        } catch (const std::exception& e) {
            out << "error: " << e.what() << '\n';
        }
    }
}
