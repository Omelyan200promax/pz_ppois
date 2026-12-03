#include "ui.hpp"
#include "Utf8.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#define PZ_ISATTY _isatty
#define PZ_FILENO _fileno
#else
#include <unistd.h>
#define PZ_ISATTY isatty
#define PZ_FILENO fileno
#endif

namespace ui
{
    namespace
    {
        bool useColor = false;
        bool useAscii = false; // PZ_ASCII=1 заменяет █░ на #-

        std::string paint(const char *code, const std::string &s)
        {
            if (!useColor)
                return s;
            return std::string("\033[") + code + "m" + s + "\033[0m";
        }

        std::string trim(const std::string &s)
        {
            std::size_t a = s.find_first_not_of(" \t\r\n");
            if (a == std::string::npos)
                return "";
            std::size_t b = s.find_last_not_of(" \t\r\n");
            return s.substr(a, b - a + 1);
        }

        // Разбор числа: принимает запятую как разделитель, не принимает мусор после числа
        bool parseDouble(const std::string &raw, double &out)
        {
            std::string s = trim(raw);
            if (s.empty())
                return false;
            std::replace(s.begin(), s.end(), ',', '.');
            char *end = nullptr;
            double v = std::strtod(s.c_str(), &end);
            if (end == s.c_str() || *end != '\0' || !std::isfinite(v))
                return false;
            out = v;
            return true;
        }

        std::string rangeText(double min, double max)
        {
            std::ostringstream o;
            o << num(min, (min == std::floor(min)) ? 0 : 1) << " до "
              << num(max, (max == std::floor(max)) ? 0 : 1);
            return o.str();
        }
    }

    void init()
    {
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        bool vt = false;
        if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode))
            vt = SetConsoleMode(h, mode | 0x0004) != 0; // ENABLE_VIRTUAL_TERMINAL_PROCESSING
        useColor = vt;
#else
        useColor = PZ_ISATTY(PZ_FILENO(stdout)) != 0;
#endif
        if (std::getenv("NO_COLOR"))
            useColor = false;
        if (std::getenv("PZ_ASCII"))
            useAscii = true;
    }

    std::string bold(const std::string &s) { return paint("1", s); }
    std::string dim(const std::string &s) { return paint("2", s); }
    std::string red(const std::string &s) { return paint("31", s); }
    std::string green(const std::string &s) { return paint("32", s); }
    std::string yellow(const std::string &s) { return paint("33", s); }
    std::string cyan(const std::string &s) { return paint("36", s); }

    void title(const std::string &text)
    {
        std::cout << "\n" << paint("1;36", text) << "\n\n";
    }

    void section(const std::string &text)
    {
        std::cout << bold(text) << "\n";
    }

    void hint(const std::string &text)
    {
        std::cout << dim(text) << "\n";
    }

    void ok(const std::string &text) { std::cout << green(text) << "\n"; }
    void warn(const std::string &text) { std::cout << yellow("Внимание: " + text) << "\n"; }
    void error(const std::string &text) { std::cout << red("Ошибка: " + text) << "\n"; }

    void menuItem(int n, const std::string &text)
    {
        std::cout << "  " << cyan(std::to_string(n)) << "  " << text << "\n";
    }

    void row(const std::string &label, const std::string &value, int labelWidth)
    {
        std::cout << "  " << dim(utf8::padRight(label, static_cast<std::size_t>(labelWidth))) << value << "\n";
    }

    std::string bar(double ratio, int width)
    {
        if (ratio < 0.0 || !std::isfinite(ratio))
            ratio = 0.0;
        int filled = static_cast<int>(std::lround(std::min(ratio, 1.0) * width));
        const char *full = useAscii ? "#" : "█";
        const char *empty = useAscii ? "-" : "░";

        std::string f, e;
        for (int i = 0; i < filled; ++i)
            f += full;
        for (int i = filled; i < width; ++i)
            e += empty;

        // Зелёный - около нормы, жёлтый - заметное отклонение, красный - сильное
        const char *color = "32";
        if (ratio < 0.7 || ratio > 1.3)
            color = "31";
        else if (ratio < 0.9 || ratio > 1.1)
            color = "33";
        return paint(color, f) + dim(e);
    }

    std::string num(double v, int precision)
    {
        std::ostringstream o;
        o << std::fixed << std::setprecision(precision) << v;
        return o.str();
    }

    std::string readLine(const std::string &prompt)
    {
        std::cout << prompt << std::flush;
        std::string s;
        if (!std::getline(std::cin, s))
            throw InputClosed();
        return trim(s);
    }

    double readDouble(const std::string &prompt, double min, double max)
    {
        while (true)
        {
            double v = 0.0;
            if (!parseDouble(readLine(prompt), v))
            {
                error("введите число.");
                continue;
            }
            if (v < min || v > max)
            {
                error("значение должно быть от " + rangeText(min, max) + ".");
                continue;
            }
            return v;
        }
    }

    int readInt(const std::string &prompt, int min, int max)
    {
        while (true)
        {
            double v = 0.0;
            if (!parseDouble(readLine(prompt), v) || v != std::floor(v))
            {
                error("введите целое число.");
                continue;
            }
            if (v < min || v > max)
            {
                error("введите число от " + std::to_string(min) + " до " + std::to_string(max) + ".");
                continue;
            }
            return static_cast<int>(v);
        }
    }

    bool askYesNo(const std::string &prompt)
    {
        while (true)
        {
            std::string s = utf8::lower(readLine(prompt + " (1 - да, 0 - нет): "));
            if (s == "1" || s == "д" || s == "да" || s == "y" || s == "yes")
                return true;
            if (s == "0" || s == "н" || s == "нет" || s == "n" || s == "no")
                return false;
            error("введите 1 (да) или 0 (нет).");
        }
    }

    int choose(const std::string &prompt, const std::vector<std::string> &options)
    {
        for (std::size_t i = 0; i < options.size(); ++i)
            menuItem(static_cast<int>(i + 1), options[i]);
        return readInt(prompt, 1, static_cast<int>(options.size()));
    }

    std::vector<int> readIntList(const std::string &prompt, int min, int max)
    {
        while (true)
        {
            std::string s = readLine(prompt);
            for (char &c : s)
            {
                if (c == ',' || c == ';')
                    c = ' ';
            }
            std::istringstream in(s);
            std::vector<int> result;
            std::string tok;
            bool bad = false;
            while (in >> tok)
            {
                double v = 0.0;
                if (!parseDouble(tok, v) || v != std::floor(v))
                {
                    bad = true;
                    break;
                }
                int n = static_cast<int>(v);
                if (n == 0)
                    continue;
                if (n < min || n > max)
                {
                    bad = true;
                    break;
                }
                if (std::find(result.begin(), result.end(), n) == result.end())
                    result.push_back(n);
            }
            if (bad)
            {
                error("введите номера из списка через запятую (например: 1,3) или 0.");
                continue;
            }
            std::sort(result.begin(), result.end());
            return result;
        }
    }

    void pause()
    {
        readLine(dim("Нажмите Enter, чтобы продолжить..."));
    }
}
