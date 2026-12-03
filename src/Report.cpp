#include "Report.hpp"
#include "ui.hpp"
#include "Utf8.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    // Минимум для отчёта: период от 10 дней и хотя бы 5 заполненных дней в нём
    const int MIN_PERIOD_DAYS = 10;
    const int MIN_FILLED_DAYS = 5;
    const double KCAL_PER_KG = 7700.0;

    // Одна строка отчёта: "Калории   2310 из 2150 ккал  [полоска]  +7%  Придерживается"
    void printMetricRow(const std::string &label, double actual, double target, const std::string &unit,
                        const std::string &verdictText, int verdictKind)
    {
        double ratio = target > 0.0 ? actual / target : 0.0;
        int pct = static_cast<int>(std::lround((ratio - 1.0) * 100.0));
        std::string pctText = (pct > 0 ? "+" : "") + std::to_string(pct) + "%";

        std::string verdict = verdictText;
        if (verdictKind == 0)
            verdict = ui::green(verdict);
        else if (verdictKind == 1)
            verdict = ui::yellow(verdict);
        else
            verdict = ui::red(verdict);

        std::cout << "  " << utf8::padRight(label, 10)
                  << utf8::padLeft(ui::num(actual, 0), 6) << ui::dim(" из ") << utf8::padRight(ui::num(target, 0), 5)
                  << utf8::padRight(unit, 5) << ui::bar(ratio, 14) << "  "
                  << utf8::padLeft(pctText, 5) << "  " << verdict << "\n";
    }
}

