#include "ActivityPlan.hpp"
#include "ui.hpp"
#include "Utf8.hpp"

#include <cmath>
#include <iostream>

namespace walking
{
    namespace
    {
        // Темпы: 80 / 100 / 120 шагов в минуту, MET по справочнику физической активности
        const Pace PACES[3] = {
            {"медленный (прогулка, около 3 км/ч)", 80.0, 2.8},
            {"средний (обычный шаг, около 4.5 км/ч)", 100.0, 3.5},
            {"быстрый (спортивная ходьба, около 5.5 км/ч)", 120.0, 4.3}};

        const int PRESET_STEPS[4] = {4000, 7000, 10000, 14000};
    }

    const Pace &pace(int index)
    {
        if (index < 0)
            index = 0;
        if (index > 2)
            index = 2;
        return PACES[index];
    }

    int askSteps()
    {
        std::vector<std::string> options;
        options.push_back("4000 шагов - мало движения");
        options.push_back("7000 шагов - обычный день");
        options.push_back("10000 шагов - активный день");
        options.push_back("14000 шагов - очень активный день");
        options.push_back("свое значение");
        int c = ui::choose("Сколько шагов в день: ", options);
        if (c <= 4)
            return PRESET_STEPS[c - 1];
        return ui::readInt("Введите число шагов в день (500-40000): ", 500, 40000);
    }

    int askPace()
    {
        std::vector<std::string> options;
        for (int i = 0; i < 3; ++i)
            options.push_back(PACES[i].name);
        return ui::choose("Темп ходьбы: ", options) - 1;
    }

    double minutesFor(int steps, int paceIndex)
    {
        return steps / pace(paceIndex).stepsPerMin;
    }

    PhysicalActivity makeActivity(int steps, int paceIndex)
    {
        return PhysicalActivity(ActivityCatalog::WALKING_NAME, pace(paceIndex).met,
                                std::round(minutesFor(steps, paceIndex)), Intensity::Medium);
    }
}

double ActivityPlan::askFromConsole(const ActivityCatalog &catalog, double weightKg)
{
    ui::title("Ваша активность");
    ui::hint("Отметьте всё, чем занимаетесь регулярно. Расход калорий входит в вашу норму.");
    std::cout << "\n";

    const auto &all = catalog.getAll();
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        std::cout << utf8::padLeft(std::to_string(i + 1), 3) << "  ";
        all[i].printShort();
    }
    std::cout << "\n";

    std::vector<int> chosen = ui::readIntList(
        "Номера через запятую (например 1,4) или 0, если не занимаетесь: ", 1, static_cast<int>(all.size()));

    double weeklyKcal = 0.0; // расход сверх покоя за неделю

    if (chosen.empty())
    {
        ui::hint("Хорошо, расчёт будет без тренировок. Активность можно добавить позже в личных данных.");
        return 0.0;
    }

    std::cout << "\n";
    ui::section("Уточним по каждой");

    struct Line
    {
        std::string name;
        std::string desc;
        double dailyKcal;
    };
    std::vector<Line> lines;

    for (int n : chosen)
    {
        const PhysicalActivity &act = all[static_cast<std::size_t>(n - 1)];
        std::cout << "\n" << ui::bold(act.getName()) << "\n";

        if (act.getName() == ActivityCatalog::WALKING_NAME)
        {
            int steps = walking::askSteps();
            int pace = walking::askPace();
            int days = ui::readInt("Сколько дней в неделю вы столько ходите (1-7): ", 1, 7);

            PhysicalActivity w = walking::makeActivity(steps, pace);
            double perDay = w.calcKcal(weightKg);
            weeklyKcal += perDay * days;
            lines.push_back({act.getName(),
                             std::to_string(steps) + " шагов (около " + ui::num(w.getMinutes(), 0) +
                                 " мин), " + std::to_string(days) + " дн/нед",
                             perDay * days / 7.0});
        }
        else
        {
            double mins = ui::readDouble("Сколько минут длится одно занятие (5-300): ", 5.0, 300.0);
            int times = ui::readInt("Сколько раз в неделю (1-7): ", 1, 7);

            PhysicalActivity a = act;
            a.setMinutes(mins);
            a.setIntensity(Intensity::Medium);
            double perSession = a.calcKcal(weightKg);
            weeklyKcal += perSession * times;
            lines.push_back({act.getName(),
                             ui::num(mins, 0) + " мин, " + std::to_string(times) + " раз/нед",
                             perSession * times / 7.0});
        }
    }

    std::cout << "\n";
    ui::section("Итого по активности");
    for (const auto &l : lines)
    {
        std::cout << "  " << utf8::padRight(l.name, 22) << utf8::padRight(l.desc, 36)
                  << ui::dim("~" + ui::num(l.dailyKcal, 0) + " ккал/день") << "\n";
    }
    double perDay = weeklyKcal / 7.0;
    ui::row("В среднем", ui::num(perDay, 0) + " ккал в день", 12);

    return perDay / weightKg;
}
