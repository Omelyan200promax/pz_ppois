#include "menu.hpp"
#include "ActivityPlan.hpp"
#include "Utf8.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

Menu::Menu(const std::string &dir)
    : dataDir(dir),
      fileManager(dir),
      productCatalog(dir + "/catalog.bin"),
      activityCatalog(dir + "/activities.bin"),
      diary(std::string()) // личный дневник каждого пользователя лежит в его файле
{
}

// ---------------------------------------------------------------------------
//  Вход, первая настройка, сохранение
// ---------------------------------------------------------------------------

// Первоначальная настройка нового пользователя
void Menu::showInitialSetup(const std::string &id)
{
    ui::title("Добро пожаловать в трекер питания и активности!");
    diary.clear(); // новый человек начинает с пустого дневника

    user.inputInitialData(id);

    double perKg = ActivityPlan::askFromConsole(activityCatalog, user.getWeight());
    user.setActivityPerKg(perKg);

    user.print();
    std::cout << "\n";
    ui::pause();

    std::cout << "\n";
    ui::hint("Создадим первую запись в дневнике.");
    Date firstDate;
    firstDate.inputFromConsole();
    diary.getOrCreateEntry(firstDate);
}

// Вход по ID. Возвращает false, если пользователь решил выйти.
bool Menu::login()
{
    ui::title("Вход");
    while (true)
    {
        std::string id = ui::readLine("Введите ваш ID (никнейм) или 0 для выхода: ");

        if (id == "0")
            return false;

        if (!FileManager::isValidId(id))
        {
            ui::error("ID не должен быть пустым или длиннее " + std::to_string(FileManager::MAX_ID_LENGTH) +
                      " байт (кириллица - 2 байта на букву).");
            continue;
        }

        // Есть такой ID - открываем личный файл
        if (fileManager.userExists(id))
        {
            if (fileManager.loadUser(id, user, diary))
            {
                ui::ok("С возвращением, " + id + "!");
                return true;
            }
            ui::error("личный файл пользователя повреждён или создан старой версией программы.");
            continue;
        }

        // Не нашли - предлагаем создать нового
        if (!ui::askYesNo("Пользователь \"" + id + "\" не найден. Создать нового?"))
            continue;

        showInitialSetup(id);
        if (!fileManager.createUser(user, diary))
        {
            ui::error("не удалось создать файл пользователя.");
            return false;
        }
        return true;
    }
}

// Сохраняет профиль и дневник текущего пользователя
void Menu::saveCurrentUser()
{
    if (!fileManager.saveUser(user, diary))
        ui::error("не удалось сохранить данные пользователя!");
}

void Menu::run()
{
    try
    {
        if (!login())
            return;

        while (running)
            showMainMenu();
    }
    catch (const ui::InputClosed &)
    {
        // Ввод закончился (конец сценария или Ctrl+Z / Ctrl+D). Данные уже сохранены после каждого действия.
        std::cout << "\n";
    }
}

// Подсчет дней подряд (стрик): считаются подряд идущие даты с заполненной записью,
// начиная с последней заполненной
int Menu::calculateStreak() const
{
    std::vector<int> days;
    for (const auto &e : diary.getAll())
    {
        if (!e.isEmpty())
            days.push_back(e.getDate().toDayNumber());
    }
    if (days.empty())
        return 0;

    std::sort(days.begin(), days.end(), std::greater<int>());
    days.erase(std::unique(days.begin(), days.end()), days.end());

    int streak = 1;
    for (std::size_t i = 0; i + 1 < days.size(); ++i)
    {
        if (days[i] - days[i + 1] == 1)
            streak++;
        else
            break;
    }
    return streak;
}

void Menu::refreshStatus()
{
    user.updateStatus(calculateStreak());
}

// ---------------------------------------------------------------------------
//  Главное меню
// ---------------------------------------------------------------------------

