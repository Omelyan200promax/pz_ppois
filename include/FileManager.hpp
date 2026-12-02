#ifndef FILEMANAGER_HPP
#define FILEMANAGER_HPP

#include "UserProfile.hpp"
#include "Diary.hpp"
#include <cstdint>
#include <string>
#include <vector>

/*
 Класс FileManager отвечает за хранение данных ПО ПОЛЬЗОВАТЕЛЯМ.

 Структура на диске:
   data/users.bin        - индекс: список всех ID и номер файла каждого ID
   data/user_<N>.bin     - личный файл пользователя (профиль + дневник)

 Формат users.bin:
   [uint32 count] + count * ( [char id[32]] [uint32 fileNo] )

 Формат user_<N>.bin:
   [uint32 magic] [uint32 version] [UserProfile] [Diary]

 Имя личного файла строится из НОМЕРА, а не из никнейма. Так в никнейме
 можно использовать любые символы (в т.ч. кириллицу и пробелы), и нельзя
 "сломать" путь вводом вроде "../x" или "con".
 */
class FileManager
{
public:
    // Максимальная длина ID в байтах (в UserProfile под никнейм 32 байта, один - под '\0')
    static constexpr std::size_t MAX_ID_LENGTH = 31;

private:
    // Одна строка индекса: ID человека -> номер его личного файла
    struct IndexRecord
    {
        std::string id;
        std::uint32_t fileNo = 0;
    };

    std::string dataDir;
    std::string indexPath;
    std::vector<IndexRecord> index; // копия users.bin в памяти
    bool indexOk = true;            // false, если users.bin оказался повреждён

    bool loadIndex();
    bool saveIndex() const;
    const IndexRecord *find(const std::string &id) const;
    std::string userFilePath(std::uint32_t fileNo) const;
    std::uint32_t nextFileNo() const;
    bool writeUserFile(std::uint32_t fileNo, const UserProfile &user, const Diary &diary) const;

public:
    // Создаёт папку для данных (если её нет) и читает users.bin
    explicit FileManager(const std::string &dir = "data");

    // Допустимый ID: непустой, не длиннее MAX_ID_LENGTH байт, без управляющих символов
    static bool isValidId(const std::string &id);

    // Есть ли такой ID в users.bin
    bool userExists(const std::string &id) const;

    // Новый человек: создаёт его личный файл и вносит ID в users.bin.
    // ID берётся из user.getNickname(). false, если ID некорректен/занят или не удалось записать.
    bool createUser(const UserProfile &user, const Diary &diary);

    // Сохраняет профиль и дневник в личный файл (человек уже должен быть в users.bin)
    bool saveUser(const UserProfile &user, const Diary &diary) const;

    // Открывает личный файл по ID. При любой ошибке user и diary остаются нетронутыми.
    bool loadUser(const std::string &id, UserProfile &user, Diary &diary) const;
};

#endif // FILEMANAGER_HPP
