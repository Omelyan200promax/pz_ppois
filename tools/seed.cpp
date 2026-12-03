// Генератор демо-данных.
//
// Создаёт папку с двумя готовыми пользователями и дневниками за 10 дней
// (23.11.2026 - 02.12.2026). Данные записываются теми же классами, что и в самой
// программе, поэтому формат файлов всегда совпадает с текущей версией.
//
//   seed [папка]        по умолчанию demo_data
//   pz_ppois --data-dir demo_data     посмотреть результат
//
// Пользователи подобраны так, чтобы отчёты получились разными:
//   Анна  - придерживается плана (один показатель "почти").
//   Игорь - не придерживается: перебор калорий, мало белка, пропуски, почти нет активности.

#include "ActivityCatalog.hpp"
#include "Calendar.hpp"
#include "Diary.hpp"
#include "FileManager.hpp"
#include "PhysicalActivity.hpp"
#include "ProductCatalog.hpp"
#include "UserProfile.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{
    struct Item
    {
        const char *product;
        double grams;
    };

    struct Day
    {
        int day;   // число месяца
        int month; // 11 или 12
        bool empty;                  // запись создана, но пустая (пропуск)
        std::vector<Item> breakfast, lunch, dinner, snack;
        std::vector<std::pair<std::string, double>> training; // название, минуты (ходьба: шаги в день)
        double water;
        double sleep;
    };

    // Расход на активности в плане: ккал в день на кг веса (так же, как считает ActivityPlan)
    double planPerKg(double weightKg, const std::vector<std::pair<PhysicalActivity, int>> &weekly)
    {
        double weekKcal = 0.0;
        for (const auto &w : weekly)
            weekKcal += w.first.calcKcal(weightKg) * w.second;
        return weekKcal / 7.0 / weightKg;
    }

    void fillMeal(Meal &meal, ProductCatalog &cat, const std::vector<Item> &items, double scale)
    {
        for (const auto &it : items)
        {
            Product *p = cat.findByName(it.product);
            if (!p)
            {
                std::cerr << "В каталоге нет продукта: " << it.product << "\n";
                continue;
            }
            double g = std::round(it.grams * scale / 5.0) * 5.0; // граммы с шагом 5
            if (g > 0)
                meal.addProduct(*p, g);
        }
    }

    void fillDiary(Diary &diary, ProductCatalog &cat, const std::vector<Day> &days, const std::vector<double> &scales)
    {
        for (std::size_t i = 0; i < days.size(); ++i)
        {
            const Day &d = days[i];
            DiaryEntry &e = diary.getOrCreateEntry(Date(d.day, d.month, 2026));
            if (d.empty)
                continue;

            fillMeal(e.getMeal(MealType::Breakfast), cat, d.breakfast, scales[i]);
            fillMeal(e.getMeal(MealType::Lunch), cat, d.lunch, scales[i]);
            fillMeal(e.getMeal(MealType::Dinner), cat, d.dinner, scales[i]);
            fillMeal(e.getMeal(MealType::Snack), cat, d.snack, scales[i]);

            for (const auto &t : d.training)
            {
                if (t.first == "Ходьба")
                {
                    // t.second - шаги в день, средний темп (100 шагов в минуту, MET 3.5)
                    e.addActivity(PhysicalActivity("Ходьба", 3.5, std::round(t.second / 100.0), Intensity::Medium));
                }
                else if (t.first == "Бег")
                {
                    e.addActivity(PhysicalActivity("Бег", 9.8, t.second, Intensity::Medium));
                }
                else
                {
                    e.addActivity(PhysicalActivity(t.first, 5.0, t.second, Intensity::Medium));
                }
            }
            if (d.water > 0)
                e.getWater().setAmount(d.water);
            if (d.sleep > 0)
                e.getSleep().setHours(d.sleep);
        }
    }

    int streakOf(const Diary &diary)
    {
        std::vector<int> days;
        for (const auto &e : diary.getAll())
            if (!e.isEmpty())
                days.push_back(e.getDate().toDayNumber());
        if (days.empty())
            return 0;
        std::sort(days.begin(), days.end(), std::greater<int>());
        int s = 1;
        for (std::size_t i = 0; i + 1 < days.size(); ++i)
        {
            if (days[i] - days[i + 1] == 1)
                s++;
            else
                break;
        }
        return s;
    }

    // ----------------------------------------------------------------------
    //  Анна: сушка, 62 кг -> 58 кг за 12 недель. Питание около нормы.
    // ----------------------------------------------------------------------
    std::vector<Day> annaDays()
    {
        // Типовой день: завтрак, обед, ужин, перекус
        std::vector<Item> b1 = {{"Овсянка (сухая)", 50}, {"Яйцо куриное", 110}, {"Банан", 100}};
        std::vector<Item> l1 = {{"Куриная грудка (варёная)", 180}, {"Рис (варёный)", 150}, {"Брокколи", 150}, {"Масло оливковое", 10}};
        std::vector<Item> d1 = {{"Треска", 200}, {"Гречка (варёная)", 170}, {"Огурец", 150}, {"Помидор", 100}, {"Масло оливковое", 8}};
        std::vector<Item> s1 = {{"Творог обезжиренный", 200}, {"Яблоко", 150}, {"Миндаль", 20}};
        // Второй вариант дня для разнообразия
        std::vector<Item> b2 = {{"Творог 5%", 180}, {"Банан", 120}, {"Хлеб ржаной", 40}};
        std::vector<Item> l2 = {{"Индейка (филе)", 200}, {"Макароны (варёные)", 130}, {"Помидор", 150}, {"Масло оливковое", 10}};
        std::vector<Item> d2 = {{"Лосось", 130}, {"Картофель (варёный)", 200}, {"Брокколи", 150}};
        std::vector<Item> s2 = {{"Йогурт натуральный", 250}, {"Яблоко", 150}, {"Миндаль", 25}};

        const double W[] = {2100, 2250, 2000, 2300, 2150, 1900, 2200, 2250, 2050, 2200};
        const double S[] = {8.0, 8.5, 7.5, 8.5, 8.0, 9.0, 8.5, 8.0, 8.5, 8.0};

        std::vector<Day> v;
        for (int i = 0; i < 10; ++i)
        {
            int dayNo = 23 + i; // 23.11 ... 02.12
            int month = 11;
            if (dayNo > 30)
            {
                dayNo -= 30;
                month = 12;
            }
            bool second = (i % 2 == 1);
            Day d;
            d.day = dayNo;
            d.month = month;
            d.empty = false;
            d.breakfast = second ? b2 : b1;
            d.lunch = second ? l2 : l1;
            d.dinner = second ? d2 : d1;
            d.snack = second ? s2 : s1;
            d.water = W[i];
            d.sleep = S[i];
            d.training.push_back({"Ходьба", 7000});
            // Силовые: пн, ср, пт (23.11 пн, 25.11 ср, 27.11 пт, 30.11 пн, 02.12 ср)
            if (i == 0 || i == 2 || i == 4 || i == 7 || i == 9)
                d.training.push_back({"Силовая тренировка", 60});
            v.push_back(d);
        }
        return v;
    }

    // ----------------------------------------------------------------------
    //  Игорь: похудение, 92 кг -> 84 кг за 16 недель. Питание и активность далеки от плана.
    // ----------------------------------------------------------------------
    std::vector<Day> igorDays()
    {
        std::vector<Item> b1 = {{"Печенье сдобное", 80}, {"Молоко 2.5%", 250}, {"Шоколад молочный", 60}};
        std::vector<Item> l1 = {{"Пицца", 350}, {"Газировка", 500}, {"Чипсы", 80}};
        std::vector<Item> d1 = {{"Бургер", 300}, {"Картофель (варёный)", 250}, {"Газировка", 400}, {"Масло оливковое", 15}};
        std::vector<Item> s1 = {{"Шоколад молочный", 100}, {"Печенье сдобное", 100}};

        std::vector<Item> b2 = {{"Яйцо куриное", 150}, {"Хлеб ржаной", 120}, {"Сыр твёрдый", 60}};
        std::vector<Item> l2 = {{"Макароны (варёные)", 400}, {"Говядина (варёная)", 120}, {"Масло оливковое", 15}};
        std::vector<Item> d2 = {{"Пицца", 400}, {"Чипсы", 100}, {"Газировка", 500}};
        std::vector<Item> s2 = {{"Арахисовая паста", 60}, {"Хлеб ржаной", 80}};

        std::vector<Day> v;
        for (int i = 0; i < 10; ++i)
        {
            int dayNo = 23 + i;
            int month = 11;
            if (dayNo > 30)
            {
                dayNo -= 30;
                month = 12;
            }
            Day d;
            d.day = dayNo;
            d.month = month;
            d.empty = false;
            bool second = (i % 2 == 1);
            d.breakfast = second ? b2 : b1;
            d.lunch = second ? l2 : l1;
            d.dinner = second ? d2 : d1;
            d.snack = second ? s2 : s1;
            d.water = (i % 3 == 0) ? 900 : 1300;
            d.sleep = (i % 2 == 0) ? 5.5 : 6.5;
            // Пропуски: 26.11 и 27.11 - пустые записи (i = 3, 4)
            if (i == 3 || i == 4)
            {
                d.empty = true;
            }
            // 29.11 (i = 6) вообще нет записи - ниже эту запись просто пропускаем
            if (i == 1)
                d.training.push_back({"Ходьба", 3000}); // единственная активность за период
            v.push_back(d);
        }
        // Удаляем 29.11 (i = 6), чтобы получить дату без записи
        v.erase(v.begin() + 6);
        return v;
    }
}

