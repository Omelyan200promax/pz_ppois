
#include "PhysicalActivity.hpp"
#include <iostream>
#include <cstring>   // std::strncpy, std::strcmp
#include <iomanip>   // std::setw, std::fixed, std::setprecision
#include <limits>    // std::numeric_limits
#include <algorithm> // std::transform
#include "ui.hpp"
#include "Utf8.hpp"

// Возвращает множитель для MET в зависимости от интенсивности (низкая - 0.8, средняя - 1.0, высокая - 1.2)
double intensityFactor(Intensity i)
{
    switch (i)
    {
    case Intensity::Low:
        return 0.8;
    case Intensity::Medium:
        return 1.0;
    case Intensity::High:
        return 1.2;
    }
    return 1.0;
}

// Возвращает текстовое название интенсивности для вывода в консоль
std::string intensityName(Intensity i)
{
    switch (i)
    {
    case Intensity::Low:
        return "низкая";
    case Intensity::Medium:
        return "средняя";
    case Intensity::High:
        return "высокая";
    }
    return "?";
}

// Конструктор: создает активность с заданными параметрами
PhysicalActivity::PhysicalActivity(const std::string &name_, double met_, double minutes_, Intensity intensity_) : intensity(intensity_)
{
    setName(name_);
    setMet(met_);
    setMinutes(minutes_);
}

// Возвращает название активности
std::string PhysicalActivity::getName() const { return std::string(name); }

// Возвращает MET активности
double PhysicalActivity::getMet() const { return met; }

// Возвращает длительность активности в минутах
double PhysicalActivity::getMinutes() const { return minutes; }

// Возвращает интенсивность активности
Intensity PhysicalActivity::getIntensity() const { return intensity; }

// Устанавливает название активности (обрезает до безопасной длины)
void PhysicalActivity::setName(const std::string &newName)
{
    // Обрезаем до NAME_SIZE - 1 символа, чтобы остался '\0'
    std::strncpy(name, newName.c_str(), NAME_SIZE - 1);
    name[NAME_SIZE - 1] = '\0';
}

// Устанавливает MET активности (с проверкой на отрицательные значения)
void PhysicalActivity::setMet(double v)
{
    if (v >= 0.0)
        met = v;
}

// Устанавливает длительность активности в минутах (с проверкой на отрицательные значения)
void PhysicalActivity::setMinutes(double v)
{
    if (v >= 0.0)
        minutes = v;
}

// Устанавливает интенсивность активности
void PhysicalActivity::setIntensity(Intensity i)
{
    intensity = i;
}

// Рассчитывает сожженные калории, используя время и интенсивность, сохраненные в объекте
double PhysicalActivity::calcKcal(double weightKg) const
{
    return calcKcal(weightKg, minutes, intensity);
}

// Расход калорий НАД уровнем покоя: (MET * множитель - 1) * вес * время (в часах).
// Единицу вычитаем потому, что 1 MET - это покой, а расход покоя уже заложен
// в норму калорий (BMR * 1.2). Без вычитания он считался бы дважды.
double PhysicalActivity::calcKcal(double weightKg, double minutes_, Intensity intensity_) const
{
    if (weightKg < 0.0 || minutes_ < 0.0)
        return 0.0;
    double net = met * intensityFactor(intensity_) - 1.0;
    if (net < 0.0)
        net = 0.0;
    return net * weightKg * (minutes_ / 60.0);
}

// Оператор "меньше": алфавитная сортировка без учёта регистра (в том числе для кириллицы)
bool PhysicalActivity::operator<(const PhysicalActivity &other) const
{
    return utf8::lower(name) < utf8::lower(other.name);
}

// Оператор равенства: сравнивает активности по названию
bool PhysicalActivity::operator==(const PhysicalActivity &other) const
{
    return std::strcmp(name, other.name) == 0;
}

// Запрашивает у пользователя название и MET для добавления активности в каталог
void PhysicalActivity::inputFromConsole()
{
    std::string tmpName = ui::readLine("Название активности: ");
    while (tmpName.empty())
    {
        ui::error("название не может быть пустым.");
        tmpName = ui::readLine("Название активности: ");
    }
    setName(tmpName);
    ui::hint("MET показывает, во сколько раз активность тратит больше энергии, чем покой (ходьба 3.5, бег 9.8).");
    met = ui::readDouble("MET активности (1-20): ", 1.0, 20.0);
}

// Запрашивает у пользователя время и интенсивность для записи тренировки в дневник
void PhysicalActivity::inputWorkoutFromConsole()
{
    minutes = ui::readDouble("Длительность (мин): ", 1.0, 600.0);
    int level = ui::choose("Интенсивность: ", {"низкая", "средняя", "высокая"});
    intensity = static_cast<Intensity>(level - 1);
}

// Выводит подробную информацию об активности (название, MET, время, интенсивность)
void PhysicalActivity::print() const
{
    ui::section(name);
    ui::row("MET", ui::num(met));
    ui::row("Время", ui::num(minutes, 0) + " мин");
    ui::row("Интенсивность", intensityName(intensity));
}

// Выводит компактную информацию об активности (для списка каталога)
void PhysicalActivity::printShort() const
{
    std::cout << utf8::padRight(name, 26) << ui::dim("MET " + ui::num(met)) << "\n";
}

// Сохраняет активность в бинарный файл
void PhysicalActivity::save(std::ofstream &out) const
{
    out.write(name, NAME_SIZE);
    out.write(reinterpret_cast<const char *>(&met), sizeof(double));
    out.write(reinterpret_cast<const char *>(&minutes), sizeof(double));

    int level = static_cast<int>(intensity);
    out.write(reinterpret_cast<const char *>(&level), sizeof(int));
}

// Загружает активность из бинарного файла (с защитой от поврежденных данных)
void PhysicalActivity::load(std::ifstream &in)
{
    in.read(name, NAME_SIZE);
    name[NAME_SIZE - 1] = '\0'; // страховка от повреждённых данных

    in.read(reinterpret_cast<char *>(&met), sizeof(double));
    in.read(reinterpret_cast<char *>(&minutes), sizeof(double));

    int level = 1;
    in.read(reinterpret_cast<char *>(&level), sizeof(int));
    if (level < 0 || level > 2)
        level = 1; // повреждённое значение, ставим среднюю
    intensity = static_cast<Intensity>(level);
}

// Возвращает размер записи активности в файле (в байтах)
std::size_t PhysicalActivity::binarySize()
{
    return NAME_SIZE + sizeof(double) * 2 + sizeof(int);
}