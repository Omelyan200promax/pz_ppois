#include "Calendar.hpp"
#include "ui.hpp"
#include "Utf8.hpp"
#include <algorithm>
#include <vector>

// Конструктор: сохраняет ссылку на дневник для дальнейшей работы
Calendar::Calendar(Diary &d) : diary(d)
{
}

// Выводит таблицу всех записей дневника по возрастанию даты
void Calendar::printAll(const UserProfile *user) const
{
    if (diary.isEmpty())
    {
        ui::hint("Записей пока нет.");
        return;
    }

    std::vector<DiaryEntry> sorted = diary.getAll();
    std::sort(sorted.begin(), sorted.end());

    std::cout << ui::dim(utf8::padRight("  Дата", 18) + utf8::padLeft("ккал", 6) + utf8::padLeft("Б", 6) +
                         utf8::padLeft("Ж", 6) + utf8::padLeft("У", 6) + utf8::padLeft("актив.", 9) +
                         utf8::padLeft("вода", 7) + utf8::padLeft("сон", 6))
              << "\n";

    for (const auto &e : sorted)
    {
        std::string dateText = "  " + e.getDate().toString() + " " + e.getDate().weekdayShort();
        if (e.isEmpty())
        {
            std::cout << utf8::padRight(dateText, 18) << ui::dim("пусто") << "\n";
            continue;
        }
        double burned = user ? e.getBurnedKcal(user->getWeight()) : 0.0;
        std::cout << utf8::padRight(dateText, 18)
                  << utf8::padLeft(ui::num(e.getTotalCalories(), 0), 6)
                  << utf8::padLeft(ui::num(e.getTotalProteins(), 0), 6)
                  << utf8::padLeft(ui::num(e.getTotalFats(), 0), 6)
                  << utf8::padLeft(ui::num(e.getTotalCarbs(), 0), 6)
                  << utf8::padLeft(ui::num(burned, 0), 9)
                  << utf8::padLeft(ui::num(e.getWater().getAmount(), 0), 7)
                  << utf8::padLeft(ui::num(e.getSleep().getHours()), 6) << "\n";
    }
}

// Ищет запись по конкретной дате и выводит её на экран
bool Calendar::searchByDate(const Date &date, const UserProfile *user) const
{
    for (const auto &entry : diary.getAll())
    {
        if (entry.getDate() == date)
        {
            if (user)
                entry.print(user->getDailyWater(), user->getSleepHours(), user->getWeight(), user->getBasalMetabolism());
            else
                entry.print();
            return true;
        }
    }

    ui::hint("Запись на дату " + date.toString() + " не найдена.");
    return false;
}

// Удаляет запись из дневника по указанной дате
bool Calendar::deleteByDate(const Date &date)
{
    if (diary.removeEntry(date))
    {
        ui::ok("Запись на " + date.toString() + " удалена.");
        return true;
    }

    ui::error("запись на " + date.toString() + " не найдена.");
    return false;
}

// Возвращает указатель на запись для редактирования (создает новую, если такой нет)
DiaryEntry *Calendar::getEntryForEditing(const Date &date)
{
    // Используем метод из Diary, который ищет запись (и создает, если нет)
    return &diary.getOrCreateEntry(date);
}