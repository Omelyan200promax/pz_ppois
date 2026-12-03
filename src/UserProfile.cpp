#include "UserProfile.hpp"
#include "ui.hpp"
#include "Utf8.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

//  НАСТРОЙКИ РАСЧЁТА НОРМ
//  Все числа, которые влияют на калораж и БЖУ, собраны в этом блоке.
//  Чтобы попробовать другие значения (и потом вернуть), меняйте только их.

namespace Tuning
{
    // Расход без тренировок = BMR * этот коэффициент (учёба, работа, быт).
    constexpr double NEAT_FACTOR = 1.2;

    // Ручная поправка к норме калорий, ккал в день (например -100 или +50).
    // 0 - расчёт без поправки.
    constexpr double MAINTENANCE_OFFSET_KCAL = 0.0;

    // Сколько ккал в 1 кг изменения веса.
    constexpr double KCAL_PER_KG = 7700.0;

    // Белок, г на 1 кг БЕЗЖИРОВОЙ массы (вес * (1 - процент жира)).
    // Так процент жира влияет на норму: больше мышц - больше белка.
    constexpr double PROTEIN_PER_KG_LEAN_MAINTAIN = 2.5;
    constexpr double PROTEIN_PER_KG_LEAN_LOSE = 2.0;
    // Сушка: было 2.4, стало 2.7 (+12.5%, т.е. примерно +13%).
    constexpr double PROTEIN_PER_KG_LEAN_CUT = 2.7;
    constexpr double PROTEIN_PER_KG_LEAN_GAIN = 2.5;

    // Границы белка в г на 1 кг ПОЛНОГО веса (чтобы не вышло слишком мало или слишком много)
    constexpr double MIN_PROTEIN_PER_KG = 1.7;
    // Верхний предел поднят с 2.5 до 2.8, иначе у сухих людей (жира < ~7%) ограничитель
    // обрезал бы новую норму белка на сушке. Для других целей предел не достигается.
    constexpr double MAX_PROTEIN_PER_KG = 2.8;

    // Базовый обмен = смесь двух формул: Миффлина-Сан Жеора (по весу, росту, возрасту)
    // и Кэтча-Макардла (по безжировой массе). 0 - только Миффлин, 1 - только Кэтч-Макардл.
    constexpr double BMR_LEAN_BLEND = 0.5;

    // Жиры: доля калорий, но не меньше MIN_FAT_PER_KG г на кг массы
    constexpr double FAT_SHARE_DEFAULT = 0.27;
    constexpr double FAT_SHARE_CUT_GAIN = 0.25;
    constexpr double MIN_FAT_PER_KG = 0.8;

    // Углеводов не меньше этого количества (г)
    constexpr double MIN_CARBS_G = 100.0;

    // Предел и рекомендуемый темп изменения веса, % массы тела в неделю
    constexpr double LOSE_MAX_PCT = 1.0;
    constexpr double LOSE_REC_PCT = 0.75;
    constexpr double CUT_MAX_PCT = 1.0;
    constexpr double CUT_REC_PCT = 0.55; // под новый, более мягкий дефицит сушки (было 0.7)
    constexpr double GAIN_MAX_PCT = 0.6;
    constexpr double GAIN_REC_PCT = 0.4;

    // Ограничения самого дефицита/профицита
    constexpr double LOSE_MAX_DEFICIT_SHARE = 0.30; // не больше 30% от нормы поддержания
    // Сушка: дефицит не больше 19% от поддержания (было 25%).
    // Калораж при упоре в этот предел: 81% / 75% = +8% к прежнему.
    constexpr double CUT_MAX_DEFICIT_SHARE = 0.19;
    constexpr double GAIN_MAX_SURPLUS_KCAL = 600.0;

    // Калорийность не опускается ниже: BMR и этих значений
    constexpr double MIN_KCAL_FEMALE = 1200.0;
    constexpr double MIN_KCAL_MALE = 1500.0;

    // Минимально допустимый процент жира (для проверки достижимости веса)
    constexpr double MIN_FAT_PERCENT_FEMALE = 12.0;
    constexpr double MIN_FAT_PERCENT_MALE = 7.0;

    // Какая доля потерянного веса приходится на мышцы (при расчёте нижней границы веса)
    constexpr double LEAN_LOSS_SHARE = 0.25;

    // Если плановой активности нет, "оптимальный" расход на неё - эта доля калорий
    constexpr double OPTIMAL_ACTIVITY_SHARE = 0.10;
}

// ---------------------------------------------------------------------------

