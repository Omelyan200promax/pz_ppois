#ifndef MENU_HPP
#define MENU_HPP

#include "UserProfile.hpp"
#include "ProductCatalog.hpp"
#include "ActivityCatalog.hpp"
#include "Diary.hpp"
#include "Calendar.hpp"
#include "Report.hpp"
#include "FileManager.hpp"
#include <string>

class Menu
{
private:
    std::string dataDir;
    FileManager fileManager;
    ProductCatalog productCatalog;
    ActivityCatalog activityCatalog;
    UserProfile user;
    Diary diary;
    Calendar calendar{diary};
    bool running = true;

    // --- Вход и сохранение ---
    bool login();                                 // Ввод ID: открыть существующего или создать нового
    void saveCurrentUser();                       // Сохранить профиль + дневник в личный файл
    void showInitialSetup(const std::string &id); // Ввод данных нового пользователя
    void refreshStatus();                         // Обновить статус по серии дней подряд
    int calculateStreak() const;                  // Подсчет дней подряд

    // --- Пункты меню ---
    void showMainMenu();
    void showPersonalData();
    void showDiary();
    void showProductCatalog();
    void showCalendar();
    void showNewEntry();
    void showReport();
    void showResult();
    void showActivityCatalog();

    // --- Личные данные ---
    void updateWeightDialog();
    void changeActivitiesDialog();

    // --- Дневник ---
    void showDiaryEntryMenu(DiaryEntry &entry);
    void printDayProgress(const DiaryEntry &entry) const;
    void addProductToMeal(DiaryEntry &entry);
    void addWater(DiaryEntry &entry);
    void addActivityToEntry(DiaryEntry &entry);
    void removeFromEntry(DiaryEntry &entry);

    // --- Каталог продуктов ---
    void printProductList(const std::vector<Product> &list) const;
    void filterProducts();

public:
    // dir - папка, где хранятся все данные (пользователи, каталоги)
    explicit Menu(const std::string &dir = "data");
    void run();
};

#endif // MENU_HPP