// Генерирует отчет на основе данных дневника и норм пользователя.
// Период считается по датам (от первой до последней записи), пропущенные дни -
// это даты внутри периода, за которые ничего не введено.
void Report::generate(const Diary &diary, const UserProfile &user)
{
    ui::title("Отчёт");

    std::vector<DiaryEntry> entries = diary.getAll();
    if (entries.empty())
    {
        ui::hint("Пока нет записей. Начни отслеживать свои калории!");
        return;
    }
    std::sort(entries.begin(), entries.end());

    const Date first = entries.front().getDate();
    const Date last = entries.back().getDate();
    const int periodDays = Date::daysBetween(first, last) + 1;

    int filledDays = 0; // дни, где хоть что-то введено
    for (const auto &e : entries)
    {
        if (!e.isEmpty())
            filledDays++;
    }

    if (periodDays < MIN_PERIOD_DAYS || filledDays < MIN_FILLED_DAYS)
    {
        ui::hint("Для отчёта нужен период не меньше " + std::to_string(MIN_PERIOD_DAYS) +
                 " дней (от первой до последней записи), и в нём хотя бы " + std::to_string(MIN_FILLED_DAYS) +
                 " заполненных дней.");
        ui::row("Сейчас", "период " + std::to_string(periodDays) + " дн., заполнено " + std::to_string(filledDays), 8);
        return;
    }
    const int missingDays = periodDays - filledDays;

    // Средние значения
    double sumCal = 0, sumP = 0, sumF = 0, sumC = 0, sumAct = 0;
    int foodDays = 0;
    for (const auto &e : entries)
    {
        if (e.isEmpty())
            continue;
        sumAct += e.getBurnedKcal(user.getWeight());
        if (e.getTotalCalories() > 0.0)
        {
            sumCal += e.getTotalCalories();
            sumP += e.getTotalProteins();
            sumF += e.getTotalFats();
            sumC += e.getTotalCarbs();
            foodDays++;
        }
    }
    if (foodDays == 0)
    {
        ui::hint("В записях нет ни одного приёма пищи. Нечего анализировать.");
        return;
    }
    const double avgCal = sumCal / foodDays;
    const double avgP = sumP / foodDays;
    const double avgF = sumF / foodDays;
    const double avgC = sumC / foodDays;
    const double avgAct = sumAct / filledDays;

    ui::hint(first.toString() + " - " + last.toString() + ", " + std::to_string(periodDays) + " дн. Заполнено: " +
             std::to_string(filledDays) + ", пропущено: " + std::to_string(missingDays) + ".");
    if (missingDays > 0)
        ui::hint("Из-за пропусков отчёт может быть неточным.");
    std::cout << "\n";

    // Вердикты (допуски: калории 10%, жиры и углеводы 15%, белок и активность - только недобор)
    Verdict vCal = checkVerdict(avgCal, user.getDailyCalories(), 10.0);
    Verdict vProt = checkVerdict(avgP, user.getDailyProteins(), 15.0, true);
    Verdict vFat = checkVerdict(avgF, user.getDailyFats(), 15.0);
    Verdict vCarb = checkVerdict(avgC, user.getDailyCarbs(), 15.0);
    Verdict vAct = checkVerdict(avgAct, user.getOptimalActivityCal(), 20.0, true);

    ui::section("В среднем за день");
    printMetricRow("Калории", avgCal, user.getDailyCalories(), "ккал", getVerdictName(vCal), static_cast<int>(vCal));
    printMetricRow("Белки", avgP, user.getDailyProteins(), "г", getVerdictName(vProt), static_cast<int>(vProt));
    printMetricRow("Жиры", avgF, user.getDailyFats(), "г", getVerdictName(vFat), static_cast<int>(vFat));
    printMetricRow("Углеводы", avgC, user.getDailyCarbs(), "г", getVerdictName(vCarb), static_cast<int>(vCarb));
    printMetricRow("Активность", avgAct, user.getOptimalActivityCal(), "ккал", getVerdictName(vAct), static_cast<int>(vAct));
    std::cout << "\n";

    // Общий вердикт
    int followsCount = 0, almostCount = 0;
    for (Verdict v : {vCal, vProt, vFat, vCarb, vAct})
    {
        if (v == Verdict::FOLLOWS)
            followsCount++;
        else if (v == Verdict::ALMOST)
            almostCount++;
    }
    Verdict overall;
    if (followsCount >= 4)
        overall = Verdict::FOLLOWS;
    else if (followsCount + almostCount >= 4)
        overall = Verdict::ALMOST;
    else
        overall = Verdict::NOT_FOLLOWS;

    std::string overallText = getVerdictName(overall);
    overallText = (overall == Verdict::FOLLOWS) ? ui::green(overallText)
                  : (overall == Verdict::ALMOST) ? ui::yellow(overallText)
                                                 : ui::red(overallText);
    ui::row("Общий вывод", ui::bold(overallText), 14);
    std::cout << "\n";

    // Прогноз веса: расход = обычный день (BMR * 1.2) + активность сверх покоя
    const double avgBalance = avgCal - (user.getBaseExpenditure() + avgAct);
    const double periodChange = avgBalance * foodDays / KCAL_PER_KG;
    const double weeklyChange = avgBalance * 7.0 / KCAL_PER_KG;

    ui::section("Что с весом");
    if (std::abs(periodChange) < 0.1)
        ui::row("За период", "вес практически не изменился", 14);
    else if (periodChange < 0)
        ui::row("За период", "примерно минус " + ui::num(std::abs(periodChange)) + " кг", 14);
    else
        ui::row("За период", "примерно плюс " + ui::num(periodChange) + " кг", 14);

    if (std::abs(weeklyChange) > 0.05)
        ui::row("Прогноз", std::string(weeklyChange < 0 ? "минус " : "плюс ") + ui::num(std::abs(weeklyChange), 2) +
                               " кг в неделю при таком питании", 14);
    else
        ui::row("Прогноз", "вес будет стабильным", 14);

    // Сравнение с целью
    const Goal goal = user.getGoal();
    if (goal == Goal::LOSE_WEIGHT || goal == Goal::CUTTING)
    {
        if (weeklyChange > 0.05)
            ui::row("Цель", ui::red("идёте в обратную сторону: вес растёт, а цель - снижение"), 14);
        else if (weeklyChange > -0.05)
            ui::row("Цель", ui::yellow("вес стоит на месте, а цель - снижение"), 14);
        else
            ui::row("Цель", ui::green("движетесь к цели"), 14);
    }
    else if (goal == Goal::GAIN_MASS)
    {
        if (weeklyChange < -0.05)
            ui::row("Цель", ui::red("идёте в обратную сторону: вес падает, а цель - набор"), 14);
        else if (weeklyChange < 0.05)
            ui::row("Цель", ui::yellow("вес стоит на месте, а цель - набор"), 14);
        else
            ui::row("Цель", ui::green("движетесь к цели"), 14);
    }
    else
    {
        if (std::abs(weeklyChange) > 0.25)
            ui::row("Цель", ui::yellow("вес заметно меняется, а цель - поддержание"), 14);
        else
            ui::row("Цель", ui::green("вес держится стабильно"), 14);
    }
    std::cout << "\n";

    // Рекомендации
    ui::section("Рекомендации");
    bool any = false;
    auto rec = [&any](const std::string &text)
    {
        std::cout << "  - " << text << "\n";
        any = true;
    };

    if (avgCal > user.getDailyCalories() * 1.10)
        rec("Калорий больше нормы. Попробуйте уменьшить порции или убрать часть перекусов.");
    else if (avgCal < user.getDailyCalories() * 0.80)
        rec("Вы едите заметно меньше нормы. Слишком низкая калорийность вредит здоровью и мышцам, добавьте еды.");
    if (avgP < user.getDailyProteins() * 0.85)
        rec("Белка не хватает. Добавьте мясо, рыбу, яйца или творог.");
    if (avgC > user.getDailyCarbs() * 1.15)
        rec("Углеводов больше нормы. Замените сладкое на кашу или цельнозерновой хлеб.");
    if (avgF > user.getDailyFats() * 1.15)
        rec("Жиров больше нормы. Меньше жареного, масла и фастфуда.");
    if (avgAct < user.getOptimalActivityCal() * 0.80)
        rec("Двигаетесь меньше, чем планировали. Добавьте прогулки или тренировки.");
    if (missingDays > 0)
        rec("Были пропущенные дни. Записи каждый день делают отчёт точнее.");

    if (!any)
        std::cout << "  " << ui::green("Всё идёт по плану, так держать!") << "\n";
}

// Сравнивает фактическое значение с целевым и определяет вердикт
// по допустимому проценту отклонения. При oneSided превышение нормы - это нормально.
Report::Verdict Report::checkVerdict(double actual, double target, double tolerancePercent, bool oneSided)
{
    if (target <= 0.0)
        return Verdict::NOT_FOLLOWS;
    if (oneSided && actual >= target)
        return Verdict::FOLLOWS;

    double diffPercent = std::abs(actual - target) / target * 100.0;

    if (diffPercent <= tolerancePercent)
        return Verdict::FOLLOWS;
    else if (diffPercent <= tolerancePercent * 2.0)
        return Verdict::ALMOST;
    else
        return Verdict::NOT_FOLLOWS;
}

// Возвращает текстовое название вердикта для вывода в консоль
std::string Report::getVerdictName(Verdict v)
{
    switch (v)
    {
    case Verdict::FOLLOWS:
        return "придерживается";
    case Verdict::ALMOST:
        return "почти придерживается";
    case Verdict::NOT_FOLLOWS:
        return "не придерживается";
    }
    return "?";
}
