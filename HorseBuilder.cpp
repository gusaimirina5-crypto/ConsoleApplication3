#include "HorseBuilder.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <set>

using namespace std;

const string CUSTOM_HORSES_FILE = "custom_horses.txt";
const int ERR_BAD_INPUT = -1;
const int ERR_EOF = -2;

extern wstring utf8ToWide(const string& str);
extern string wideToUtf8(const wstring& wstr);

vector<wstring> splitHorseLine(const wstring& line, wchar_t delimiter) {
    vector<wstring> tokens;
    wstringstream ss(line);
    wstring item;
    while (getline(ss, item, delimiter)) {
        tokens.push_back(item);
    }
    return tokens;
}

vector<Horse> loadCustomHorses() {
    vector<Horse> result;
    ifstream fin(CUSTOM_HORSES_FILE, ios::binary);
    if (!fin.is_open()) return result;

    string rawLine;
    while (getline(fin, rawLine)) {
        if (rawLine.size() >= 3 && (unsigned char)rawLine.at(0) == 0xEF &&
            (unsigned char)rawLine.at(1) == 0xBB && (unsigned char)rawLine.at(2) == 0xBF) {
            rawLine.erase(0, 3);
        }
        if (!rawLine.empty() && rawLine.back() == '\r') rawLine.pop_back();
        if (rawLine.empty()) continue;

        wstring wline = utf8ToWide(rawLine);
        vector<wstring> parts = splitHorseLine(wline, L'|');
        if (parts.size() < 6) continue;

        try {
            wstring name = parts.at(0);
            int spd = stoi(parts.at(1));
            int endur = stoi(parts.at(2));
            int cap = stoi(parts.at(3));
            int bType = stoi(parts.at(4));
            int bVal = stoi(parts.at(5));
            result.push_back(Horse(name, spd, endur, cap, bType, bVal));
        }
        catch (...) {
            // Пропускаем некорректную запись
        }
    }
    return result;
}

void saveCustomHorses(const vector<Horse>& customList) {
    ofstream fout(CUSTOM_HORSES_FILE, ios::binary);
    if (!fout.is_open()) return;

    for (size_t i = 0; i < customList.size(); i++) {
        const Horse& h = customList.at(i);
        fout << wideToUtf8(h.getName()) << "|"
            << h.getSpeed() << "|"
            << h.getEndurance() << "|"
            << h.getMaxStat() << "|"
            << h.getBonusType() << "|"
            << h.getBonusValue() << "\n";
    }
}