std::string goalName(Goal g)
{
    switch (g)
    {
    case Goal::LOSE_WEIGHT:
        return "Похудение";
    case Goal::CUTTING:
        return "Сушка";
    case Goal::GAIN_MASS:
        return "Набор массы";
    case Goal::MAINTAIN:
        return "Поддержание веса";
    }
    return "?";
}

std::string statusName(Status s)
{
    switch (s)
    {
    case Status::BEGINNER:
        return "Новичок";
    case Status::STARTED:
        return "Начало положено";
    case Status::IRON_WILL:
        return "Стальная сила воли";
    case Status::MACHINE:
        return "Машина";
    }
    return "?";
}

// Безжировая масса, кг (вес без жира)
static double leanMassOf(double weight, double bodyFat)
{
    double fat = std::clamp(bodyFat, 0.0, 60.0);
    return weight * (1.0 - fat / 100.0);
}

// Возвращает никнейм пользователя
std::string UserProfile::getNickname() const { return std::string(nickname); }

int UserProfile::getAge() const { return age; }
double UserProfile::getWeight() const { return weight; }
double UserProfile::getStartWeight() const { return startWeight; }
double UserProfile::getHeight() const { return height; }
double UserProfile::getBodyFat() const { return bodyFat; }
double UserProfile::getTargetWeight() const { return targetWeight; }
int UserProfile::getWeeksToGoal() const { return weeksToGoal; }
Goal UserProfile::getGoal() const { return goal; }
Gender UserProfile::getGender() const { return gender; }
double UserProfile::getDailyCalories() const { return dailyCalories; }
double UserProfile::getDailyProteins() const { return dailyProteins; }
double UserProfile::getDailyFats() const { return dailyFats; }
double UserProfile::getDailyCarbs() const { return dailyCarbs; }
double UserProfile::getDailyWater() const { return dailyWater; }
double UserProfile::getDailyFiber() const { return dailyFiber; }
double UserProfile::getBasalMetabolism() const { return basalMetabolism; }
double UserProfile::getBaseExpenditure() const { return baseExpenditure; }
double UserProfile::getSleepHours() const { return sleepHours; }
Status UserProfile::getStatus() const { return status; }
bool UserProfile::getHasNewInfo() const { return hasNewInfo; }
double UserProfile::getAvgActivityCalories() const { return avgActivityCalories; }
double UserProfile::getOptimalActivityCal() const { return optimalActivityCal; }
double UserProfile::getActivityPerKg() const { return activityPerKg; }
double UserProfile::getAppliedDeltaKcal() const { return appliedDeltaKcal; }

// Устанавливает никнейм (с защитой от переполнения массива)
void UserProfile::setNickname(const std::string &nick)
{
    std::strncpy(nickname, nick.c_str(), 31);
    nickname[31] = '\0';
}

// Устанавливает плановый расход на активности (на кг веса) и пересчитывает нормы
void UserProfile::setActivityPerKg(double perKg)
{
    if (perKg < 0.0)
        return;
    activityPerKg = perKg;
    if (weight > 0.0 && height > 0.0 && age > 0)
        updateNorms();
}

// Устанавливает средний расход в ккал/день (переводит в расход на кг)
void UserProfile::setAvgActivityCalories(double cal)
{
    if (cal >= 0.0 && weight > 0.0)
        setActivityPerKg(cal / weight);
}

// ---------------------------------------------------------------------------
//  Темп изменения веса
// ---------------------------------------------------------------------------

double UserProfile::maxWeeklyRatePct(Goal g)
{
    switch (g)
    {
    case Goal::LOSE_WEIGHT:
        return Tuning::LOSE_MAX_PCT;
    case Goal::CUTTING:
        return Tuning::CUT_MAX_PCT;
    case Goal::GAIN_MASS:
        return Tuning::GAIN_MAX_PCT;
    default:
        return 0.0;
    }
}

double UserProfile::recWeeklyRatePct(Goal g)
{
    switch (g)
    {
    case Goal::LOSE_WEIGHT:
        return Tuning::LOSE_REC_PCT;
    case Goal::CUTTING:
        return Tuning::CUT_REC_PCT;
    case Goal::GAIN_MASS:
        return Tuning::GAIN_REC_PCT;
    default:
        return 0.0;
    }
}

// Минимальный безопасный срок в неделях (0 - если срок не нужен)
int UserProfile::getMinWeeks() const
{
    double delta = std::fabs(weight - targetWeight);
    double maxPct = maxWeeklyRatePct(goal);
    if (goal == Goal::MAINTAIN || delta < 0.01 || weight <= 0.0 || maxPct <= 0.0)
        return 0;
    return std::max(1, static_cast<int>(std::ceil(delta / (weight * maxPct / 100.0))));
}

