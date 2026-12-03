#include "ProductCatalog.hpp"

#include <fstream>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <limits>
#include "Utf8.hpp"
#include "ui.hpp"

// Конструктор: создает каталог и загружает данные из файла.
// Если файла ещё нет, заполняет каталог базовым набором продуктов
ProductCatalog::ProductCatalog(const std::string &file)
    : filename(file)
{
    if (!loadFromFile())
    {
        fillDefaults();
    }
}

// Базовый набор продуктов (значения на 100 г: ккал, белки, жиры, углеводы, клетчатка)
void ProductCatalog::fillDefaults()
{
    products.clear();
    struct Item
    {
        const char *name;
        double kcal, p, f, c, fiber;
    };
    static const Item items[] = {
        // Мясо, рыба, яйца
        {"Куриная грудка (варёная)", 165, 31, 3.6, 0, 0},
        {"Индейка (филе)", 115, 22, 2, 0, 0},
        {"Говядина (варёная)", 254, 26, 16, 0, 0},
        {"Лосось", 208, 20, 13, 0, 0},
        {"Треска", 82, 18, 0.7, 0, 0},
        {"Яйцо куриное", 157, 12.7, 11.5, 0.7, 0},
        // Молочные
        {"Творог 5%", 121, 17, 5, 1.8, 0},
        {"Творог обезжиренный", 71, 16, 0.2, 1.3, 0},
        {"Йогурт натуральный", 60, 5, 3, 4, 0},
        {"Молоко 2.5%", 52, 2.8, 2.5, 4.7, 0},
        {"Сыр твёрдый", 350, 25, 27, 0, 0},
        // Крупы, хлеб
        {"Гречка (сухая)", 343, 12.6, 3.3, 62, 10},
        {"Гречка (варёная)", 110, 4, 1, 21, 2.7},
        {"Рис (варёный)", 130, 2.7, 0.3, 28, 0.4},
        {"Овсянка (сухая)", 352, 12, 6, 60, 8},
        {"Макароны (варёные)", 158, 5.5, 0.9, 31, 1.8},
        {"Хлеб ржаной", 214, 6.6, 1.2, 40, 5.8},
        // Овощи и фрукты
        {"Картофель (варёный)", 82, 2, 0.4, 16.7, 1.4},
        {"Яблоко", 52, 0.3, 0.2, 14, 2.4},
        {"Банан", 96, 1.5, 0.5, 21, 2.6},
        {"Огурец", 15, 0.8, 0.1, 3, 1},
        {"Помидор", 20, 1.1, 0.2, 4, 1.2},
        {"Брокколи", 34, 2.8, 0.4, 7, 2.6},
        // Жиры, орехи
        {"Масло оливковое", 884, 0, 100, 0, 0},
        {"Арахисовая паста", 588, 25, 50, 20, 6},
        {"Миндаль", 579, 21, 50, 22, 12},
        // Сладкое и фастфуд
        {"Шоколад молочный", 535, 7.6, 30, 59, 3},
        {"Печенье сдобное", 450, 7, 15, 70, 2},
        {"Чипсы", 520, 6, 33, 50, 4},
        {"Пицца", 270, 11, 10, 33, 2},
        {"Бургер", 295, 15, 14, 30, 1.5},
        {"Газировка", 42, 0, 0, 10.5, 0}};
    for (const auto &it : items)
        products.push_back(Product(it.name, it.kcal, it.p, it.f, it.c, it.fiber));
    sortAlphabetically();
}

// Загружает каталог продуктов из бинарного файла
bool ProductCatalog::loadFromFile()
{
    std::ifstream in(filename, std::ios::binary);
    if (!in.is_open())
    {
        // Файла ещё нет
        return false;
    }

    // Читаем количество записей
    std::size_t count = 0;
    in.read(reinterpret_cast<char *>(&count), sizeof(count));
    if (!in || count > 100000)
        return false;

    std::vector<Product> loaded(count);
    for (std::size_t i = 0; i < count; ++i)
    {
        loaded[i].load(in);
        if (!in)
            return false; // файл повреждён, текущие данные не трогаем
    }

    products = loaded;
    return true;
}