void Menu::showMainMenu()
{
    ui::title("Главное меню");
    ui::hint(user.getNickname() + ", цель: " + goalName(user.getGoal()));

    // Строка про сегодняшний день, если запись уже есть
    for (const auto &e : diary.getAll())
    {
        if (e.getDate() == Date::today() && e.getTotalCalories() > 0.0)
        {
            ui::hint("Сегодня съедено " + ui::num(e.getTotalCalories(), 0) + " из " +
                     ui::num(user.getDailyCalories(), 0) + " ккал");
            break;
        }
    }
    std::cout << "\n";

    ui::menuItem(1, std::string("Личные данные") + (user.getHasNewInfo() ? ui::yellow("  [*] новый статус") : ""));
    ui::menuItem(2, "Дневник (питание и активность)");
    ui::menuItem(3, "Каталог продуктов");
    ui::menuItem(4, "Календарь");
    ui::menuItem(5, "Новая запись");
    ui::menuItem(6, "Отчёт");
    ui::menuItem(7, "Результат (цель достигнута)");
    ui::menuItem(8, "Каталог активностей");
    ui::menuItem(0, "Выход");

    int choice = ui::readInt("Выбор: ", 0, 8);
    switch (choice)
    {
    case 1:
        showPersonalData();
        break;
    case 2:
        showDiary();
        break;
    case 3:
        showProductCatalog();
        break;
    case 4:
        showCalendar();
        break;
    case 5:
        showNewEntry();
        break;
    case 6:
        showReport();
        break;
    case 7:
        showResult();
        break;
    case 8:
        showActivityCatalog();
        break;
    case 0:
        running = false;
        saveCurrentUser();
        productCatalog.saveToFile();
        activityCatalog.saveToFile();
        ui::ok("Данные сохранены. До свидания!");
        break;
    }
}

// ---------------------------------------------------------------------------
//  1. Личные данные
// ---------------------------------------------------------------------------

void Menu::showPersonalData()
{
    refreshStatus();
    while (true)
    {
        user.print();
        user.markInfoAsRead(); // Убираем звездочку
        std::cout << "\n";
        ui::row("Серия дней подряд", std::to_string(calculateStreak()), 20);

        std::cout << "\n";
        ui::menuItem(1, "Обновить вес (новое взвешивание)");
        ui::menuItem(2, "Изменить активности");
        ui::menuItem(0, "Назад");
        int c = ui::readInt("Выбор: ", 0, 2);
        if (c == 0)
            return;
        if (c == 1)
            updateWeightDialog();
        else
            changeActivitiesDialog();
        saveCurrentUser();
    }
}

// Новое взвешивание
void Menu::updateWeightDialog()
{
    double w = ui::readDouble("Текущий вес (кг): ", 30.0, 300.0);
    user.updateWeight(w);
    ui::ok("Вес обновлён, нормы пересчитаны.");
    if (user.isGoalReached())
        ui::ok("Целевой вес достигнут! Подтвердите это в пункте \"Результат\" главного меню.");
}

// Повторный выбор активностей
void Menu::changeActivitiesDialog()
{
    double perKg = ActivityPlan::askFromConsole(activityCatalog, user.getWeight());
    user.setActivityPerKg(perKg);
    ui::ok("Активности обновлены, нормы пересчитаны.");
}

// ---------------------------------------------------------------------------
//  2. Дневник
// ---------------------------------------------------------------------------

void Menu::showDiary()
{
    if (diary.isEmpty())
        ui::hint("Пока нет записей. Начни отслеживать свои калории!");

    Date d;
    d.inputFromConsole();
    DiaryEntry &entry = diary.getOrCreateEntry(d);

    showDiaryEntryMenu(entry);

    refreshStatus();
    saveCurrentUser();
}

