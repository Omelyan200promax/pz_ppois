cmake_minimum_required(VERSION 3.16)
project(pz_ppois LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# По умолчанию Debug: он собирается быстрее всего, а скорость программы здесь не важна
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Тип сборки" FORCE)
endif()

# Все классы проекта собираются один раз в библиотеку core.
# При правке одного .cpp пересобирается только он, а не весь проект.
add_library(core STATIC
    src/ActivityCatalog.cpp
    src/ActivityPlan.cpp
    src/Calendar.cpp
    src/Date.cpp
    src/Diary.cpp
    src/DiaryEntry.cpp
    src/FileManager.cpp
    src/Meal.cpp
    src/PhysicalActivity.cpp
    src/Product.cpp
    src/ProductCatalog.cpp
    src/Report.cpp
    src/SleepRecord.cpp
    src/TestDevMenu.cpp
    src/UserProfile.cpp
    src/Utf8.cpp
    src/WaterRecord.cpp
    src/ui.cpp
)
target_include_directories(core PUBLIC include)

# Основная программа
add_executable(pz_ppois app/main.cpp app/menu.cpp)
target_link_libraries(pz_ppois PRIVATE core)

# Генератор демо-данных (два пользователя по 10 дней)
add_executable(seed tools/seed.cpp)
target_link_libraries(seed PRIVATE core)

if(MSVC)
    target_compile_options(core PUBLIC /utf-8 /W3)
else()
    target_compile_options(core PUBLIC -Wall -Wextra)
endif()

# Папка demo_data рядом с проектом заполняется командой: cmake --build build --target demo
add_custom_target(demo
    COMMAND seed "${CMAKE_SOURCE_DIR}/demo_data"
    DEPENDS seed
    COMMENT "Создаю демо-данные в demo_data/"
)

# Тесты (папка tests/) пока не подключены: там заготовки.
# Когда они будут готовы, здесь появится option(BUILD_TESTS ...) и add_subdirectory.
