#pragma once

#include "cinema.h"
#include <functional>
#include <iosfwd>

struct Registry {
    using TicketFactory = std::function<std::unique_ptr<Ticket>(int, int)>;
    using FilterFactory = std::function<std::unique_ptr<Criterion>(std::string)>;
    std::map<std::string, TicketFactory> types;
    std::map<std::string, FilterFactory> filters;

    template<class T>
    void add_type(const std::string& name) {
        types.emplace(name, [name](int id, int show_id) {
            return std::make_unique<T>(id, show_id, name);
        });
    }

    template<class T>
    void add_filter(const std::string& name) {
        filters.emplace(name, [](std::string value) {
            return std::make_unique<T>(std::move(value));
        });
    }
};

Registry default_registry();
void run_menu(std::istream& in, std::ostream& out, Commands& write,
              const Queries& read, const Registry& registry);