// Рекомендуемый срок в неделях
int UserProfile::getOptimalWeeks() const
{
    double delta = std::fabs(weight - targetWeight);
    double recPct = recWeeklyRatePct(goal);
    if (goal == Goal::MAINTAIN || delta < 0.01 || weight <= 0.0 || recPct <= 0.0)
        return 0;
    return std::max(1, static_cast<int>(std::ceil(delta / (weight * recPct / 100.0))));
}

// Выбранный срок не быстрее безопасного предела
bool UserProfile::isWeightLossSafe() const
{
    if (goal == Goal::MAINTAIN || weeksToGoal <= 0)
        return true;
    return weeksToGoal >= getMinWeeks();
}

// Нижняя граница веса при текущей мышечной массе (чтобы не уйти ниже допустимого % жира)
double UserProfile::minHealthyWeight() const
{
    // Часть потерянного веса - мышцы (LEAN_LOSS_SHARE), остальное - жир.
    // Ищем вес W, при котором процент жира ещё не ниже допустимого:
    //   жир(W) = W - (lean - s*(weight - W)) >= minFat * W
    double lean = leanMassOf(weight, bodyFat);
    double minFat = ((gender == Gender::FEMALE) ? Tuning::MIN_FAT_PERCENT_FEMALE : Tuning::MIN_FAT_PERCENT_MALE) / 100.0;
    double s = Tuning::LEAN_LOSS_SHARE;
    return (lean - s * weight) / (1.0 - s - minFat);
}

// ---------------------------------------------------------------------------
//  Ввод данных
// ---------------------------------------------------------------------------

// Выбор процента жира из готовых уровней или свой ввод
void UserProfile::askBodyFat()
{
    const bool female = (gender == Gender::FEMALE);

    // Типичные значения уровней и их диапазоны для выбранного пола
    const double lowV = female ? 17.0 : 12.0;
    const double midV = female ? 25.0 : 18.0;
    const double highV = female ? 33.0 : 28.0;

    ui::title("Процент жира");
    ui::hint("Точное значение знают не все, поэтому можно выбрать уровень по описанию.");
    std::cout << "\n";

    ui::menuItem(1, ui::bold("Низкий") + (female ? " (около 14-20%)" : " (около 8-14%)"));
    ui::hint("     Мышцы хорошо видны, жира мало. Спортивное телосложение.");
    ui::menuItem(2, ui::bold("Средний") + (female ? " (около 21-28%)" : " (около 15-22%)"));
    ui::hint("     Обычное телосложение: мышцы есть, но скрыты тонким слоем жира.");
    ui::menuItem(3, ui::bold("Высокий") + (female ? " (около 29% и выше)" : " (около 23% и выше)"));
    ui::hint("     Жира заметно больше, мышцы под ним почти не видны.");
    ui::menuItem(4, "Знаю свой процент, введу сам");

    int c = ui::readInt("Выбор: ", 1, 4);
    if (c == 1)
        bodyFat = lowV;
    else if (c == 2)
        bodyFat = midV;
    else if (c == 3)
        bodyFat = highV;
    else
        bodyFat = ui::readDouble("Процент жира (5-60): ", 5.0, 60.0);

    if (c != 4)
        ui::hint("Принято: " + ui::num(bodyFat, 0) + "%. Позже его можно уточнить.");
}

