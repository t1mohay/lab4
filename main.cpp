#include "HashMap.hpp"

#include <iostream>
#include <string>

int main()
{
    HashMap<std::string, int> stock;
    stock.insert("apple", 3);
    stock.insert("pear", 2);
    ++stock["apple"];

    const auto apple = stock.find("apple");
    if (apple != stock.end())
    {
        std::cout << apple->first << ": " << apple->second << '\n';
    }

    std::cout << "pear: " << stock.at("pear") << '\n';
    return 0;
}
