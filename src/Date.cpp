#include "Date.hpp"
#include "ui.hpp"
#include "Utf8.hpp"
#include <cctype>

#include <sstream>
#include <iomanip>
#include <limits>
#include <ctime>

// Конструктор с параметрами: создает дату и проверяет её на корректность
Date::Date(int d, int m, int y) : day(d), month(m), year(y)
{
    // Если передали некорректную дату (например, 31.02), сбрасываем на дефолт
    if (!isValid())
    {
        day = 1;
        month = 1;
        year = 2000;
    }
}

// Возвращает день
int Date::getDay() const { return day; }

// Возвращает месяц
int Date::getMonth() const { return month; }

// Возвращает год
int Date::getYear() const { return year; }

// Устанавливает новую дату с проверкой на корректность
void Date::setDate(int d, int m, int y)
{
    Date temp(d, m, y);
    if (temp.isValid())
    {
        day = d;
        month = m;
        year = y;
    }
}

// Проверяет, является ли год високосным
bool Date::isLeapYear(int y) const
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

// Возвращает количество дней в указанном месяце (с учетом високосного года)
int Date::daysInMonth(int m, int y) const
{
    if (m == 4 || m == 6 || m == 9 || m == 11)
        return 30;
    if (m == 2)
        return isLeapYear(y) ? 29 : 28;
    return 31;
}

// Проверяет, существует ли такая дата в календаре
bool Date::isValid() const
{
    if (year < 1900 || year > 2100)
        return false;
    if (month < 1 || month > 12)
        return false;
    if (day < 1 || day > daysInMonth(month, year))
        return false;
    return true;
}

// Преобразует дату в строку формата "ДД.ММ.ГГГГ"
std::string Date::toString() const
{
    std::ostringstream oss;
    // Форматируем так, чтобы было 01.05.2024, а не 1.5.2024
    oss << std::setfill('0') << std::setw(2) << day << "."
        << std::setfill('0') << std::setw(2) << month << "."
        << year;
    return oss.str();
}

// Создает объект даты из строки формата "ДД.ММ.ГГГГ"
Date Date::fromString(const std::string &str)
{
    Date d;
    std::istringstream iss(str);
    char dot1, dot2;
    int d_val, m_val, y_val;

    // Пытаемся прочитать формат DD.MM.YYYY
    if (iss >> d_val >> dot1 >> m_val >> dot2 >> y_val)
    {
        if (dot1 == '.' && dot2 == '.')
        {
            d.setDate(d_val, m_val, y_val);
        }
    }
    return d;
}

// Оператор равенства: сравнивает день, месяц и год
bool Date::operator==(const Date &other) const
{
    return day == other.day && month == other.month && year == other.year;
}

// Оператор неравенства
bool Date::operator!=(const Date &other) const
{
    return !(*this == other);
}

// Оператор "меньше" (используется для сортировки записей по дате)
bool Date::operator<(const Date &other) const
{
    if (year != other.year)
        return year < other.year;
    if (month != other.month)
        return month < other.month;
    return day < other.day;
}

// Оператор "меньше или равно"
bool Date::operator<=(const Date &other) const
{
    return *this < other || *this == other;
}

// Оператор "больше"
bool Date::operator>(const Date &other) const
{
    return !(*this <= other);
}

// Оператор "больше или равно"
bool Date::operator>=(const Date &other) const
{
    return !(*this < other);
}

// Короткое название дня недели (01.01.1970 - четверг)
std::string Date::weekdayShort() const
{
    static const char *names[7] = {"вс", "пн", "вт", "ср", "чт", "пт", "сб"};
    int n = ((toDayNumber() + 4) % 7 + 7) % 7;
    return names[n];
}

// Сегодняшняя дата
Date Date::today()
{
    std::time_t t = std::time(nullptr);
    std::tm *now = std::localtime(&t);
    return Date(now->tm_mday, now->tm_mon + 1, now->tm_year + 1900);
}

// Число дней от 01.01.1970 (алгоритм "days from civil")
int Date::toDayNumber() const
{
    int y = year;
    int m = month;
    y -= (m <= 2) ? 1 : 0;
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

// Обратное преобразование: номер дня -> дата
Date Date::fromDayNumber(int z)
{
    z += 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = z - era * 146097;
    int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int y = yoe + era * 400;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int mp = (5 * doy + 2) / 153;
    int d = doy - (153 * mp + 2) / 5 + 1;
    int m = mp + (mp < 10 ? 3 : -9);
    return Date(d, m, y + (m <= 2 ? 1 : 0));
}

// Разница в днях между двумя датами
int Date::daysBetween(const Date &a, const Date &b)
{
    return b.toDayNumber() - a.toDayNumber();
}

// Дата через n дней
Date Date::addDays(int n) const
{
    return fromDayNumber(toDayNumber() + n);
}

// Запрашивает дату у пользователя с консоли
void Date::inputFromConsole(const std::string &prompt)
{
    while (true)
    {
        std::string input = ui::readLine(prompt);

        // Enter, "now", "сегодня" - сегодняшняя дата
        std::string low = utf8::lower(input);
        if (input.empty() || low == "now" || low == "сегодня" || low == "today")
        {
            *this = today();
            return;
        }

        // "-1" - вчера, "-2" - позавчера и т.д.
        if (input[0] == '-' && input.size() > 1)
        {
            bool digits = true;
            for (std::size_t i = 1; i < input.size(); ++i)
            {
                if (!std::isdigit(static_cast<unsigned char>(input[i])))
                    digits = false;
            }
            if (digits && input.size() <= 5)
            {
                *this = today().addDays(-std::stoi(input.substr(1)));
                return;
            }
        }
        if (low == "вчера")
        {
            *this = today().addDays(-1);
            return;
        }

        // ДД.ММ.ГГГГ или ДД.ММ (тогда берём текущий год)
        std::istringstream iss(input);
        char dot1 = 0, dot2 = 0;
        int d_val = 0, m_val = 0, y_val = 0;
        if (iss >> d_val >> dot1 >> m_val && dot1 == '.')
        {
            if (iss >> dot2 >> y_val)
            {
                if (dot2 != '.')
                    y_val = 0;
            }
            else
            {
                y_val = today().getYear();
            }
            Date temp(d_val, m_val, y_val);
            // Конструктор при ошибке подставляет 01.01.2000, поэтому сверяем введённое
            if (temp.isValid() && temp.getDay() == d_val && temp.getMonth() == m_val)
            {
                *this = temp;
                return;
            }
        }

        ui::error("некорректная дата. Пример: 05.12.2026, Enter - сегодня.");
    }
}

// Выводит дату в консоль
void Date::print() const
{
    std::cout << toString();
}

// Сохраняет дату в бинарный файл (3 числа типа int)
void Date::save(std::ofstream &out) const
{
    out.write(reinterpret_cast<const char *>(&day), sizeof(int));
    out.write(reinterpret_cast<const char *>(&month), sizeof(int));
    out.write(reinterpret_cast<const char *>(&year), sizeof(int));
}

// Загружает дату из бинарного файла
void Date::load(std::ifstream &in)
{
    in.read(reinterpret_cast<char *>(&day), sizeof(int));
    in.read(reinterpret_cast<char *>(&month), sizeof(int));
    in.read(reinterpret_cast<char *>(&year), sizeof(int));
}

// Возвращает размер записи даты в файле (в байтах)
std::size_t Date::binarySize()
{
    return sizeof(int) * 3; // 12 байт
}