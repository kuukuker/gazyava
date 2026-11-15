
#ifdef _WIN32
#include <windows.h>
#endif

#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

struct Room {
    int id{};
    string name;
};

struct Equipment {
    int id{};
    string number;
    string name;
    string model;
    string status = "В работе";
    int roomId{};
};

class Inventory {
private:
    vector<Room> rooms;
    vector<Equipment> items;
    int nextItem = 1;
    int nextRoom = 1;
    const string dataFile = "inventory.txt";

    static bool readInt(const string& prompt, int& value) {
        while (true) {
            cout << prompt;
            if (cin >> value) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return true;
            }
            if (cin.eof()) return false;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Введите целое число.\n";
        }
    }

    static string readText(const string& prompt) {
        string value;
        cout << prompt;
        getline(cin, value);
        return value;
    }

    int itemIndex(int id) const {
        for (int i = 0; i < static_cast<int>(items.size()); ++i)
            if (items[i].id == id) return i;
        return -1;
    }

    int roomIndex(int id) const {
        for (int i = 0; i < static_cast<int>(rooms.size()); ++i)
            if (rooms[i].id == id) return i;
        return -1;
    }

    string roomName(int id) const {
        int index = roomIndex(id);
        return index < 0 ? "Не закреплено" : rooms[index].name;
    }

    void save() const {
        ofstream file(dataFile);
        if (!file) {
            cout << "Ошибка сохранения данных.\n";
            return;
        }

        file << "INV1\n" << nextItem << ' ' << nextRoom << '\n';
        file << rooms.size() << '\n';
        for (const Room& room : rooms)
            file << room.id << ' ' << quoted(room.name) << '\n';

        file << items.size() << '\n';
        for (const Equipment& item : items)
            file << item.id << ' ' << quoted(item.number) << ' '
                 << quoted(item.name) << ' ' << quoted(item.model) << ' '
                 << quoted(item.status) << ' ' << item.roomId << '\n';

        file << 0 << '\n';
    }

    void load() {
        ifstream file(dataFile);
        if (!file) return;

        string header;
        getline(file, header);
        if (header != "INV1") {
            cout << "Формат файла данных неизвестен. Начните с пустого учета.\n";
            return;
        }

        size_t count{};
        if (!(file >> nextItem >> nextRoom >> count)) {
            cout << "Файл данных поврежден.\n";
            return;
        }

        for (size_t i = 0; i < count && file; ++i) {
            Room room;
            file >> room.id >> quoted(room.name);
            rooms.push_back(room);
        }

        if (!(file >> count)) {
            cout << "Файл данных поврежден.\n";
            return;
        }

        for (size_t i = 0; i < count && file; ++i) {
            Equipment item;
            file >> item.id >> quoted(item.number) >> quoted(item.name)
                 >> quoted(item.model) >> quoted(item.status) >> item.roomId;
            items.push_back(item);
        }

        cout << "Данные загружены: оборудования — " << items.size()
             << ", аудиторий — " << rooms.size() << ".\n";
    }

    void printEquipment(const Equipment& item) const {
        cout << "ID: " << item.id
             << " | Инв. номер: " << item.number
             << " | Название: " << item.name
             << " | Модель: " << item.model
             << " | Статус: " << item.status
             << " | Аудитория: " << roomName(item.roomId) << '\n';
    }

    void addEquipment() {
        Equipment item;
        item.number = readText("Инвентарный номер: ");
        if (item.number.empty()) {
            cout << "Инвентарный номер обязателен.\n";
            return;
        }
        for (const Equipment& existing : items) {
            if (existing.number == item.number) {
                cout << "Такой инвентарный номер уже существует.\n";
                return;
            }
        }

        item.name = readText("Название оборудования: ");
        if (item.name.empty()) {
            cout << "Название обязательно.\n";
            return;
        }
        item.model = readText("Модель: ");
        item.id = nextItem++;
        items.push_back(item);
        save();
        cout << "Оборудование добавлено. Его ID: " << item.id << "\n";
    }

    void listEquipment() const {
        if (items.empty()) {
            cout << "Инвентарь пока пуст.\n";
            return;
        }
        for (const Equipment& item : items) printEquipment(item);
    }

    void searchEquipment() const {
        string query = readText("Введите инвентарный номер, название или модель: ");
        bool found = false;
        for (const Equipment& item : items) {
            if (item.number.find(query) != string::npos ||
                item.name.find(query) != string::npos ||
                item.model.find(query) != string::npos) {
                printEquipment(item);
                found = true;
            }
        }
        if (!found) cout << "Оборудование не найдено.\n";
    }

    void changeStatus() {
        int id;
        if (!readInt("ID оборудования: ", id)) return;
        int index = itemIndex(id);
        if (index < 0) {
            cout << "Оборудование с таким ID не найдено.\n";
            return;
        }
        if (items[index].status == "Списано") {
            cout << "Списанное оборудование нельзя изменить.\n";
            return;
        }

        cout << "1. В работе\n2. Ремонт\n";
        int choice;
        if (!readInt("Выберите новый статус: ", choice)) return;
        if (choice != 1 && choice != 2) {
            cout << "Неверный пункт.\n";
            return;
        }
        items[index].status = (choice == 1) ? "В работе" : "Ремонт";
        save();
        cout << "Статус изменен на: " << items[index].status << ".\n";
    }

    void assignRoom() {
        int id;
        if (!readInt("ID оборудования: ", id)) return;
        int index = itemIndex(id);
        if (index < 0) {
            cout << "Оборудование не найдено.\n";
            return;
        }
        if (items[index].status == "Списано") {
            cout << "Нельзя закрепить списанное оборудование.\n";
            return;
        }
        if (rooms.empty()) {
            cout << "Справочник аудиторий пуст. Сначала добавьте аудиторию в пункте 9.\n";
            return;
        }

        cout << "Аудитории:\n";
        for (const Room& room : rooms)
            cout << "  " << room.id << ". " << room.name << '\n';

        int roomId;
        if (!readInt("Введите ID аудитории: ", roomId)) return;
        if (roomIndex(roomId) < 0) {
            cout << "Аудитория не найдена.\n";
            return;
        }
        items[index].roomId = roomId;
        save();
        cout << "Оборудование закреплено за аудиторией " << roomName(roomId) << ".\n";
    }

    void releaseRoom() {
        int id;
        if (!readInt("ID оборудования: ", id)) return;
        int index = itemIndex(id);
        if (index < 0) {
            cout << "Оборудование не найдено.\n";
            return;
        }
        if (items[index].roomId == 0) {
            cout << "Оборудование уже не закреплено за аудиторией.\n";
            return;
        }
        items[index].roomId = 0;
        save();
        cout << "Оборудование освобождено от аудитории.\n";
    }

    void writeOffEquipment() {
        int id;
        if (!readInt("ID оборудования для списания: ", id)) return;
        int index = itemIndex(id);
        if (index < 0) {
            cout << "Оборудование не найдено.\n";
            return;
        }
        if (items[index].status == "Списано") {
            cout << "Это оборудование уже списано.\n";
            return;
        }
        items[index].status = "Списано";
        items[index].roomId = 0;
        save();
        cout << "Оборудование списано и отвязано от аудитории.\n";
    }

    void reports() const {
        int working = 0;
        int repair = 0;
        int writtenOff = 0;
        int unassigned = 0;

        for (const Equipment& item : items) {
            if (item.status == "В работе") ++working;
            else if (item.status == "Ремонт") ++repair;
            else if (item.status == "Списано") ++writtenOff;
            if (item.roomId == 0 && item.status != "Списано") ++unassigned;
        }

        cout << "\n=== Отчет по инвентарю ===\n"
             << "Всего единиц: " << items.size() << '\n'
             << "В работе: " << working << '\n'
             << "В ремонте: " << repair << '\n'
             << "Списано: " << writtenOff << '\n'
             << "Не закреплено за аудиторией: " << unassigned << "\n\n";

        cout << "Оснащение аудиторий:\n";
        if (rooms.empty()) cout << "Справочник аудиторий пуст.\n";
        for (const Room& room : rooms) {
            cout << "\n" << room.name << ":\n";
            int count = 0;
            for (const Equipment& item : items) {
                if (item.roomId == room.id) {
                    cout << "  " << item.number << " | " << item.name
                         << " | " << item.model << " | " << item.status << '\n';
                    ++count;
                }
            }
            if (count == 0) cout << "  Оборудования нет.\n";
        }
    }

    void roomDirectory() {
        bool inDirectory = true;
        while (inDirectory) {
            cout << "\n--- Справочник аудиторий ---\n"
                 << "1. Показать аудитории\n"
                 << "2. Добавить аудиторию\n"
                 << "3. Переименовать аудиторию\n"
                 << "0. Назад\n";
            int choice;
            if (!readInt("Выберите пункт: ", choice)) return;

            switch (choice) {
                case 1:
                    if (rooms.empty()) cout << "Аудиторий пока нет.\n";
                    for (const Room& room : rooms)
                        cout << room.id << ". " << room.name << '\n';
                    break;
                case 2: {
                    Room room;
                    room.name = readText("Название аудитории: ");
                    if (room.name.empty()) {
                        cout << "Название обязательно.\n";
                        break;
                    }
                    bool duplicate = false;
                    for (const Room& existing : rooms)
                        if (existing.name == room.name) duplicate = true;
                    if (duplicate) {
                        cout << "Такая аудитория уже есть.\n";
                        break;
                    }
                    room.id = nextRoom++;
                    rooms.push_back(room);
                    save();
                    cout << "Аудитория добавлена. ID: " << room.id << ".\n";
                    break;
                }
                case 3: {
                    int id;
                    if (!readInt("ID аудитории: ", id)) return;
                    int index = roomIndex(id);
                    if (index < 0) {
                        cout << "Аудитория не найдена.\n";
                        break;
                    }
                    string newName = readText("Новое название: ");
                    if (newName.empty()) {
                        cout << "Название обязательно.\n";
                        break;
                    }
                    bool duplicate = false;
                    for (int i = 0; i < static_cast<int>(rooms.size()); ++i)
                        if (i != index && rooms[i].name == newName) duplicate = true;
                    if (duplicate) {
                        cout << "Аудитория с таким названием уже существует.\n";
                        break;
                    }
                    rooms[index].name = newName;
                    save();
                    cout << "Название аудитории изменено.\n";
                    break;
                }
                case 0:
                    inDirectory = false;
                    break;
                default:
                    cout << "Такого пункта нет.\n";
            }
        }
    }

