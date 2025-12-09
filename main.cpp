#include <iostream>
#include <cpr/cpr.h>

int main() {
    auto lang = "C++";
    std::cout << "Hello and welcome to " << lang << "!\n";

    std::string input;
    getline(std::cin, input);
    std::cout << "You entered \"" << input << "\"\n";

    auto res = cpr::Get(cpr::Url{"https://www.youtube.com"});
    std::cout << res.text;
    return 0;

 }
