#ifndef CALENDAR_HPP
#define CALENDAR_HPP

#include "Diary.hpp"
#include "Date.hpp"
#include "DiaryEntry.hpp"
#include "UserProfile.hpp"
#include <iostream>

/*
 Класс Calendar - это архив записей дневника.
 Он не хранит данные сам, а работает как "вид" на класс Diary.
 Позволяет просматривать записи по датам, искать их, удалять
 и получать конкретную запись для редактирования.
 */
class Calendar
{
private:
    Diary &diary; // ссылка на дневник, откуда берутся все данные

public:
    explicit Calendar(Diary &d);

    // Таблица всех записей, отсортированных по дате.
    // Если передан профиль, считаются и показываются расход на активности и нормы.
    void printAll(const UserProfile *user = nullptr) const;

    // Поиск и вывод записи на конкретную дату. Возвращает false, если записи нет.
    bool searchByDate(const Date &date, const UserProfile *user = nullptr) const;

    // Удаление записи по дате
    bool deleteByDate(const Date &date);

    // Получить запись для редактирования (возвращает указатель или nullptr)
    DiaryEntry *getEntryForEditing(const Date &date);
};

#endif // CALENDAR_HPP