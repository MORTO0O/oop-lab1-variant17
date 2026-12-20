#include "menu.h"
#include <iostream>

int main() {
    Cinema data;
    Commands write(data);
    Queries read(data);
    run_menu(std::cin, std::cout, write, read, default_registry());
}