// Выбор цели, целевого веса и срока
void UserProfile::askGoalAndTarget()
{
    ui::title("Цель");
    ui::menuItem(1, ui::bold("Похудение") + " - снизить вес в умеренном темпе");
    ui::menuItem(2, ui::bold("Сушка") + " - снизить жир и сохранить мышцы (больше белка, темп медленнее)");
    ui::menuItem(3, ui::bold("Набор массы") + " - набрать вес с небольшим профицитом калорий");
    ui::menuItem(4, ui::bold("Поддержание") + " - сохранять текущий вес");
    int c = ui::readInt("Выбор: ", 1, 4);
    goal = (c == 1) ? Goal::LOSE_WEIGHT : (c == 2) ? Goal::CUTTING
                                      : (c == 3)   ? Goal::GAIN_MASS
                                                   : Goal::MAINTAIN;

    if (goal == Goal::MAINTAIN)
    {
        targetWeight = weight;
        weeksToGoal = 0;
        ui::hint("При поддержании целевой вес и срок не нужны.");
        return;
    }

    const bool losing = (goal == Goal::LOSE_WEIGHT || goal == Goal::CUTTING);

    while (true)
    {
        // ---- целевой вес ----
        while (true)
        {
            targetWeight = ui::readDouble("\nЦелевой вес (кг): ", 30.0, 300.0);
            double diff = targetWeight - weight;

            if (std::fabs(diff) < 0.5)
            {
                ui::warn("целевой вес почти не отличается от текущего. Это поддержание веса.");
                if (ui::askYesNo("Переключить цель на поддержание?"))
                {
                    goal = Goal::MAINTAIN;
                    targetWeight = weight;
                    weeksToGoal = 0;
                    return;
                }
                continue;
            }
            if (losing && diff > 0)
            {
                ui::error("для цели \"" + goalName(goal) + "\" целевой вес должен быть меньше текущего (" +
                          ui::num(weight) + " кг). Чтобы набирать вес, выберите цель \"Набор массы\".");
                continue;
            }
            if (!losing && diff < 0)
            {
                ui::error("для набора массы целевой вес должен быть больше текущего (" + ui::num(weight) +
                          " кг). Чтобы снижать вес, выберите \"Похудение\" или \"Сушка\".");
                continue;
            }
            if (losing)
            {
                double floorW = minHealthyWeight();
                if (targetWeight < floorW)
                {
                    ui::error("при вашей мышечной массе вес ниже " + ui::num(floorW) +
                              " кг достижим только за счёт потери мышц и вреда здоровью. Введите вес не ниже " +
                              ui::num(std::ceil(floorW * 10.0) / 10.0) + " кг.");
                    continue;
                }
            }
            break;
        }

        // ---- срок ----
        if (askWeeks())
            return;
        // иначе пользователь решил изменить целевой вес - цикл повторяется
    }
}

// Спрашивает срок и проверяет скорость. false - пользователь хочет изменить целевой вес
bool UserProfile::askWeeks()
{
    const int minW = getMinWeeks();
    const int recW = getOptimalWeeks();
    const double delta = std::fabs(weight - targetWeight);

    std::cout << "\n";
    ui::hint("Нужно " + std::string(goal == Goal::GAIN_MASS ? "набрать " : "сбросить ") + ui::num(delta) + " кг.");
    ui::hint("Безопасный минимум: " + std::to_string(minW) + " нед. (не быстрее " +
             ui::num(maxWeeklyRatePct(goal), 1) + "% массы тела в неделю). Рекомендуем: " +
             std::to_string(recW) + " нед.");

    while (true)
    {
        weeksToGoal = ui::readInt("Желаемое время достижения цели (недель): ", 1, 260);
        if (weeksToGoal >= minW)
            return true;

        double rate = delta / weeksToGoal / weight * 100.0;
        std::string what = (goal == Goal::GAIN_MASS)
                               ? "Слишком быстрый набор: организм не успевает строить мышцы, лишнее уходит в жир."
                               : "Слишком быстрое снижение веса опасно для здоровья и ведёт к потере мышц.";
        ui::error(what + " Темп получается " + ui::num(rate, 2) + "% массы тела в неделю, предел - " +
                  ui::num(maxWeeklyRatePct(goal), 1) + "%.");

        int c = ui::choose("Что делаем: ", {"Взять рекомендуемый срок (" + std::to_string(recW) + " нед.)",
                                            "Ввести другой срок",
                                            "Изменить целевой вес"});
        if (c == 1)
        {
            weeksToGoal = recW;
            return true;
        }
        if (c == 3)
            return false;
    }
}

// Запрашивает у пользователя личные данные при первом запуске
void UserProfile::inputInitialData(const std::string &presetId)
{
    ui::title("Знакомство");
    ui::hint("Безопасный темп изменения веса - 0.5-1% массы тела в неделю.");
    ui::hint("Например, чтобы снизить вес на 10 кг, нужно минимум 2-3 месяца.");
    std::cout << "\n";

    if (presetId.empty())
    {
        std::string tmpNick = ui::readLine("Никнейм (ID): ");
        while (tmpNick.empty() || tmpNick.size() > 31)
        {
            ui::error("никнейм должен быть непустым и не длиннее 31 байта (кириллица - 2 байта на букву).");
            tmpNick = ui::readLine("Никнейм (ID): ");
        }
        setNickname(tmpNick);
    }
    else
    {
        setNickname(presetId);
        ui::hint("Ваш ID: " + presetId);
    }

    int g = ui::choose("Пол: ", {"Мужской", "Женский"});
    gender = (g == 2) ? Gender::FEMALE : Gender::MALE;

    age = ui::readInt("Возраст (лет): ", 10, 120);
    weight = ui::readDouble("Текущий вес (кг): ", 30.0, 300.0);
    startWeight = weight;
    height = ui::readDouble("Рост (см): ", 100.0, 250.0);

    askBodyFat();
    askGoalAndTarget();

    activityPerKg = 0.0;
    updateNorms();
}