void createNewCustomHorse(vector<Horse>& customList) {
    clearScreen();
    wcout << L"=== КОНСТРУКТОР СКАКУНОВ: СОЗДАНИЕ НОВОЙ ЛОШАДИ ===\n";
    wcout << L"Созданный скакун будет сохранён и доступен для покупки на Конном рынке.\n\n";

    wcout << L"1. Введите кличку скакуна (или Enter для 'Молния'):\n> ";
    wstring name;
    getline(wcin, name);

    if (name.empty()) name = L"Молния";
    for (size_t i = 0; i < name.size(); i++) {
        if (name.at(i) == L'|') name.at(i) = L'-';
    }

    set<wstring> existingNames = { L"Буран", L"Грация", L"Ветер", L"Бастион", L"Альтаир" };
    for (size_t i = 0; i < customList.size(); i++) {
        existingNames.insert(customList.at(i).getName());
    }
    if (existingNames.find(name) != existingNames.end()) {
        pauseScreen(L"Скакун с кличкой «" + name + L"» уже существует! Придумайте уникальную кличку.");
        return;
    }

    const int TOTAL_POINTS = 100;
    int speed = 45;
    bool speedOk = false;
    while (!speedOk) {
        clearScreen();
        wcout << L"=== КОНСТРУКТОР СКАКУНОВ: «" << name << L"» ===\n";
        wcout << L"Бюджет очков характеристик: " << TOTAL_POINTS << L" очк. (распределяется между Скоростью и Выносливостью)\n\n";
        wcout << L"2. Введите начальную СКОРОСТЬ скакуна (от 35 до 65):\n> ";

        int val = getInt(35, 65);
        if (val == ERR_EOF) return;
        if (val == ERR_BAD_INPUT) {
            pauseScreen(L"Некорректный ввод. Введите число от 35 до 65.");
        }
        else {
            speed = val;
            speedOk = true;
        }
    }

    int endurance = TOTAL_POINTS - speed;

    int maxStat = 80;
    bool capOk = false;
    while (!capOk) {
        clearScreen();
        wcout << L"=== КОНСТРУКТОР СКАКУНОВ: «" << name << L"» ===\n";
        wcout << L"Скорость: " << speed << L" | Выносливость: " << endurance << L"\n\n";
        wcout << L"3. Выберите генетический потенциал развития (потолок прокачки на манеже):\n";
        wcout << L"   1. Стандартный потенциал (потолок 75, высокий стартовый бонус +16)\n";
        wcout << L"   2. Спортивный потенциал (потолок 85, средний бонус +13)\n";
        wcout << L"   3. Чемпионский потенциал (потолок 95, базовый бонус +10)\n> ";

        int capChoice = getInt(1, 3);
        if (capChoice == ERR_EOF) return;
        if (capChoice == ERR_BAD_INPUT) {
            pauseScreen(L"Некорректный ввод. Введите число от 1 до 3.");
        }
        else {
            if (capChoice == 1) maxStat = 75;
            if (capChoice == 2) maxStat = 85;
            if (capChoice == 3) maxStat = 95;
            capOk = true;
        }
    }

    int bonusType = 1;
    int bonusValue = (maxStat == 75) ? 16 : (maxStat == 85) ? 13 : 10;
    bool bonusOk = false;
    while (!bonusOk) {
        clearScreen();
        wcout << L"=== КОНСТРУКТОР СКАКУНОВ: «" << name << L"» ===\n";
        wcout << L"Скорость: " << speed << L"/" << maxStat
            << L" | Выносливость: " << endurance << L"/" << maxStat << L"\n\n";
        wcout << L"4. Выберите врождённую способность скакуна:\n";
        wcout << L"   1. Молниеносный рывок (постоянный бонус +" << bonusValue << L" к скорости)\n";
        wcout << L"   2. Железное дыхание (бонус +" << bonusValue << L" и прибавка от выносливости)\n";
        wcout << L"   3. Второе дыхание (бонус +" << (bonusValue + 3) << L" при стамине >= 60%)\n> ";

        int bChoice = getInt(1, 3);
        if (bChoice == ERR_EOF) return;
        if (bChoice == ERR_BAD_INPUT) {
            pauseScreen(L"Некорректный ввод. Введите число от 1 до 3.");
        }
        else {
            bonusType = bChoice;
            if (bonusType == 3) bonusValue += 3;
            bonusOk = true;
        }
    }

    Horse created(name, speed, endurance, maxStat, bonusType, bonusValue);
    customList.push_back(created);
    saveCustomHorses(customList);

    clearScreen();
    wcout << L"=== СКАКУН УСПЕШНО СОЗДАН И СОХРАНЁН! ===\n\n";
    created.printInfo();
    pauseScreen(L"\nТеперь при начале новой игры вы сможете взять этого скакуна в свою конюшню!");
}

void openHorseBuilderMenu() {
    bool inBuilder = true;
    while (inBuilder) {
        clearScreen();
        vector<Horse> customList = loadCustomHorses();

        wcout << L"=== КОНСТРУКТОР СКАКУНОВ ===\n";
        wcout << L"Создано пользовательских скакунов: " << customList.size() << L"\n\n";

        if (customList.empty()) {
            wcout << L"  Список пока пуст. Создайте своего первого уникального скакуна!\n\n";
        }
        else {
            for (size_t i = 0; i < customList.size(); i++) {
                wcout << L"  " << (i + 1) << L". ";
                customList.at(i).printInfo();
            }
            wcout << L"\n";
        }

        wcout << L"Действия:\n";
        wcout << L"1. Создать нового скакуна\n";
        wcout << L"2. Удалить созданного скакуна из списка\n";
        wcout << L"0. Назад в главное меню\n> ";

        int choice = getInt(0, 2);
        if (choice == ERR_EOF || choice == 0) {
            inBuilder = false;
        }
        else if (choice == ERR_BAD_INPUT) {
            pauseScreen(L"Некорректный ввод. Введите число от 0 до 2.");
        }
        else if (choice == 1) {
            createNewCustomHorse(customList);
        }
        else if (choice == 2) {
            if (customList.empty()) {
                pauseScreen(L"Список пуст — удалять некого.");
            }
            else {
                wcout << L"\nВведите номер скакуна для удаления (1-" << customList.size() << L", 0 - отмена) > ";
                int delIdx = getInt(0, (int)customList.size());
                if (delIdx > 0) {
                    wstring removedName = customList.at(delIdx - 1).getName();
                    customList.erase(customList.begin() + (delIdx - 1));
                    saveCustomHorses(customList);
                    pauseScreen(L"Скакун «" + removedName + L"» удалён из конструктора.");
                }
            }
        }
    }
}
