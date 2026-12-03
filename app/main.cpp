#include "menu.hpp"
#include "TestDevMenu.hpp"
#include "ui.hpp"
#include <cstring>
#include <iostream>
#include <string>

// Запуск:
//   pz_ppois                      обычная работа, данные в папке data/
//   pz_ppois --data-dir <папка>   использовать другую папку данных (например, с демо-данными)
//   pz_ppois --dev                меню разработчика (проверка отдельных классов)
//   pz_ppois --help               подсказка по запуску
int main(int argc, char *argv[])
{
    ui::init();

    std::string dataDir = "data";
    bool devMode = false;

    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--dev") == 0)
        {
            devMode = true;
        }
        else if (std::strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc)
        {
            dataDir = argv[++i];
        }
        else
        {
            std::cout << "Запуск:\n"
                      << "  pz_ppois                      обычная работа (данные в папке data)\n"
                      << "  pz_ppois --data-dir <папка>   другая папка данных (например, demo_data)\n"
                      << "  pz_ppois --dev                меню разработчика\n";
            return std::strcmp(argv[i], "--help") == 0 ? 0 : 1;
        }
    }

    try
    {
        if (devMode)
        {
            TestDevMenu test;
            test.run();
        }
        else
        {
            Menu menu(dataDir);
            menu.run();
        }
    }
    catch (const ui::InputClosed &)
    {
        std::cout << "\n";
    }
    return 0;
}