// Заполнение без диалога (демо-данные). Выполняет те же проверки, что и диалог.
bool UserProfile::configure(const std::string &nick, Gender g, int ageYears, double weightKg, double heightCm,
                            double bodyFatPercent, Goal goalType, double targetKg, int weeks,
                            double activityKcalPerKgDay)
{
    setNickname(nick);
    gender = g;
    age = ageYears;
    weight = weightKg;
    startWeight = weightKg;
    height = heightCm;
    bodyFat = bodyFatPercent;
    goal = goalType;
    activityPerKg = activityKcalPerKgDay;

    if (goal == Goal::MAINTAIN)
    {
        targetWeight = weight;
        weeksToGoal = 0;
    }
    else
    {
        targetWeight = targetKg;
        weeksToGoal = weeks;
        const bool losing = (goal == Goal::LOSE_WEIGHT || goal == Goal::CUTTING);
        if ((losing && targetWeight >= weight) || (!losing && targetWeight <= weight))
            return false;
        if (weeksToGoal < getMinWeeks())
            return false;
    }
    updateNorms();
    return true;
}

// ---------------------------------------------------------------------------
//  Расчёт норм
// ---------------------------------------------------------------------------

// Рассчитывает базовый обмен веществ (BMR).
// Формула Миффлина-Сан Жеора не знает про жир, формула Кэтча-Макардла считает
// по безжировой массе. Берём середину, чтобы процент жира влиял на расход,
// но неточная оценка жира не ломала расчёт.
void UserProfile::calcBasalMetabolism()
{
    double mifflin = 10 * weight + 6.25 * height - 5 * age + (gender == Gender::MALE ? 5 : -161);
    basalMetabolism = mifflin;

    if (bodyFat > 0.0)
    {
        double katch = 370.0 + 21.6 * leanMassOf(weight, bodyFat);
        basalMetabolism = (1.0 - Tuning::BMR_LEAN_BLEND) * mifflin + Tuning::BMR_LEAN_BLEND * katch;
    }
}

