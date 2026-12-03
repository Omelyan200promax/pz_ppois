#include "WaterRecord.hpp"

#include <iomanip> // std::fixed, std::setprecision
#include <limits>  // std::numeric_limits
#include <string>
#include "ui.hpp"

// Конструктор: создает запись о воде с указанным объемом (в мл)
WaterRecord::WaterRecord(double amount_)
{
    setAmount(amount_);
}

// Возвращает количество выпитой воды (в мл)
double WaterRecord::getAmount() const { return amount; }

// Устанавливает количество воды (с проверкой на отрицательные значения)
void WaterRecord::setAmount(double v)
{
    if (v >= 0.0)
        amount = v;
}

// Добавляет объем воды к уже выпитому (например, выпил еще стакан)
void WaterRecord::add(double v)
{
    if (v >= 0.0)
        amount += v;
}

// Запрашивает у пользователя общее количество выпитой воды с консоли
void WaterRecord::inputFromConsole()
{
    amount = ui::readDouble("Сколько воды выпито за день, всего (мл): ", 0.0, 10000.0);
}

// Выводит информацию о выпитой воде (и норму, если она передана)
void WaterRecord::print(double norm) const
{
    std::cout << "Вода: " << ui::num(amount, 0) << " мл";
    if (norm > 0.0)
        std::cout << ui::dim(" из " + ui::num(norm, 0)) << "  " << ui::bar(amount / norm, 12);
    std::cout << "\n";
}

// Сохраняет запись о воде в бинарный файл
void WaterRecord::save(std::ofstream &out) const
{
    out.write(reinterpret_cast<const char *>(&amount), sizeof(double));
}

// Загружает запись о воде из бинарного файла
void WaterRecord::load(std::ifstream &in)
{
    in.read(reinterpret_cast<char *>(&amount), sizeof(double));
}

// Возвращает размер записи о воде в файле (в байтах)
std::size_t WaterRecord::binarySize()
{
    return sizeof(double);
}