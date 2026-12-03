#include "Utf8.hpp"
#include <cctype>

namespace utf8
{
    // Переводит строку в нижний регистр.
    // Латиница - обычным способом, кириллица - разбором двухбайтовых кодов:
    //   А-П: D0 90..9F -> D0 B0..BF
    //   Р-Я: D0 A0..AF -> D1 80..8F
    //   Ё:   D0 81     -> D1 91
    std::string lower(const std::string &s)
    {
        std::string r;
        r.reserve(s.size());
        for (std::size_t i = 0; i < s.size(); ++i)
        {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if (c == 0xD0 && i + 1 < s.size())
            {
                unsigned char d = static_cast<unsigned char>(s[i + 1]);
                if (d >= 0x90 && d <= 0x9F)
                {
                    r += static_cast<char>(0xD0);
                    r += static_cast<char>(d + 0x20);
                    ++i;
                    continue;
                }
                if (d >= 0xA0 && d <= 0xAF)
                {
                    r += static_cast<char>(0xD1);
                    r += static_cast<char>(d - 0x20);
                    ++i;
                    continue;
                }
                if (d == 0x81)
                {
                    r += static_cast<char>(0xD1);
                    r += static_cast<char>(0x91);
                    ++i;
                    continue;
                }
            }
            if (c < 0x80)
                r += static_cast<char>(std::tolower(c));
            else
                r += static_cast<char>(c);
        }
        return r;
    }

    // Считает только "начальные" байты символов (продолжения 10xxxxxx пропускаем)
    std::size_t length(const std::string &s)
    {
        std::size_t n = 0;
        for (unsigned char c : s)
        {
            if ((c & 0xC0) != 0x80)
                ++n;
        }
        return n;
    }

    std::string padRight(const std::string &s, std::size_t width)
    {
        std::size_t len = length(s);
        return len >= width ? s : s + std::string(width - len, ' ');
    }

    std::string padLeft(const std::string &s, std::size_t width)
    {
        std::size_t len = length(s);
        return len >= width ? s : std::string(width - len, ' ') + s;
    }

    std::string cut(const std::string &s, std::size_t width)
    {
        if (length(s) <= width || width < 2)
            return s;
        std::string r;
        std::size_t n = 0;
        for (std::size_t i = 0; i < s.size(); ++i)
        {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if ((c & 0xC0) != 0x80)
            {
                if (n == width - 1)
                    break;
                ++n;
            }
            r += s[i];
        }
        return r + "…";
    }
}
