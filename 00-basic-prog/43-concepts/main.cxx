#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

// Используем сокращённый синтаксис шаблонов C++20
constexpr auto write_hello(std::output_iterator<char> auto out)
{
    constexpr std::string_view msg = "hello";
    return std::ranges::copy(msg, out).out;
}

int main()
{
    // 0. Запись в сырую память
    void* bytes      = operator new(1024);
    char* byte_chars = static_cast<char*>(bytes);
    char* out        = write_hello(byte_chars);
    *out = '\0'; // голая память поэтому нам надо самим явно добавить \0
    std::cout << "raw memory: " << byte_chars << "\n";
    operator delete(bytes, 1024);

    // 1. Запись в std::string через back_inserter
    std::string str;
    write_hello(std::back_inserter(str));
    std::cout << "string: " << str << '\n'; // String: Hello

    // 2. Запись в std::vector<char>
    std::vector<char> vec(5);
    write_hello(vec.begin());
    std::cout << std::string_view(vec.data(), vec.size()) << "\n";

    // 3. Прямой вывод в консоль через ostream_iterator
    std::cout << "stream: ";
    write_hello(std::ostream_iterator<char>(std::cout)); // Stream: Hello
    std::cout << '\n';
}
