#include "FileManager.hpp"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

namespace
{
    // Метка в начале личного файла: по ней видно, что это наш файл, и какой версии формат
    const std::uint32_t FILE_MAGIC = 0x4B525444; // "DTRK" в little-endian
    const std::uint32_t FILE_VERSION = 2; // 2: профиль хранит startWeight и план активности

    const std::size_t ID_FIELD_SIZE = 32;                                    // char id[32] в индексе
    const std::size_t INDEX_HEADER_SIZE = sizeof(std::uint32_t);             // count
    const std::size_t INDEX_RECORD_SIZE = ID_FIELD_SIZE + sizeof(std::uint32_t); // id + fileNo

    template <typename T>
    void writeValue(std::ofstream &out, const T &v)
    {
        out.write(reinterpret_cast<const char *>(&v), sizeof(T));
    }

    template <typename T>
    bool readValue(std::ifstream &in, T &v)
    {
        in.read(reinterpret_cast<char *>(&v), sizeof(T));
        return static_cast<bool>(in);
    }

    // Заменяет dst файлом tmp. Так данные не теряются, если программа
    // оборвётся посреди записи: старый файл остаётся целым, пока новый не дописан.
    bool commitFile(const fs::path &tmp, const fs::path &dst)
    {
        std::error_code ec;
        fs::rename(tmp, dst, ec);
        if (ec)
        {
            std::error_code ignore;
            fs::remove(tmp, ignore);
            return false;
        }
        return true;
    }
}

FileManager::FileManager(const std::string &dir)
    : dataDir(dir), indexPath((fs::path(dir) / "users.bin").string())
{
    std::error_code ec;
    fs::create_directories(dataDir, ec);
    if (ec)
    {
        std::cerr << "Не удалось создать папку данных: " << dataDir << "\n";
    }

    if (!loadIndex())
    {
        indexOk = false;
        index.clear();
        std::cerr << "Файл " << indexPath << " повреждён. Новые пользователи создаваться не будут.\n";
    }
}

// Читает users.bin. Если файла нет - это не ошибка (просто ещё нет пользователей).
bool FileManager::loadIndex()
{
    index.clear();

    std::ifstream in(indexPath, std::ios::binary);
    if (!in.is_open())
        return true;

    std::uint32_t count = 0;
    if (!readValue(in, count))
        return false;

    // Проверка целостности: размер файла должен точно соответствовать count
    std::error_code ec;
    std::uintmax_t actual = fs::file_size(indexPath, ec);
    std::uintmax_t expected = INDEX_HEADER_SIZE + static_cast<std::uintmax_t>(count) * INDEX_RECORD_SIZE;
    if (ec || actual != expected)
        return false;

    for (std::uint32_t i = 0; i < count; ++i)
    {
        char buf[ID_FIELD_SIZE];
        IndexRecord rec;
        in.read(buf, ID_FIELD_SIZE);
        if (!in || !readValue(in, rec.fileNo))
            return false;
        buf[ID_FIELD_SIZE - 1] = '\0';
        rec.id = buf;
        index.push_back(rec);
    }
    return true;
}

// Записывает users.bin целиком (через временный файл)
bool FileManager::saveIndex() const
{
    fs::path finalPath(indexPath);
    fs::path tmpPath = finalPath;
    tmpPath += ".tmp";

    {
        std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
        if (!out.is_open())
            return false;

        writeValue(out, static_cast<std::uint32_t>(index.size()));
        for (const auto &rec : index)
        {
            char buf[ID_FIELD_SIZE] = {0}; // нули в хвосте, чтобы в файле не было мусора
            std::memcpy(buf, rec.id.c_str(), rec.id.size());
            out.write(buf, ID_FIELD_SIZE);
            writeValue(out, rec.fileNo);
        }
        out.flush();
        if (!out)
            return false;
    } // файл закрыт здесь - только теперь его можно переименовывать

    return commitFile(tmpPath, finalPath);
}

const FileManager::IndexRecord *FileManager::find(const std::string &id) const
{
    for (const auto &rec : index)
    {
        if (rec.id == id)
            return &rec;
    }
    return nullptr;
}

std::string FileManager::userFilePath(std::uint32_t fileNo) const
{
    return (fs::path(dataDir) / ("user_" + std::to_string(fileNo) + ".bin")).string();
}

// Следующий свободный номер файла (максимальный + 1)
std::uint32_t FileManager::nextFileNo() const
{
    std::uint32_t maxNo = 0;
    for (const auto &rec : index)
    {
        if (rec.fileNo > maxNo)
            maxNo = rec.fileNo;
    }
    return maxNo + 1;
}

bool FileManager::isValidId(const std::string &id)
{
    if (id.empty() || id.size() > MAX_ID_LENGTH)
        return false;

    bool hasVisibleChar = false;
    for (unsigned char c : id)
    {
        if (c < 32 || c == 127) // управляющие символы
            return false;
        if (c != ' ')
            hasVisibleChar = true;
    }
    return hasVisibleChar; // "   " не считается ID
}

bool FileManager::userExists(const std::string &id) const
{
    return find(id) != nullptr;
}

// Пишет личный файл: заголовок + профиль + дневник (через временный файл)
bool FileManager::writeUserFile(std::uint32_t fileNo, const UserProfile &user, const Diary &diary) const
{
    fs::path finalPath(userFilePath(fileNo));
    fs::path tmpPath = finalPath;
    tmpPath += ".tmp";

    {
        std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
        if (!out.is_open())
            return false;

        writeValue(out, FILE_MAGIC);
        writeValue(out, FILE_VERSION);
        user.save(out);
        diary.save(out);
        out.flush();
        if (!out)
            return false;
    }

    return commitFile(tmpPath, finalPath);
}

bool FileManager::createUser(const UserProfile &user, const Diary &diary)
{
    const std::string id = user.getNickname();

    if (!indexOk || !isValidId(id) || userExists(id))
        return false;

    const std::uint32_t fileNo = nextFileNo();

    // Порядок важен: СНАЧАЛА личный файл, ПОТОМ запись в индекс.
    // Тогда в users.bin никогда не окажется ID, для которого нет файла.
    if (!writeUserFile(fileNo, user, diary))
        return false;

    IndexRecord rec;
    rec.id = id;
    rec.fileNo = fileNo;
    index.push_back(rec);

    if (!saveIndex())
    {
        index.pop_back();
        std::error_code ec;
        fs::remove(userFilePath(fileNo), ec);
        return false;
    }
    return true;
}

bool FileManager::saveUser(const UserProfile &user, const Diary &diary) const
{
    const IndexRecord *rec = find(user.getNickname());
    if (!rec)
        return false;
    return writeUserFile(rec->fileNo, user, diary);
}

bool FileManager::loadUser(const std::string &id, UserProfile &user, Diary &diary) const
{
    const IndexRecord *rec = find(id);
    if (!rec)
        return false;

    std::ifstream in(userFilePath(rec->fileNo), std::ios::binary);
    if (!in.is_open())
        return false;

    std::uint32_t magic = 0, version = 0;
    if (!readValue(in, magic) || !readValue(in, version))
        return false;
    if (magic != FILE_MAGIC || version != FILE_VERSION)
        return false;

    // Профиль читаем во временный объект и проверяем, что файл принадлежит именно этому ID
    UserProfile loadedUser;
    loadedUser.load(in);
    if (!in || loadedUser.getNickname() != id)
        return false;

    // Diary::load сам ничего не меняет, если чтение не удалось
    if (!diary.load(in))
        return false;

    user = loadedUser;
    return true;
}