// Рассчитывает все дневные нормы (калории, БЖУ, вода, сон) на основе данных профиля
void UserProfile::calcDailyNorms()
{
    calcBasalMetabolism();

    // Расход без тренировок и плановый расход на активности
    baseExpenditure = basalMetabolism * Tuning::NEAT_FACTOR;
    avgActivityCalories = activityPerKg * weight;
    const double maintenance = baseExpenditure + avgActivityCalories + Tuning::MAINTENANCE_OFFSET_KCAL;

    // Какой дефицит/профицит нужен, чтобы уложиться в выбранный срок
    plannedDeltaKcal = 0.0;
    appliedDeltaKcal = 0.0;
    paceNote.clear();
    if (goal != Goal::MAINTAIN && weeksToGoal > 0)
    {
        double start = (startWeight > 0.0) ? startWeight : weight;
        plannedDeltaKcal = std::fabs(start - targetWeight) * Tuning::KCAL_PER_KG / (weeksToGoal * 7.0);
    }

    if (goal == Goal::LOSE_WEIGHT || goal == Goal::CUTTING)
    {
        double share = (goal == Goal::CUTTING) ? Tuning::CUT_MAX_DEFICIT_SHARE : Tuning::LOSE_MAX_DEFICIT_SHARE;
        double deficit = std::min(plannedDeltaKcal, maintenance * share);
        dailyCalories = maintenance - deficit;

        // Нижняя граница калорийности
        double floorKcal = std::max(basalMetabolism,
                                    gender == Gender::FEMALE ? Tuning::MIN_KCAL_FEMALE : Tuning::MIN_KCAL_MALE);
        if (dailyCalories < floorKcal)
        {
            dailyCalories = std::min(maintenance, floorKcal);
            deficit = maintenance - dailyCalories;
        }
        appliedDeltaKcal = -deficit;

        if (deficit < plannedDeltaKcal - 1.0 && deficit > 0.0)
        {
            double start = (startWeight > 0.0) ? startWeight : weight;
            int realWeeks = static_cast<int>(std::ceil(std::fabs(start - targetWeight) * Tuning::KCAL_PER_KG / (deficit * 7.0)));
            paceNote = "Для выбранного срока нужен дефицит " + ui::num(plannedDeltaKcal, 0) +
                       " ккал, но безопасный предел - " + ui::num(deficit, 0) +
                       " ккал в день. Реально цель займёт около " + std::to_string(realWeeks) + " нед.";
        }
    }
    else if (goal == Goal::GAIN_MASS)
    {
        double surplus = std::min(plannedDeltaKcal, Tuning::GAIN_MAX_SURPLUS_KCAL);
        dailyCalories = maintenance + surplus;
        appliedDeltaKcal = surplus;

        if (surplus < plannedDeltaKcal - 1.0 && surplus > 0.0)
        {
            double start = (startWeight > 0.0) ? startWeight : weight;
            int realWeeks = static_cast<int>(std::ceil(std::fabs(start - targetWeight) * Tuning::KCAL_PER_KG / (surplus * 7.0)));
            paceNote = "Для выбранного срока нужен профицит " + ui::num(plannedDeltaKcal, 0) +
                       " ккал, но разумный предел - " + ui::num(surplus, 0) +
                       " ккал в день. Реально цель займёт около " + std::to_string(realWeeks) + " нед.";
        }
    }
    else
    {
        dailyCalories = maintenance;
    }

    // Белок считается от безжировой массы (г на кг), а не от процента калорий.
    // Затем ограничивается по полному весу: не меньше MIN и не больше MAX г на кг.
    double proteinPerLean = Tuning::PROTEIN_PER_KG_LEAN_MAINTAIN;
    double fatShare = Tuning::FAT_SHARE_DEFAULT;
    if (goal == Goal::LOSE_WEIGHT)
        proteinPerLean = Tuning::PROTEIN_PER_KG_LEAN_LOSE;
    else if (goal == Goal::CUTTING)
    {
        proteinPerLean = Tuning::PROTEIN_PER_KG_LEAN_CUT;
        fatShare = Tuning::FAT_SHARE_CUT_GAIN;
    }
    else if (goal == Goal::GAIN_MASS)
    {
        proteinPerLean = Tuning::PROTEIN_PER_KG_LEAN_GAIN;
        fatShare = Tuning::FAT_SHARE_CUT_GAIN;
    }

    dailyProteins = proteinPerLean * leanMassOf(weight, bodyFat);
    dailyProteins = std::clamp(dailyProteins, Tuning::MIN_PROTEIN_PER_KG * weight,
                               Tuning::MAX_PROTEIN_PER_KG * weight);
    dailyFats = std::max(dailyCalories * fatShare / 9.0, Tuning::MIN_FAT_PER_KG * weight);

    // Углеводов не должно быть меньше белка: при необходимости слегка снижаем белок
    // (но не ниже MIN_PROTEIN_PER_KG). Углеводы = (ккал - 9*Ж - 4*Б) / 4 >= Б  =>  Б <= (ккал - 9*Ж) / 8
    // На сушке приоритет у белка: там требуем лишь минимум углеводов (MIN_CARBS_G),
    // иначе правило "углеводы >= белок" возвращало бы белок к прежней норме.
    //   (ккал - 9*Ж - 4*Б) / 4 >= MIN_CARBS_G  =>  Б <= (ккал - 9*Ж - 4*MIN_CARBS_G) / 4
    double maxProteinForCarbs = (goal == Goal::CUTTING)
                                    ? (dailyCalories - dailyFats * 9.0 - Tuning::MIN_CARBS_G * 4.0) / 4.0
                                    : (dailyCalories - dailyFats * 9.0) / 8.0;
    if (dailyProteins > maxProteinForCarbs)
        dailyProteins = std::max(Tuning::MIN_PROTEIN_PER_KG * weight, maxProteinForCarbs);

    dailyCarbs = (dailyCalories - dailyProteins * 4.0 - dailyFats * 9.0) / 4.0;
    if (dailyCarbs < Tuning::MIN_CARBS_G)
    {
        dailyCarbs = Tuning::MIN_CARBS_G;
        dailyFats = std::max(Tuning::MIN_FAT_PER_KG * weight,
                             (dailyCalories - dailyProteins * 4.0 - dailyCarbs * 4.0) / 9.0);
    }

    // Нормы воды и клетчатки
    dailyWater = weight * 35.0;
    dailyFiber = 25.0;

    // Норма сна в зависимости от возраста, пола и активности
    if (age < 18)
        sleepHours = 9.0;
    else if (age < 65)
        sleepHours = 8.0;
    else
        sleepHours = 7.5;

    if (gender == Gender::FEMALE)
        sleepHours += 0.5;
    if (avgActivityCalories > 300.0)
        sleepHours += 0.5;
    else if (avgActivityCalories < 100.0)
        sleepHours -= 0.5;

    // Норма расхода на активность: плановый расход или доля калорий, если плана нет
    optimalActivityCal = (avgActivityCalories > 0.0) ? avgActivityCalories
                                                     : dailyCalories * Tuning::OPTIMAL_ACTIVITY_SHARE;
}