int main(int argc, char *argv[])
{
    std::string dir = (argc > 1) ? argv[1] : "demo_data";

    // Чистим только свои файлы в указанной папке
    std::error_code ec;
    fs::create_directories(dir, ec);
    for (const auto &entry : fs::directory_iterator(dir, ec))
    {
        std::string name = entry.path().filename().string();
        if (name == "users.bin" || name == "catalog.bin" || name == "activities.bin" ||
            (name.rfind("user_", 0) == 0 && name.size() > 4 && name.substr(name.size() - 4) == ".bin"))
        {
            fs::remove(entry.path(), ec);
        }
    }

    ProductCatalog products(dir + "/catalog.bin");     // файла нет - заполнится базовым набором
    ActivityCatalog activities(dir + "/activities.bin");
    products.saveToFile();
    activities.saveToFile();

    FileManager files(dir);
    bool allOk = true;

    // ---- Анна ----
    {
        UserProfile u;
        // План: силовые 3 раза в неделю по 60 мин + ходьба 7000 шагов (70 мин) каждый день
        std::vector<std::pair<PhysicalActivity, int>> plan = {
            {PhysicalActivity("Силовая тренировка", 5.0, 60, Intensity::Medium), 3},
            {PhysicalActivity("Ходьба", 3.5, 70, Intensity::Medium), 7}};
        double perKg = planPerKg(62.0, plan);
        if (!u.configure("Анна", Gender::FEMALE, 21, 62.0, 168.0, 24.0, Goal::CUTTING, 58.0, 12, perKg))
        {
            std::cerr << "Анна: данные не прошли проверку\n";
            return 1;
        }
        Diary diary{std::string()};
        std::vector<double> scales = {0.90, 0.88, 0.92, 0.90, 0.86, 0.93, 0.90, 0.89, 0.91, 0.90};
        fillDiary(diary, products, annaDays(), scales);
        u.updateStatus(streakOf(diary));
        allOk = files.createUser(u, diary) && allOk;
    }

    // ---- Игорь ----
    {
        UserProfile u;
        // План: бег 3 раза в неделю по 30 мин + ходьба 7000 шагов 5 дней в неделю
        std::vector<std::pair<PhysicalActivity, int>> plan = {
            {PhysicalActivity("Бег", 9.8, 30, Intensity::Medium), 3},
            {PhysicalActivity("Ходьба", 3.5, 70, Intensity::Medium), 5}};
        double perKg = planPerKg(92.0, plan);
        if (!u.configure("Игорь", Gender::MALE, 25, 92.0, 180.0, 28.0, Goal::LOSE_WEIGHT, 84.0, 16, perKg))
        {
            std::cerr << "Игорь: данные не прошли проверку\n";
            return 1;
        }
        Diary diary{std::string()};
        std::vector<Day> days = igorDays();
        std::vector<double> scales = {0.75, 0.70, 0.72, 0.68, 0.74, 0.70, 0.72, 0.71, 0.73}; // по одному на запись (пустые игнорируются)
        fillDiary(diary, products, days, scales);
        u.updateStatus(streakOf(diary));
        allOk = files.createUser(u, diary) && allOk;
    }

    if (!allOk)
    {
        std::cerr << "Не удалось записать пользователей в " << dir << "\n";
        return 1;
    }
    std::cout << "Демо-данные созданы в папке: " << dir << "\n"
              << "Пользователи: Анна (придерживается плана), Игорь (не придерживается)\n"
              << "Запуск: pz_ppois --data-dir " << dir << "\n";
    return 0;
}
