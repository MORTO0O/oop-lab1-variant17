#include "menu.h"
#include <gtest/gtest.h>
#include <limits>
#include <sstream>

namespace {

class CinemaTest : public testing::Test {
protected:
    Cinema data;
    Commands write{data};
    Queries read{data};
    Registry registry = default_registry();

    void SetUp() override {
        write.save(Film{1, "Ice Age", "family"});
        write.save(Film{2, "Dune", "sci-fi"});
        write.save(Show{10, 1, "10:30", 301});
        write.save(Show{20, 2, "20:00", 500});
        write.save(registry.types.at("regular")(1, 10));
        write.save(registry.types.at("child")(2, 10));
        write.save(registry.types.at("vip")(3, 20));
    }
};

TEST_F(CinemaTest, FindsAllThreeKindsOfRecord) {
    EXPECT_EQ(read.film(1).title, "Ice Age");
    EXPECT_EQ(read.show(20).film_id, 2);
    EXPECT_EQ(read.ticket(3).title, "Dune");
    EXPECT_EQ(read.ticket(3).time, "20:00");
}

TEST_F(CinemaTest, TicketClassesCalculateDifferentPrices) {
    EXPECT_EQ(read.ticket(1).price, 301);
    EXPECT_EQ(read.ticket(2).price, 151);
    EXPECT_EQ(read.ticket(3).price, 1000);
}

TEST_F(CinemaTest, VipPriceDoesNotOverflowInt) {
    write.save(Show{20, 2, "23:59", std::numeric_limits<int>::max()}, Mode::Edit);
    EXPECT_EQ(read.ticket(3).price, 2LL * std::numeric_limits<int>::max());
}

TEST_F(CinemaTest, EditUsesCurrentFilmAndShowForSearch) {
    write.save(Film{1, "New name", "comedy"}, Mode::Edit);
    write.save(Show{10, 1, "00:00", 100}, Mode::Edit);
    EXPECT_EQ(read.ticket(1).title, "New name");
    EXPECT_EQ(read.ticket(2).price, 50);
    EXPECT_EQ(read.count(ByTime("00:00")), 2u);
    EXPECT_EQ(read.count(ByGenre("family")), 0u);
}

TEST_F(CinemaTest, ReplacesTicketWhileKeepingItsId) {
    write.save(registry.types.at("child")(3, 10), Mode::Edit);
    EXPECT_EQ(read.ticket(3).kind, "child");
    EXPECT_EQ(read.ticket(3).show_id, 10);
    EXPECT_EQ(read.tickets().size(), 3u);
}

TEST_F(CinemaTest, RejectsDuplicateIdsWithoutReplacingData) {
    EXPECT_THROW(write.save(Film{1, "Other", "news"}), std::invalid_argument);
    EXPECT_THROW(write.save(Show{10, 2, "11:00", 1}), std::invalid_argument);
    EXPECT_THROW(write.save(registry.types.at("vip")(1, 20)), std::invalid_argument);
    EXPECT_EQ(read.ticket(1).price, 301);
    EXPECT_EQ(read.ticket(1).title, "Ice Age");
}

TEST_F(CinemaTest, EditCannotCreateMissingRecords) {
    EXPECT_THROW(write.save(Film{4, "Other", "news"}, Mode::Edit), std::invalid_argument);
    EXPECT_THROW(write.save(Show{40, 2, "11:00", 1}, Mode::Edit), std::invalid_argument);
    EXPECT_THROW(write.save(registry.types.at("vip")(4, 20), Mode::Edit), std::invalid_argument);
    EXPECT_THROW(read.ticket(4), std::out_of_range);
}

TEST_F(CinemaTest, RejectsBrokenReferencesAndPreservesTheOldTicket) {
    EXPECT_THROW(write.save(Show{30, 30, "11:00", 200}), std::invalid_argument);
    EXPECT_THROW(write.save(registry.types.at("vip")(1, 99), Mode::Edit), std::invalid_argument);
    EXPECT_EQ(read.ticket(1).show_id, 10);
}

TEST_F(CinemaTest, RejectsInvalidData) {
    EXPECT_THROW(write.save(Film{0, "Other", "news"}), std::invalid_argument);
    EXPECT_THROW(write.save(Film{3, "  ", "genre"}), std::invalid_argument);
    EXPECT_THROW(write.save(Show{30, 1, "11:00", 0}), std::invalid_argument);
    EXPECT_THROW(write.save(Show{30, 1, "24:00", 500}), std::invalid_argument);
    EXPECT_THROW(write.save(Show{30, 1, "9:61", 500}), std::invalid_argument);
    EXPECT_THROW(write.save(nullptr), std::invalid_argument);
    EXPECT_THROW(ByTime("10:60"), std::invalid_argument);
    EXPECT_THROW(ByGenre(""), std::invalid_argument);
}

TEST_F(CinemaTest, CannotDeleteAReferencedRecord) {
    EXPECT_THROW(write.remove_film(1), std::invalid_argument);
    EXPECT_THROW(write.remove_show(10), std::invalid_argument);
    EXPECT_EQ(read.ticket(2).title, "Ice Age");
}

TEST_F(CinemaTest, DeletesInDependencyOrder) {
    write.remove_ticket(3);
    write.remove_show(20);
    write.remove_film(2);
    EXPECT_THROW(read.ticket(3), std::out_of_range);
    EXPECT_THROW(read.show(20), std::out_of_range);
    EXPECT_THROW(read.film(2), std::out_of_range);
    EXPECT_THROW(write.remove_ticket(3), std::out_of_range);
}

TEST_F(CinemaTest, SelectsByGenreAndCountsByTime) {
    auto rows = read.select(ByGenre("family"));
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_EQ(rows[0].id, 1);
    EXPECT_EQ(rows[1].id, 2);
    EXPECT_EQ(read.count(ByTime("20:00")), 1u);
    EXPECT_TRUE(read.select(ByGenre("missing")).empty());
}

TEST_F(CinemaTest, RevenueUsesEachTicketsPrice) {
    EXPECT_EQ(read.revenue(), 1452);
    write.remove_ticket(2);
    EXPECT_EQ(read.revenue(), 1301);
}

TEST_F(CinemaTest, TopSortsByPriceThenById) {
    write.save(registry.types.at("regular")(4, 10));
    auto rows = read.top(3);
    ASSERT_EQ(rows.size(), 3u);
    EXPECT_EQ(rows[0].id, 3);
    EXPECT_EQ(rows[1].id, 1);
    EXPECT_EQ(rows[2].id, 4);
    EXPECT_EQ(read.top(100).size(), 4u);
    EXPECT_TRUE(read.top(0).empty());
    EXPECT_THROW(read.top(-1), std::invalid_argument);
}

TEST_F(CinemaTest, ConditionalDeletionPreservesOtherRowsAndBothShows) {
    EXPECT_EQ(write.remove_if(ByTime("10:30")), 2u);
    EXPECT_EQ(write.remove_if(ByTime("10:30")), 0u);
    ASSERT_EQ(read.tickets().size(), 1u);
    EXPECT_EQ(read.ticket(3).price, 1000);
    EXPECT_EQ(read.show(10).film_id, 1);
}

TEST(Cinema, EmptyDataSupportsAllReports) {
    Cinema data;
    Queries read(data);
    EXPECT_EQ(read.revenue(), 0);
    EXPECT_EQ(read.count(ByTime("12:00")), 0u);
    EXPECT_TRUE(read.top(1).empty());
    EXPECT_TRUE(read.select(ByGenre("family")).empty());
}

class FreeTicket final : public Ticket {
public:
    using Ticket::Ticket;
    long long price(int) const override { return 0; }
};

class ByTitle final : public Criterion {
public:
    explicit ByTitle(std::string title) : title_(std::move(title)) {}
    bool matches(const TicketView& row) const override { return row.title == title_; }
private:
    std::string title_;
};

TEST_F(CinemaTest, NewClassesAppearInMenuAndWorkWithoutChangingIt) {
    registry.add_type<FreeTicket>("free");
    registry.add_filter<ByTitle>("by-title");
    std::istringstream input("add ticket 4 20 free\ncount by-title Dune\nfind by-title Dune\nexit\n");
    std::ostringstream out;
    run_menu(input, out, write, read, registry);
    EXPECT_EQ(read.ticket(4).price, 0);
    EXPECT_NE(out.str().find("count = 2"), std::string::npos);
    EXPECT_NE(out.str().find("ticket 4 20 free"), std::string::npos);
    EXPECT_NE(out.str().find("by-title"), std::string::npos);
}

TEST_F(CinemaTest, MenuRejectsBadCommandsBeforeChangingAnything) {
    std::istringstream input("del ticket 1 extra\nadd ticket 4 20 unknown\n"
                             "erase unknown family\nedit show 10 1 08:00 10x\nsum\nexit\n");
    std::ostringstream out;
    run_menu(input, out, write, read, registry);
    EXPECT_EQ(read.revenue(), 1452);
    EXPECT_NE(out.str().find("error"), std::string::npos);
    EXPECT_NE(out.str().find("sum = 1452"), std::string::npos);
}

TEST(Cinema, MenuHandlesQuotedTitlesAndCompleteLifecycle) {
    Cinema data;
    Commands write(data);
    Queries read(data);
    std::istringstream input("\xEF\xBB\xBF" "add film 1 \"Ice Age\" family\nadd show 10 1 09:00 300\n"
                             "add ticket 1 10 vip\nedit ticket 1 10 child\nget ticket 1\n"
                             "top 1\nerase genre family\ndel show 10\ndel film 1\nexit\n");
    std::ostringstream out;
    run_menu(input, out, write, read, default_registry());
    EXPECT_EQ(out.str().find("error"), std::string::npos);
    EXPECT_NE(out.str().find("Ice Age"), std::string::npos);
    EXPECT_NE(out.str().find("price=150"), std::string::npos);
    EXPECT_NE(out.str().find("removed = 1"), std::string::npos);
    EXPECT_TRUE(read.films().empty());
    EXPECT_TRUE(read.shows().empty());
    EXPECT_TRUE(read.tickets().empty());
}

TEST_F(CinemaTest, MenuEditsAndListsFilmsAndShows) {
    std::istringstream input("edit film 2 \"Dune Part Two\" action\nedit show 20 2 21:00 450\n"
                             "list film\nlist show\nlist ticket\nget film 2\nget show 20\n"
                             "count genre action\nfind time 21:00\nexit\n");
    std::ostringstream out;
    run_menu(input, out, write, read, registry);
    EXPECT_EQ(out.str().find("error"), std::string::npos);
    EXPECT_NE(out.str().find("film 2 \"Dune Part Two\""), std::string::npos);
    EXPECT_NE(out.str().find("show 20 2 21:00 450"), std::string::npos);
    EXPECT_NE(out.str().find("count = 1"), std::string::npos);
    EXPECT_NE(out.str().find("price=900"), std::string::npos);
}

}