// Сохраняет каталог продуктов в бинарный файл
void ProductCatalog::saveToFile() const
{
    std::ofstream out(filename, std::ios::binary | std::ios::trunc);
    if (!out.is_open())
    {
        std::cerr << "Не удалось открыть файл каталога для записи: "
                  << filename << "\n";
        return;
    }

    // Сначала пишем количество записей
    std::size_t count = products.size();
    out.write(reinterpret_cast<const char *>(&count), sizeof(count));

    // Затем сами продукты
    for (const auto &p : products)
    {
        p.save(out);
    }
}

// Добавляет новый продукт в каталог (с проверкой на дубликаты по имени)
bool ProductCatalog::addProduct(const Product &p)
{
    // Не допускаем дубликатов по имени
    if (findByName(p.getName()) != nullptr)
    {
        return false;
    }
    products.push_back(p);
    return true;
}

// Удаляет продукт из каталога по его названию
bool ProductCatalog::removeProduct(const std::string &name)
{
    for (auto it = products.begin(); it != products.end(); ++it)
    {
        if (it->getName() == name)
        {
            products.erase(it);
            return true;
        }
    }
    return false;
}

// Редактирует существующий продукт (заменяет данные по имени)
bool ProductCatalog::editProduct(const std::string &name, const Product &newData)
{
    Product *p = findByName(name);
    if (p == nullptr)
        return false;

    *p = newData;
    return true;
}

// Ищет продукт по точному названию и возвращает указатель на него (или nullptr)
Product *ProductCatalog::findByName(const std::string &name)
{
    for (auto &p : products)
    {
        if (p.getName() == name)
        {
            return &p;
        }
    }
    return nullptr;
}

// Ищет продукты по части названия (без учета регистра, в том числе для кириллицы)
std::vector<Product> ProductCatalog::searchByName(const std::string &query) const
{
    std::vector<Product> result;
    std::string lowerQuery = utf8::lower(query);

    for (const auto &p : products)
    {
        if (utf8::lower(p.getName()).find(lowerQuery) != std::string::npos)
        {
            result.push_back(p);
        }
    }
    return result;
}

// Сортирует продукты в каталоге по алфавиту
void ProductCatalog::sortAlphabetically()
{
    // Используем operator< из Product
    std::sort(products.begin(), products.end());
}

// Выводит список всех продуктов в консоль (компактный формат с номерами)
void ProductCatalog::printAll() const
{
    if (products.empty())
    {
        ui::hint("Каталог пуст.");
        return;
    }

    ui::hint("Значения на 100 г: ккал, белки, жиры, углеводы, клетчатка");
    for (std::size_t i = 0; i < products.size(); ++i)
    {
        std::cout << utf8::padLeft(std::to_string(i + 1), 3) << "  ";
        products[i].printShort();
    }
}

// Фильтрует продукты по диапазону калорийности на 100 г
std::vector<Product>
ProductCatalog::filterByCalories(double min, double max) const
{
    std::vector<Product> result;
    for (const auto &p : products)
    {
        if (p.getCalories() >= min && p.getCalories() <= max)
        {
            result.push_back(p);
        }
    }
    return result;
}

// Фильтрует продукты по количеству белков (в диапазоне +- delta)
std::vector<Product>
ProductCatalog::filterByProteins(double value, double delta) const
{
    std::vector<Product> result;
    for (const auto &p : products)
    {
        if (p.getProteins() >= value - delta &&
            p.getProteins() <= value + delta)
        {
            result.push_back(p);
        }
    }
    return result;
}

// Фильтрует продукты по количеству жиров (в диапазоне +- delta)
std::vector<Product>
ProductCatalog::filterByFats(double value, double delta) const
{
    std::vector<Product> result;
    for (const auto &p : products)
    {
        if (p.getFats() >= value - delta &&
            p.getFats() <= value + delta)
        {
            result.push_back(p);
        }
    }
    return result;
}

// Фильтрует продукты по количеству углеводов (в диапазоне +- delta)
std::vector<Product>
ProductCatalog::filterByCarbs(double value, double delta) const
{
    std::vector<Product> result;
    for (const auto &p : products)
    {
        if (p.getCarbs() >= value - delta &&
            p.getCarbs() <= value + delta)
        {
            result.push_back(p);
        }
    }
    return result;
}

// Проверяет, пуст ли каталог продуктов
bool ProductCatalog::isEmpty() const
{
    return products.empty();
}

// Возвращает текущее количество продуктов в каталоге
std::size_t ProductCatalog::size() const
{
    return products.size();
}

// Возвращает константную ссылку на вектор всех продуктов (для чтения)
const std::vector<Product> &ProductCatalog::getAll() const
{
    return products;
}