// Сколько съедено и сколько осталось до нормы
void Menu::printDayProgress(const DiaryEntry &entry) const
{
    double eaten = entry.getTotalCalories();
    double norm = user.getDailyCalories();
    double left = norm - eaten;

    std::string leftText = left >= 0 ? "осталось " + ui::num(left, 0) : ui::red("перебор " + ui::num(-left, 0));
    std::cout << "  Калории  " << ui::num(eaten, 0) << ui::dim(" из " + ui::num(norm, 0)) << "  "
              << ui::bar(eaten / norm, 16) << "  " << leftText << "\n";
    std::cout << "  " << ui::dim("Б ") << ui::num(entry.getTotalProteins(), 0) << ui::dim("/" + ui::num(user.getDailyProteins(), 0))
              << ui::dim("   Ж ") << ui::num(entry.getTotalFats(), 0) << ui::dim("/" + ui::num(user.getDailyFats(), 0))
              << ui::dim("   У ") << ui::num(entry.getTotalCarbs(), 0) << ui::dim("/" + ui::num(user.getDailyCarbs(), 0))
              << ui::dim("   вода ") << ui::num(entry.getWater().getAmount(), 0) << ui::dim("/" + ui::num(user.getDailyWater(), 0))
              << "\n";
}

void Menu::showDiaryEntryMenu(DiaryEntry &entry)
{
    while (true)
    {
        ui::title("Дневник, " + entry.getDate().toString() + " " + entry.getDate().weekdayShort());
        printDayProgress(entry);
        std::cout << "\n";

        ui::menuItem(1, "Добавить продукт в приём пищи");
        ui::menuItem(2, "Вода");
        ui::menuItem(3, "Сон");
        ui::menuItem(4, "Добавить физическую активность");
        ui::menuItem(5, "Показать запись целиком");
        ui::menuItem(6, "Удалить продукт или активность");
        ui::menuItem(0, "Назад");

        int choice = ui::readInt("Выбор: ", 0, 6);
        switch (choice)
        {
        case 0:
            return;
        case 1:
            addProductToMeal(entry);
            break;
        case 2:
            addWater(entry);
            break;
        case 3:
            entry.getSleep().inputFromConsole();
            ui::ok("Сон записан.");
            break;
        case 4:
            addActivityToEntry(entry);
            break;
        case 5:
            entry.print(user.getDailyWater(), user.getSleepHours(), user.getWeight(), user.getBasalMetabolism());
            ui::pause();
            break;
        case 6:
            removeFromEntry(entry);
            break;
        }
        saveCurrentUser(); // после каждого действия, чтобы ничего не потерять
    }
}

// Добавление продукта в приём пищи
void Menu::addProductToMeal(DiaryEntry &entry)
{
    int meal = ui::choose("Приём пищи: ", {"Завтрак", "Обед", "Ужин", "Перекус"});
    MealType type = static_cast<MealType>(meal - 1);

    std::string query = ui::readLine("Название продукта (часть слова, Enter - показать весь каталог): ");
    std::vector<Product> results = query.empty() ? productCatalog.getAll() : productCatalog.searchByName(query);

    // Нашлось слишком много - показываем начало списка
    const std::size_t LIMIT = 40;
    if (results.size() > LIMIT)
    {
        results.resize(LIMIT);
        ui::hint("Показаны первые " + std::to_string(LIMIT) + ". Уточните запрос, чтобы найти нужное.");
    }

    Product chosen;
    bool haveProduct = false;

    if (results.empty())
    {
        ui::hint("Ничего не найдено.");
        if (!ui::askYesNo("Создать новый продукт?"))
            return;
    }
    else
    {
        for (std::size_t i = 0; i < results.size(); ++i)
        {
            std::cout << utf8::padLeft(std::to_string(i + 1), 3) << "  ";
            results[i].printShort();
        }
        int createNo = static_cast<int>(results.size()) + 1;
        ui::hint("0 - отмена, " + std::to_string(createNo) + " - создать новый продукт");
        int c = ui::readInt("Номер продукта: ", 0, createNo);
        if (c == 0)
            return;
        if (c < createNo)
        {
            chosen = results[static_cast<std::size_t>(c - 1)];
            haveProduct = true;
        }
    }

    if (!haveProduct)
    {
        chosen.inputFromConsole();
        if (productCatalog.addProduct(chosen))
            productCatalog.saveToFile();
        else
            ui::hint("Продукт с таким названием уже есть в каталоге, в дневник он добавлен как введено.");
    }

    entry.getMeal(type).addProductFromConsole(chosen);
    ui::ok("Добавлено.");
    std::cout << "\n";
    printDayProgress(entry);
}