public:
    void run(const string& role) {
        load();
        bool running = true;

        while (running) {
            cout << "\n========================================\n"
                 << "       УЧЕТ ИНВЕНТАРЯ | " << role << "\n"
                 << "========================================\n"
                 << "1. Добавить оборудование\n"
                 << "2. Просмотреть весь инвентарь\n"
                 << "3. Поиск оборудования\n"
                 << "4. Изменить статус оборудования\n"
                 << "5. Закрепить оборудование за аудиторией\n"
                 << "6. Освободить оборудование от аудитории\n"
                 << "7. Списать оборудование\n"
                 << "8. Отчеты\n"
                 << "9. Справочник аудиторий\n"
                 << "0. Выход\n"
                 << "========================================\n";

            int command;
            if (!readInt("Введите номер пункта: ", command)) break;

            switch (command) {
                case 1: addEquipment(); break;
                case 2: listEquipment(); break;
                case 3: searchEquipment(); break;
                case 4: changeStatus(); break;
                case 5: assignRoom(); break;
                case 6: releaseRoom(); break;
                case 7: writeOffEquipment(); break;
                case 8: reports(); break;
                case 9: roomDirectory(); break;
                case 0:
                    save();
                    running = false;
                    cout << "Данные сохранены. До свидания!\n";
                    break;
                default:
                    cout << "Такого пункта нет. Введите число от 0 до 9.\n";
            }
        }
    }
};

bool authenticate(string& role) {
    for (int attempt = 1; attempt <= 3; ++attempt) {
        string username;
        string password;

        cout << "Логин: ";
        if (!(cin >> username)) return false;
        cout << "Пароль: ";
        if (!(cin >> password)) return false;

        if (username == "admin" && password == "admin123") {
            role = "администратор";
            return true;
        }
        if (username == "operator" && password == "operator123") {
            role = "оператор";
            return true;
        }

        cout << "Неверный логин или пароль. Попытка "
             << attempt << " из 3.\n";
    }
    return false;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    cout << "Здравствуйте! Добро пожаловать в систему учета инвентаря.\n";
    string role;
    if (!authenticate(role)) {
        cout << "Вход не выполнен.\n";
        return 1;
    }

    Inventory app;
    app.run(role);
    return 0;
}
