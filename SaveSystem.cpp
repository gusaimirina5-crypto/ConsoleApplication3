#define _CRT_SECURE_NO_WARNINGS
#include "SaveSystem.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <ctime>
#include <cstdio>

using namespace std;

const string SAVES_FILE = "saves.txt";
const int MAX_SAVE_SLOTS = 3;
const int ERR_BAD_INPUT = -1;
const int ERR_EOF = -2;

// Внешние функции конвертации строк из main.cpp
extern wstring utf8ToWide(const string& str);
extern string wideToUtf8(const wstring& wstr);

SaveSlotInfo::SaveSlotInfo()
    : slotNumber(1), isUsed(false), timestamp(L"-"), totalDays(1),
    diffLevel(L"Средний"), duration(6), player(L"Алексей", 130) {
}

// Получение текущей даты и времени в формате ДД.ММ.ГГГГ ЧЧ:ММ:СС
wstring getCurrentDateTime() {
    time_t now = time(nullptr);
    tm* ltm = localtime(&now);
    wstring buf(64, L'\0');
    int len = swprintf(&buf.at(0), buf.size(), L"%02d.%02d.%04d %02d:%02d:%02d",
        ltm->tm_mday, ltm->tm_mon + 1, 1900 + ltm->tm_year,
        ltm->tm_hour, ltm->tm_min, ltm->tm_sec);
    if (len > 0) buf.resize(len);
    return buf;
}

// Вспомогательная функция разбиения строки по разделителю '|'
vector<wstring> splitLine(const wstring& line, wchar_t delimiter) {
    vector<wstring> tokens;
    wstringstream ss(line);
    wstring item;
    while (getline(ss, item, delimiter)) {
        tokens.push_back(item);
    }
    return tokens;
}

// Запись всех 3 слотов в единый файл saves.txt
void writeAllSaveSlots(const vector<SaveSlotInfo>& slots) {
    ofstream fout(SAVES_FILE, ios::binary);
    if (!fout.is_open()) return;

    for (int i = 0; i < MAX_SAVE_SLOTS; i++) {
        const SaveSlotInfo& s = slots.at(i);
        if (!s.isUsed) {
            fout << (i + 1) << "|0|-|1|" << wideToUtf8(L"Средний") << "|6|-|25|100|0|0|100|0\n";
        }
        else {
            fout << (i + 1) << "|1|"
                << wideToUtf8(s.timestamp) << "|"
                << s.totalDays << "|"
                << wideToUtf8(s.diffLevel) << "|"
                << s.duration << "|"
                << wideToUtf8(s.player.getName()) << "|"
                << s.player.getSkill() << "|"
                << s.player.getStamina() << "|"
                << s.player.getMoney() << "|"
                << s.player.getWins() << "|"
                << s.player.getRating() << "|"
                << s.stable.size();

            for (size_t h = 0; h < s.stable.size(); h++) {
                const Horse& horse = s.stable.at(h);
                fout << "|" << wideToUtf8(horse.getName())
                    << "|" << horse.getSpeed()
                    << "|" << horse.getEndurance()
                    << "|" << horse.getMaxStat()
                    << "|" << horse.getStamina()
                    << "|" << horse.getBonusType()
                    << "|" << horse.getBonusValue();
            }
            fout << "\n";
        }
    }
}