// Вода: добавить или задать всё значение заново
void Menu::addWater(DiaryEntry &entry)
{
    ui::hint("Сейчас: " + ui::num(entry.getWater().getAmount(), 0) + " мл из " + ui::num(user.getDailyWater(), 0));
    int c = ui::choose("Что сделать: ", {"Добавить воды (стакан - около 250 мл)", "Задать общее количество за день"});
    if (c == 1)
    {
        double ml = ui::readDouble("Сколько мл добавить (1-3000): ", 1.0, 3000.0);
        entry.getWater().add(ml);
    }
    else
    {
        entry.getWater().inputFromConsole();
    }
    ui::ok("Вода записана: " + ui::num(entry.getWater().getAmount(), 0) + " мл.");
}

// Добавление физической активности (выбор из списка по номеру)
void Menu::addActivityToEntry(DiaryEntry &entry)
{
    const auto &all = activityCatalog.getAll();
    if (all.empty())
    {
        ui::hint("Каталог активностей пуст. Добавьте активность в пункте 8 главного меню.");
        return;
    }
    activityCatalog.printAll();
    ui::hint("0 - отмена");
    int c = ui::readInt("Номер активности: ", 0, static_cast<int>(all.size()));
    if (c == 0)
        return;

    PhysicalActivity act = all[static_cast<std::size_t>(c - 1)];
    if (act.getName() == ActivityCatalog::WALKING_NAME)
    {
        int steps = walking::askSteps();
        int pace = walking::askPace();
        act = walking::makeActivity(steps, pace);
    }
    else
    {
        act.inputWorkoutFromConsole();
    }

    entry.addActivity(act);
    ui::ok("Добавлено: " + act.getName() + ", " + ui::num(act.getMinutes(), 0) + " мин, около " +
           ui::num(act.calcKcal(user.getWeight()), 0) + " ккал сверх обычного дня.");
}

// Удаление продукта или активности из записи
void Menu::removeFromEntry(DiaryEntry &entry)
{
    struct Ref
    {
        bool isActivity;
        MealType meal;
        std::string name;
    };
    std::vector<Ref> refs;
    std::vector<std::string> lines;

    for (int m = 0; m < 4; ++m)
    {
        MealType type = static_cast<MealType>(m);
        const Meal &meal = entry.getMeal(type);
        for (std::size_t i = 0; i < meal.getProducts().size(); ++i)
        {
            refs.push_back({false, type, meal.getProducts()[i].getName()});
            lines.push_back(mealTypeName(type) + ": " + meal.getProducts()[i].getName() + ", " +
                            ui::num(meal.getGrams()[i], 0) + " г");
        }
    }
    for (const auto &a : entry.getActivities())
    {
        refs.push_back({true, MealType::Breakfast, a.getName()});
        lines.push_back("Активность: " + a.getName() + ", " + ui::num(a.getMinutes(), 0) + " мин");
    }

    if (refs.empty())
    {
        ui::hint("В этой записи пока нечего удалять.");
        return;
    }

    for (std::size_t i = 0; i < lines.size(); ++i)
        std::cout << utf8::padLeft(std::to_string(i + 1), 3) << "  " << lines[i] << "\n";
    ui::hint("0 - отмена");
    int c = ui::readInt("Что удалить (номер): ", 0, static_cast<int>(refs.size()));
    if (c == 0)
        return;

    const Ref &r = refs[static_cast<std::size_t>(c - 1)];
    bool done = r.isActivity ? entry.removeActivity(r.name) : entry.getMeal(r.meal).removeProduct(r.name);
    if (done)
        ui::ok("Удалено.");
}

