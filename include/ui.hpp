#ifndef UI_HPP
#define UI_HPP

#include <string>
#include <vector>

/*
 Весь вид консоли и весь ввод пользователя собраны здесь.
 Другие классы не печатают рамки и не читают std::cin напрямую,
 а вызывают эти функции. Поэтому оформление можно поменять в одном месте
 (src/ui.cpp), а ввод везде одинаково защищён от букв вместо чисел.

 Цвета включаются только если вывод идёт в настоящий терминал.
 При запуске через файл или конвейер (app < сценарий.txt > результат.txt)
 в вывод попадает чистый текст.
 */
namespace ui
{
    // Выбрасывается, когда ввод закончился (Ctrl+Z / Ctrl+D или конец файла сценария)
    struct InputClosed
    {
    };

    // Настройка консоли: UTF-8, цвета. Вызывается один раз в начале main.
    void init();

    // ---------- Стили ----------
    std::string bold(const std::string &s);
    std::string dim(const std::string &s);
    std::string red(const std::string &s);
    std::string green(const std::string &s);
    std::string yellow(const std::string &s);
    std::string cyan(const std::string &s);

    // ---------- Вывод ----------
    void title(const std::string &text);   // заголовок экрана
    void section(const std::string &text); // заголовок блока внутри экрана
    void hint(const std::string &text);    // приглушённая подсказка
    void ok(const std::string &text);      // успех (зелёный)
    void warn(const std::string &text);    // предупреждение (жёлтый)
    void error(const std::string &text);   // ошибка (красный)
    void menuItem(int n, const std::string &text);
    void row(const std::string &label, const std::string &value, int labelWidth = 22);

    // Полоска "факт / норма": ratio = факт / норма
    std::string bar(double ratio, int width = 20);

    // Число с заданным количеством знаков после запятой
    std::string num(double v, int precision = 1);

    // ---------- Ввод ----------
    // Читает строку. Бросает InputClosed, если ввод закончился.
    std::string readLine(const std::string &prompt);

    // Число в диапазоне. Принимает и "76.5", и "76,5". При ошибке просит повторить.
    int readInt(const std::string &prompt, int min, int max);
    double readDouble(const std::string &prompt, double min, double max);

    // Вопрос "да/нет". Принимает 1/0, д/н, да/нет, y/n.
    bool askYesNo(const std::string &prompt);

    // Показывает пронумерованные варианты и возвращает выбранный номер (с 1)
    int choose(const std::string &prompt, const std::vector<std::string> &options);

    // Несколько номеров через запятую или пробел: "1,3 5". Пустой список означает "ничего".
    // Ввод "0" или пустая строка - пустой список.
    std::vector<int> readIntList(const std::string &prompt, int min, int max);

    // Пауза "нажмите Enter" (для длинных выводов)
    void pause();
}

#endif // UI_HPP
