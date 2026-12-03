#ifndef ACTIVITYPLAN_HPP
#define ACTIVITYPLAN_HPP

#include "ActivityCatalog.hpp"
#include "PhysicalActivity.hpp"

/*
 Ходьба - особая активность: её удобнее задавать шагами, а не минутами.
 Здесь лежат готовые значения шагов, темпы ходьбы и перевод шагов в минуты.
 */
namespace walking
{
    // Темп ходьбы: шагов в минуту и MET при таком темпе
    struct Pace
    {
        const char *name;
        double stepsPerMin;
        double met;
    };

    // Три темпа: медленный, средний, быстрый
    const Pace &pace(int index); // index 0..2

    // Спросить число шагов в день (готовые варианты или свой ввод)
    int askSteps();

    // Спросить темп ходьбы (возвращает индекс 0..2)
    int askPace();

    // Минуты ходьбы по числу шагов и темпу
    double minutesFor(int steps, int paceIndex);

    // Готовая запись ходьбы для дневника: название, MET по темпу, минуты
    PhysicalActivity makeActivity(int steps, int paceIndex);
}

/*
 План активности пользователя: что он делает регулярно.
 Из плана получается средний расход калорий в день, который входит в норму калорий.
 */
class ActivityPlan
{
public:
    // Диалог: выбор активностей списком, потом уточнение времени и частоты
    // для каждой выбранной. Возвращает расход ккал в день на 1 кг веса
    // (так расход пересчитывается сам, когда меняется вес).
    static double askFromConsole(const ActivityCatalog &catalog, double weightKg);
};

#endif // ACTIVITYPLAN_HPP