// ---------------------------------------------------------------------------
//  3. Каталог продуктов
// ---------------------------------------------------------------------------

void Menu::printProductList(const std::vector<Product> &list) const
{
    if (list.empty())
    {
        ui::hint("Ничего не найдено.");
        return;
    }
    ui::hint("Значения на 100 г: ккал, белки, жиры, углеводы, клетчатка");
    for (std::size_t i = 0; i < list.size(); ++i)
    {
        std::cout << utf8::padLeft(std::to_string(i + 1), 3) << "  ";
        list[i].printShort();
    }
}

// Фильтры по калориям и БЖУ
void Menu::filterProducts()
{
    int c = ui::choose("Фильтр по: ", {"калориям (от и до)", "белкам (значение +-5 г)",
                                        "жирам (значение +-3 г)", "углеводам (значение +-7 г)"});
    std::vector<Product> res;
    if (c == 1)
    {
        double lo = ui::readDouble("Калорийность от (ккал на 100 г): ", 0.0, 1000.0);
        double hi = ui::readDouble("Калорийность до (ккал на 100 г): ", lo, 1000.0);
        res = productCatalog.filterByCalories(lo, hi);
    }
    else
    {
        double v = ui::readDouble("Значение (г на 100 г): ", 0.0, 100.0);
        if (c == 2)
            res = productCatalog.filterByProteins(v);
        else if (c == 3)
            res = productCatalog.filterByFats(v);
        else
            res = productCatalog.filterByCarbs(v);
    }
    std::cout << "\n";
    printProductList(res);
}

void Menu::showProductCatalog()
{
    while (true)
    {
        ui::title("Каталог продуктов");
        ui::menuItem(1, "Показать все (по алфавиту)");
        ui::menuItem(2, "Поиск по названию");
        ui::menuItem(3, "Фильтр по калориям и БЖУ");
        ui::menuItem(4, "Добавить продукт");
        ui::menuItem(5, "Изменить продукт");
        ui::menuItem(6, "Удалить продукт");
        ui::menuItem(0, "Назад");

        int c = ui::readInt("Выбор: ", 0, 6);
        if (c == 0)
            return;
        std::cout << "\n";

        if (c == 1)
        {
            productCatalog.sortAlphabetically();
            productCatalog.printAll();
        }
        else if (c == 2)
        {
            std::string q = ui::readLine("Часть названия: ");
            printProductList(productCatalog.searchByName(q));
        }
        else if (c == 3)
        {
            filterProducts();
        }
        else if (c == 4)
        {
            Product p;
            p.inputFromConsole();
            if (productCatalog.addProduct(p))
            {
                productCatalog.saveToFile();
                ui::ok("Продукт добавлен.");
            }
            else
                ui::error("продукт с таким названием уже есть.");
        }
        else
        {
            productCatalog.sortAlphabetically();
            if (productCatalog.isEmpty())
            {
                ui::hint("Каталог пуст.");
                continue;
            }
            productCatalog.printAll();
            ui::hint("0 - отмена");
            int n = ui::readInt("Номер продукта: ", 0, static_cast<int>(productCatalog.size()));
            if (n == 0)
                continue;
            std::string oldName = productCatalog.getAll()[static_cast<std::size_t>(n - 1)].getName();

            if (c == 5)
            {
                ui::hint("Введите новые данные продукта.");
                Product np;
                np.inputFromConsole();
                Product *same = productCatalog.findByName(np.getName());
                if (same != nullptr && np.getName() != oldName)
                    ui::error("продукт с названием \"" + np.getName() + "\" уже есть.");
                else if (productCatalog.editProduct(oldName, np))
                {
                    productCatalog.saveToFile();
                    ui::ok("Продукт изменён. Старые записи дневника не меняются.");
                }
            }
            else if (ui::askYesNo("Удалить \"" + oldName + "\"?"))
            {
                productCatalog.removeProduct(oldName);
                productCatalog.saveToFile();
                ui::ok("Продукт удалён. Старые записи дневника не меняются.");
            }
        }
    }
}

