#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--version") {
        std::cout << "DagFlow Lab 0.1.0\n";
        return 0;
    }
    std::cout << "DagFlow Lab — P0 scaffold\n"
              << "M1-M6 / E1-E3: not implemented yet.\n";
    return 0;
}