// Публичный метод для принудительного пересчета норм
void UserProfile::updateNorms()
{
    if (weight > 0.0 && height > 0.0 && age > 0)
        calcDailyNorms();
}

// Новое взвешивание: меняется текущий вес, нормы пересчитываются
void UserProfile::updateWeight(double newKg)
{
    if (newKg < 30.0 || newKg > 300.0)
        return;
    weight = newKg;
    updateNorms();
}

// Достигнут ли целевой вес
bool UserProfile::isGoalReached() const
{
    if (goal == Goal::LOSE_WEIGHT || goal == Goal::CUTTING)
        return weight <= targetWeight;
    if (goal == Goal::GAIN_MASS)
        return weight >= targetWeight;
    return false;
}

// Обновляет статус пользователя на основе количества дней подряд (стрика)
void UserProfile::updateStatus(int streakDays)
{
    Status newStatus = Status::BEGINNER;

    if (streakDays >= 10)
        newStatus = Status::MACHINE;
    else if (streakDays >= 7)
        newStatus = Status::IRON_WILL;
    else if (streakDays >= 3)
        newStatus = Status::STARTED;

    // Статус только растёт: сравниваем через приведение к int (enum class)
    if (static_cast<int>(newStatus) > static_cast<int>(status))
    {
        status = newStatus;
        hasNewInfo = true; // Включаем звездочку
    }
}

// Убирает флаг новой информации (звездочку) после просмотра
void UserProfile::markInfoAsRead() { hasNewInfo = false; }

// ---------------------------------------------------------------------------
//  Вывод
// ---------------------------------------------------------------------------

void UserProfile::print() const
{
    ui::title("Личные данные");

    ui::section("Профиль");
    ui::row("Никнейм", nickname);
    ui::row("Пол, возраст", std::string(gender == Gender::FEMALE ? "женский" : "мужской") + ", " + std::to_string(age));
    ui::row("Вес, рост", ui::num(weight) + " кг, " + ui::num(height, 0) + " см");
    ui::row("Процент жира", ui::num(bodyFat, 0) + "%");
    ui::row("Статус", statusName(status));
    std::cout << "\n";

    ui::section("Цель");
    ui::row("Цель", goalName(goal));
    if (goal != Goal::MAINTAIN)
    {
        ui::row("Вес", ui::num(startWeight) + " -> " + ui::num(targetWeight) + " кг, срок " +
                           std::to_string(weeksToGoal) + " нед.");

        double total = targetWeight - startWeight;
        double done = weight - startWeight;
        double fraction = (std::fabs(total) > 0.01) ? done / total : 0.0;
        if (fraction <= 0.0)
            fraction = 0.0; // включая -0.0, чтобы не печаталось "-0%"
        if (fraction > 1.0)
            fraction = 1.0;
        ui::row("Прогресс", ui::num(weight) + " кг  " + ui::bar(fraction, 20) + "  " +
                                ui::num(fraction * 100.0, 0) + "%");
    }
    std::cout << "\n";

    ui::section("Нормы на день");
    ui::row("Калории", ui::bold(ui::num(dailyCalories, 0) + " ккал"));
    if (goal != Goal::MAINTAIN)
    {
        double maint = dailyCalories - appliedDeltaKcal;
        ui::row("", ui::dim("поддержание " + ui::num(maint, 0) + (appliedDeltaKcal < 0 ? " - " : " + ") +
                            ui::num(std::fabs(appliedDeltaKcal), 0) + " ккал"));
    }
    ui::row("Белки", ui::num(dailyProteins, 0) + " г  " + ui::dim("(" + ui::num(dailyProteins / weight, 1) + " г на кг веса)"));
    ui::row("Жиры", ui::num(dailyFats, 0) + " г");
    ui::row("Углеводы", ui::num(dailyCarbs, 0) + " г");
    ui::row("Вода", ui::num(dailyWater, 0) + " мл");
    ui::row("Клетчатка", ui::num(dailyFiber, 0) + " г");
    ui::row("Сон", ui::num(sleepHours) + " ч");
    std::cout << "\n";

    ui::section("Расход энергии");
    ui::row("Базовый обмен", ui::num(basalMetabolism, 0) + " ккал");
    ui::row("Обычный день", ui::num(baseExpenditure, 0) + " ккал");
    ui::row("Тренировки", ui::num(avgActivityCalories, 0) + " ккал в день");

    if (!paceNote.empty())
    {
        std::cout << "\n";
        ui::warn(paceNote);
    }
}