// ---------------------------------------------------------------------------
//  4. Календарь
// ---------------------------------------------------------------------------

void Menu::showCalendar()
{
    while (true)
    {
        ui::title("Календарь");
        calendar.printAll(&user);
        std::cout << "\n";

        ui::menuItem(1, "Открыть и редактировать запись");
        ui::menuItem(2, "Посмотреть запись по дате");
        ui::menuItem(3, "Удалить запись");
        ui::menuItem(0, "Назад");

        int c = ui::readInt("Выбор: ", 0, 3);
        if (c == 0)
            return;

        Date d;
        d.inputFromConsole();

        if (c == 1)
        {
            DiaryEntry &entry = diary.getOrCreateEntry(d);
            showDiaryEntryMenu(entry);
            refreshStatus();
        }
        else if (c == 2)
        {
            if (calendar.searchByDate(d, &user))
                ui::pause();
        }
        else
        {
            if (ui::askYesNo("Удалить запись на " + d.toString() + "?"))
                calendar.deleteByDate(d);
        }
        saveCurrentUser();
    }
}

// ---------------------------------------------------------------------------
//  5. Новая запись, 6. Отчёт, 7. Результат, 8. Каталог активностей
// ---------------------------------------------------------------------------

void Menu::showNewEntry()
{
    Date d;
    d.inputFromConsole();
    diary.getOrCreateEntry(d);
    saveCurrentUser();
    ui::ok("Запись на " + d.toString() + " создана.");
}

void Menu::showReport()
{
    Report::generate(diary, user);
    ui::pause();
}

void Menu::showResult()
{
    ui::title("Результат");
    if (!ui::askYesNo("Вы достигли своей цели?"))
        return;

    ui::ok("Поздравляем! Это отличный результат.");
    ui::hint("Данные сбрасываются для новой цели, никнейм сохраняется.");

    std::string nick = user.getNickname();
    user.reset();
    diary.clear();
    user.setNickname(nick);
    saveCurrentUser(); // чтобы при обрыве не осталось старых данных

    showInitialSetup(nick);
    saveCurrentUser();
}

void Menu::showActivityCatalog()
{
    while (true)
    {
        ui::title("Каталог активностей");
        activityCatalog.sortAlphabetically();
        activityCatalog.printAll();
        std::cout << "\n";
        ui::menuItem(1, "Добавить активность");
        ui::menuItem(2, "Удалить активность");
        ui::menuItem(0, "Назад");

        int c = ui::readInt("Выбор: ", 0, 2);
        if (c == 0)
            return;

        if (c == 1)
        {
            PhysicalActivity a;
            a.inputFromConsole();
            if (activityCatalog.addActivity(a))
            {
                activityCatalog.saveToFile();
                ui::ok("Активность добавлена.");
            }
            else
                ui::error("активность с таким названием уже есть.");
        }
        else if (!activityCatalog.isEmpty())
        {
            ui::hint("0 - отмена");
            int n = ui::readInt("Номер активности: ", 0, static_cast<int>(activityCatalog.size()));
            if (n == 0)
                continue;
            std::string name = activityCatalog.getAll()[static_cast<std::size_t>(n - 1)].getName();
            if (name == ActivityCatalog::WALKING_NAME)
                ui::error("ходьбу удалить нельзя: для неё работает ввод шагов.");
            else if (ui::askYesNo("Удалить \"" + name + "\"?"))
            {
                activityCatalog.removeActivity(name);
                activityCatalog.saveToFile();
                ui::ok("Активность удалена.");
            }
        }
    }
}
