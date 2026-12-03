#ifndef UTF8_HPP
#define UTF8_HPP

#include <string>

/*
 Небольшие функции для работы с русским текстом в UTF-8.
 Обычные std::tolower и std::setw работают по байтам, а русская буква
 в UTF-8 занимает 2 байта, поэтому поиск без учёта регистра и выравнивание
 колонок на кириллице без этого не работают.
 */
namespace utf8
{
    // Строка в нижнем регистре (латиница и кириллица)
    std::string lower(const std::string &s);

    // Длина строки в символах (а не в байтах)
    std::size_t length(const std::string &s);

    // Дополнить пробелами справа/слева до width символов
    std::string padRight(const std::string &s, std::size_t width);
    std::string padLeft(const std::string &s, std::size_t width);

    // Обрезать до width символов (с многоточием, если пришлось резать)
    std::string cut(const std::string &s, std::size_t width);
}

#endif // UTF8_HPP
