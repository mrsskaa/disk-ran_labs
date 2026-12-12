#include <iostream>
#define main dictionaryMain
#include AVL_SOURCE
#undef main
int main() {
    std::cout << "sizeof(Node)=" << sizeof(Node) << '\n';
    std::cout << "sizeof(std::string)=" << sizeof(std::string) << '\n';
    return 0;
}
