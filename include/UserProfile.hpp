#ifndef USERPROFILE_HPP
#define USERPROFILE_HPP

#include "Date.hpp"
#include <string>
#include <fstream>
#include <iostream>

// Цель пользователя (определяет дефицит/профицит калорий и БЖУ)
enum class Goal
{
    LOSE_WEIGHT, // Похудение
    CUTTING,     // Сушка
    GAIN_MASS,   // Набор массы
    MAINTAIN     // Поддержание веса
};

// Статус пользователя (зависит от количества дней подряд в дневнике)
enum class Status
{
    BEGINNER,  // Новичок
    STARTED,   // Начало положено
    IRON_WILL, // Стальная сила воли
    MACHINE    // Машина
};

// Пол (необходим для точного расчета базового метаболизма)
enum class Gender
{
    MALE,  // Мужской
    FEMALE // Женский
};

// Названия для вывода
std::string goalName(Goal g);
std::string statusName(Status s);

class UserProfile
{
private:
    // --- Личные данные пользователя ---
    char nickname[32] = {0}; // Никнейм (используется как уникальный ID)
    int age = 0;
    double weight = 0.0;      // текущий вес
    double startWeight = 0.0; // вес в момент постановки цели (нужен для прогресса и плана)
    double height = 0.0;
    double bodyFat = 0.0;
    double targetWeight = 0.0;
    int weeksToGoal = 0; // Желаемый срок достижения цели (в неделях), для поддержания - 0
    Goal goal = Goal::MAINTAIN;
    Gender gender = Gender::MALE;

    // --- План активности ---
    // Плановый расход на тренировки, ккал в день на 1 кг веса (сверх покоя).
    // Хранится на кг, чтобы расход сам менялся при изменении веса.
    double activityPerKg = 0.0;

    // --- Рассчитанные нормы (заполняются автоматически) ---
    double avgActivityCalories = 0.0; // плановый расход на активности в день (из плана)
    double baseExpenditure = 0.0;     // расход без тренировок: BMR * коэффициент повседневной активности
    double dailyCalories = 0.0;
    double dailyProteins = 0.0;
    double dailyFats = 0.0;
    double dailyCarbs = 0.0;
    double dailyWater = 0.0;
    double dailyFiber = 0.0;
    double basalMetabolism = 0.0; // BMR (базовый обмен веществ)
    double sleepHours = 0.0;
    double optimalActivityCal = 0.0;

    // --- Служебные результаты расчёта (не сохраняются, считаются заново) ---
    double appliedDeltaKcal = 0.0;  // дефицит (минус) или профицит (плюс), который реально применён
    double plannedDeltaKcal = 0.0;  // дефицит/профицит, который требует выбранный срок
    std::string paceNote;           // пояснение, если срок пришлось ограничить

    // --- Статус и уведомления ---
    Status status = Status::BEGINNER;
    bool hasNewInfo = false; // Флаг для отображения звездочки (есть новый статус)

    // --- Вспомогательные методы расчета ---
    void calcBasalMetabolism(); // Расчет BMR: смесь формул Миффлина-Сан Жеора и Кэтча-Макардла (учитывает процент жира)
    void calcDailyNorms();      // Пересчет всех норм (калории, БЖУ, вода, сон)

    // --- Части диалога ввода ---
    void askBodyFat();
    void askGoalAndTarget();
    // Возвращает false, если пользователь решил изменить целевой вес
    bool askWeeks();

public:
    UserProfile() = default;

    // --- Геттеры (нужны для Diary, Report и Menu) ---
    std::string getNickname() const;
    int getAge() const;
    double getWeight() const;
    double getStartWeight() const;
    double getHeight() const;
    double getBodyFat() const;
    double getTargetWeight() const;
    int getWeeksToGoal() const;
    Goal getGoal() const;
    Gender getGender() const;
    double getDailyCalories() const;
    double getDailyProteins() const;
    double getDailyFats() const;
    double getDailyCarbs() const;
    double getDailyWater() const;
    double getDailyFiber() const;
    double getBasalMetabolism() const;
    double getBaseExpenditure() const; // расход без тренировок (BMR * 1.2)
    double getSleepHours() const;
    Status getStatus() const;
    bool getHasNewInfo() const;
    double getAvgActivityCalories() const; // плановый расход на активности в день
    double getOptimalActivityCal() const;
    double getActivityPerKg() const;
    double getAppliedDeltaKcal() const;

    // --- Сеттеры ---
    void setNickname(const std::string &nick);
    // Плановый расход на активности (ккал в день на 1 кг веса). Пересчитывает нормы.
    void setActivityPerKg(double perKg);
    // Задать средний расход в ккал/день (для тестов). Переводится в расход на кг.
    void setAvgActivityCalories(double cal);

    // --- Ввод и обновление ---
    // Ввод данных при первом запуске (без активностей - их спрашивает ActivityPlan).
    // Если передан presetId, никнейм не спрашивается, а берётся из него.
    void inputInitialData(const std::string &presetId = "");
    // Заполнение без диалога (для демо-данных). Возвращает false, если данные не прошли проверку.
    bool configure(const std::string &nick, Gender g, int ageYears, double weightKg, double heightCm,
                   double bodyFatPercent, Goal goalType, double targetKg, int weeks, double activityKcalPerKgDay);
    void updateNorms();               // Принудительный пересчет норм
    void updateWeight(double newKg);  // Новое взвешивание: меняет вес и пересчитывает нормы
    bool isGoalReached() const;       // Достигнут ли целевой вес

    // --- Проверки и статусы ---
    bool isWeightLossSafe() const;     // Не быстрее ли выбранный срок безопасного предела
    int getMinWeeks() const;           // Минимальный безопасный срок (недель)
    int getOptimalWeeks() const;       // Рекомендуемый срок (недель)
    static double maxWeeklyRatePct(Goal g); // предел темпа, % массы тела в неделю
    static double recWeeklyRatePct(Goal g); // рекомендуемый темп
    double minHealthyWeight() const;   // нижняя граница веса при текущей мышечной массе
    void updateStatus(int streakDays); // Обновление статуса на основе стрика (дней подряд)
    void markInfoAsRead();             // Убрать звездочку нового статуса

    // --- Вывод и сброс ---
    void print() const; // Вывод личных данных и норм
    void reset();       // Сброс всех данных, кроме никнейма (пункт "Результат")

    // --- Бинарный файл ---
    void save(std::ofstream &out) const;
    void load(std::ifstream &in);
    static std::size_t binarySize(); // Размер записи в файле (в байтах)
};

#endif // USERPROFILE_HPP