vector<SaveSlotInfo> readAllSaveSlots() {
    vector<SaveSlotInfo> slots(MAX_SAVE_SLOTS);
    for (int i = 0; i < MAX_SAVE_SLOTS; i++) {
        slots.at(i).slotNumber = i + 1;
        slots.at(i).isUsed = false;
    }

    ifstream fin(SAVES_FILE, ios::binary);
    if (!fin.is_open()) {
        // Если файла сохранений ещё нет — создаём пустой файл с 3 слотами
        writeAllSaveSlots(slots);
        return slots;
    }

    string rawLine;
    while (getline(fin, rawLine)) {
        if (rawLine.size() >= 3 && (unsigned char)rawLine.at(0) == 0xEF &&
            (unsigned char)rawLine.at(1) == 0xBB && (unsigned char)rawLine.at(2) == 0xBF) {
            rawLine.erase(0, 3);
        }
        if (!rawLine.empty() && rawLine.back() == '\r') rawLine.pop_back();
        if (rawLine.empty()) continue;

        wstring wline = utf8ToWide(rawLine);
        vector<wstring> parts = splitLine(wline, L'|');
        if (parts.size() < 13) continue;

        try {
            int slotNum = stoi(parts.at(0));
            if (slotNum < 1 || slotNum > MAX_SAVE_SLOTS) continue;

            SaveSlotInfo& info = slots.at(slotNum - 1);
            info.slotNumber = slotNum;
            info.isUsed = (stoi(parts.at(1)) == 1);

            if (!info.isUsed) continue;

            info.timestamp = parts.at(2);
            info.totalDays = stoi(parts.at(3));
            info.diffLevel = parts.at(4);
            info.duration = stoi(parts.at(5));

            wstring jName = parts.at(6);
            int jSkill = stoi(parts.at(7));
            int jStam = stoi(parts.at(8));
            int jMoney = stoi(parts.at(9));
            int jWins = stoi(parts.at(10));
            int jRating = stoi(parts.at(11));

            info.player = Jockey(jName, jMoney);
            info.player.setLoadedState(jSkill, jStam, jWins, jRating);

            int horseCount = stoi(parts.at(12));
            info.stable.clear();

            size_t idx = 13;
            for (int h = 0; h < horseCount && (idx + 6) < parts.size(); h++) {
                wstring hName = parts.at(idx);
                int hSpd = stoi(parts.at(idx + 1));
                int hEnd = stoi(parts.at(idx + 2));
                int hMax = stoi(parts.at(idx + 3));
                int hStam = stoi(parts.at(idx + 4));
                int hBType = stoi(parts.at(idx + 5));
                int hBVal = stoi(parts.at(idx + 6));
                idx += 7;

                Horse loadedHorse(hName, hSpd, hEnd, hMax, hBType, hBVal);
                loadedHorse.setStamina(hStam);
                info.stable.push_back(loadedHorse);
            }
        }
        catch (...) {
            // Пропускаем повреждённую строку слота
        }
    }
    return slots;
}

bool saveGameToSlot(int slotIndex, const Jockey& player, const vector<Horse>& stable, int totalDays) {
    if (slotIndex < 1 || slotIndex > MAX_SAVE_SLOTS) return false;

    vector<SaveSlotInfo> slots = readAllSaveSlots();
    SaveSlotInfo& target = slots.at(slotIndex - 1);
    target.slotNumber = slotIndex;
    target.isUsed = true;
    target.timestamp = getCurrentDateTime();
    target.totalDays = totalDays;
    target.diffLevel = difficultyLevel;
    target.duration = gameDuration;
    target.player = player;
    target.stable = stable;

    writeAllSaveSlots(slots);
    return true;
}

bool loadGameFromSlot(int slotIndex, Jockey& outPlayer, vector<Horse>& outStable, int& outTotalDays) {
    if (slotIndex < 1 || slotIndex > MAX_SAVE_SLOTS) return false;

    vector<SaveSlotInfo> slots = readAllSaveSlots();
    const SaveSlotInfo& target = slots.at(slotIndex - 1);
    if (!target.isUsed || target.stable.empty()) return false;

    outPlayer = target.player;
    outStable = target.stable;
    outTotalDays = target.totalDays;
    difficultyLevel = target.diffLevel;
    gameDuration = target.duration;
    return true;
}

void openSaveMenu(const Jockey& player, const vector<Horse>& stable, int totalDays) {
    bool inSaveMenu = true;
    while (inSaveMenu) {
        clearScreen();
        vector<SaveSlotInfo> slots = readAllSaveSlots();

        wcout << L"=== СОХРАНЕНИЕ ИГРЫ ===\n\n";
        for (int i = 0; i < MAX_SAVE_SLOTS; i++) {
            const SaveSlotInfo& s = slots.at(i);
            wcout << (i + 1) << L". Слот " << (i + 1) << L": ";
            if (!s.isUsed) {
                wcout << L"[Пусто]\n";
            }
            else {
                wcout << s.player.getName()
                    << L" | День: " << s.totalDays
                    << L" | Казна: " << s.player.getMoney() << L" мон."
                    << L" | Лошадей: " << s.stable.size()
                    << L" | Сложность: " << s.diffLevel
                    << L"\n   Дата и время сохранения: " << s.timestamp << L"\n";
            }
        }
        wcout << L"\n0. Отмена (вернуться в конюшню)\n";
        wcout << L"Выберите слот для записи (1-3) > ";

        int choice = getInt(0, MAX_SAVE_SLOTS);
        if (choice == ERR_EOF || choice == 0) {
            inSaveMenu = false;
        }
        else if (choice == ERR_BAD_INPUT) {
            pauseScreen(L"Некорректный ввод. Введите число от 0 до 3.");
        }
        else {
            if (saveGameToSlot(choice, player, stable, totalDays)) {
                pauseScreen(L"\nИгра успешно сохранена в Слот " + to_wstring(choice) + L"!");
            }
            else {
                pauseScreen(L"\nОшибка при сохранении игры.");
            }
            inSaveMenu = false;
        }
    }
}