// Сбрасывает все данные профиля, кроме никнейма (пункт "Результат")
void UserProfile::reset()
{
    age = 0;
    weight = 0.0;
    startWeight = 0.0;
    height = 0.0;
    bodyFat = 0.0;
    targetWeight = 0.0;
    goal = Goal::MAINTAIN;
    weeksToGoal = 0;
    gender = Gender::MALE;
    activityPerKg = 0.0;
    avgActivityCalories = 0.0;
    baseExpenditure = 0.0;
    dailyCalories = 0.0;
    dailyProteins = 0.0;
    dailyFats = 0.0;
    dailyCarbs = 0.0;
    dailyWater = 0.0;
    dailyFiber = 0.0;
    basalMetabolism = 0.0;
    sleepHours = 0.0;
    optimalActivityCal = 0.0;
    appliedDeltaKcal = 0.0;
    plannedDeltaKcal = 0.0;
    paceNote.clear();
    status = Status::BEGINNER;
    hasNewInfo = false;
}

// ---------------------------------------------------------------------------
//  Бинарный файл
// ---------------------------------------------------------------------------
// Рассчитываемые нормы в файл не пишем: после загрузки они считаются заново
// по текущим настройкам (блок Tuning), поэтому изменение настроек сразу
// действует и на уже созданных пользователей.

void UserProfile::save(std::ofstream &out) const
{
    out.write(nickname, 32);
    out.write(reinterpret_cast<const char *>(&age), sizeof(int));
    out.write(reinterpret_cast<const char *>(&weight), sizeof(double));
    out.write(reinterpret_cast<const char *>(&startWeight), sizeof(double));
    out.write(reinterpret_cast<const char *>(&height), sizeof(double));
    out.write(reinterpret_cast<const char *>(&bodyFat), sizeof(double));
    out.write(reinterpret_cast<const char *>(&targetWeight), sizeof(double));
    out.write(reinterpret_cast<const char *>(&goal), sizeof(Goal));
    out.write(reinterpret_cast<const char *>(&gender), sizeof(Gender));
    out.write(reinterpret_cast<const char *>(&weeksToGoal), sizeof(int));
    out.write(reinterpret_cast<const char *>(&activityPerKg), sizeof(double));
    out.write(reinterpret_cast<const char *>(&status), sizeof(Status));
    out.write(reinterpret_cast<const char *>(&hasNewInfo), sizeof(bool));
}

void UserProfile::load(std::ifstream &in)
{
    in.read(nickname, 32);
    nickname[31] = '\0';

    in.read(reinterpret_cast<char *>(&age), sizeof(int));
    in.read(reinterpret_cast<char *>(&weight), sizeof(double));
    in.read(reinterpret_cast<char *>(&startWeight), sizeof(double));
    in.read(reinterpret_cast<char *>(&height), sizeof(double));
    in.read(reinterpret_cast<char *>(&bodyFat), sizeof(double));
    in.read(reinterpret_cast<char *>(&targetWeight), sizeof(double));
    in.read(reinterpret_cast<char *>(&goal), sizeof(Goal));
    in.read(reinterpret_cast<char *>(&gender), sizeof(Gender));
    in.read(reinterpret_cast<char *>(&weeksToGoal), sizeof(int));
    in.read(reinterpret_cast<char *>(&activityPerKg), sizeof(double));
    in.read(reinterpret_cast<char *>(&status), sizeof(Status));
    in.read(reinterpret_cast<char *>(&hasNewInfo), sizeof(bool));

    // Защита от повреждённых значений перечислений
    if (static_cast<int>(goal) < 0 || static_cast<int>(goal) > 3)
        goal = Goal::MAINTAIN;
    if (static_cast<int>(gender) < 0 || static_cast<int>(gender) > 1)
        gender = Gender::MALE;
    if (static_cast<int>(status) < 0 || static_cast<int>(status) > 3)
        status = Status::BEGINNER;

    if (in)
        updateNorms();
}

std::size_t UserProfile::binarySize()
{
    return 32 + sizeof(int) * 2 + sizeof(double) * 7 + sizeof(Goal) + sizeof(Gender) + sizeof(Status) + sizeof(bool);
}
