#include "HorseBuilder.h"
#pragma execution_character_set("utf-8")
#define NOMINMAX
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <set>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include "GameLogic.h"
#include "SaveSystem.h"

using namespace std;

const int MENU_PLAY = 1;
const int MENU_LOAD_GAME = 2;
const int MENU_SETTINGS = 3;
const int MENU_ABOUT = 4;
const int MENU_BUILDER = 5;
const int MENU_EXIT = 6;

const int SET_BACK = 0;
const int SET_DIFFICULTY = 1;
const int SET_DURATION = 2;
const int SET_RESET = 3;

const string SETTINGS_FILE = "settings.txt";
const string DEFAULTS_FILE = "defaults.txt";
const string DIFFICULTIES_FILE = "difficulties.txt";

const int ERR_BAD_INPUT = -1;
const int ERR_EOF = -2;

wstring difficultyLevel = L"Средний";
int gameDuration = 6;
set<wstring> availableDifficulties;

void initAndLoad();
bool readFromFile(const string& filename);
void saveSettings();
void LOAD_GAME();
bool SETTINGS();
void ABOUT();
void EXIT();

wstring utf8ToWide(const string& str) {
    if (str.empty()) return L"";
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), nullptr, 0);
    wstring res(sizeNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &res.at(0), sizeNeeded);
    return res;
}

string wideToUtf8(const wstring& wstr) {
    if (wstr.empty()) return "";
    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
    string res(sizeNeeded, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &res.at(0), sizeNeeded, nullptr, nullptr);
    return res;
}

vector<wstring> loadArtFromFile(const string& filename, int fallbackWidth, int fallbackHeight) {
    vector<wstring> art;
    ifstream fin(filename, ios::binary);
    if (fin.is_open()) {
        string line;
        bool firstLine = true;
        while (getline(fin, line)) {
            if (firstLine && line.size() >= 3 && (unsigned char)line.at(0) == 0xEF && (unsigned char)line.at(1) == 0xBB && (unsigned char)line.at(2) == 0xBF) {
                line.erase(0, 3);
            }
            firstLine = false;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            art.push_back(utf8ToWide(line));
        }
    }
    if (art.empty()) {
        art.assign(fallbackHeight, wstring(fallbackWidth, L' '));
    }
    return art;
}

// =======================================================
int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stdin), _O_U16TEXT);

    srand((unsigned int)time(nullptr));
    initAndLoad();

    vector<wstring> menuArt = loadArtFromFile("menu_art.txt", 84, 42);
    int artWidth = (int)menuArt.at(0).size();
    int totalRows = max((int)menuArt.size(), 36);

    wstring decorDivider = L"  ~*" + wstring(38, L'\u2500') + L"*~";

    bool running = true;
    while (running) {
        clearScreen();
        wcout << L"\n";

        vector<wstring> rightMenu(totalRows, L"");
        rightMenu.at(5) = L"        _   _  ___  ____  ____  _____   ";
        rightMenu.at(6) = L"       | | | |/ _ \\|  _ \\/ ___|| ____|  ";
        rightMenu.at(7) = L"       | |_| | | | | |_) \\___ \\|  _|    ";
        rightMenu.at(8) = L"       |  _  | |_| |  _ < ___) | |___   ";
        rightMenu.at(9) = L"       |_| |_|\\___/|_| \\_\\____/|_____|  ";
        rightMenu.at(11) = L"                     a  n  d            ";
        rightMenu.at(13) = L"             ____  ___ ____  _____      ";
        rightMenu.at(14) = L"            |  _ \\|_ _|  _ \\| ____|     ";
        rightMenu.at(15) = L"            | |_) || || | | |  _|       ";
        rightMenu.at(16) = L"            |  _ < | || |_| | |___      ";
        rightMenu.at(17) = L"            |_| \\_\\___|____/|_____|     ";
        rightMenu.at(20) = decorDivider;
        rightMenu.at(23) = L"                " + to_wstring(MENU_PLAY) + L". начать игру";
        rightMenu.at(25) = L"                " + to_wstring(MENU_LOAD_GAME) + L". загрузить игру";
        rightMenu.at(27) = L"                " + to_wstring(MENU_SETTINGS) + L". настройки";
        rightMenu.at(29) = L"                " + to_wstring(MENU_ABOUT) + L". о программе";
        rightMenu.at(31) = L"                " + to_wstring(MENU_BUILDER) + L". конструктор скакунов";
        rightMenu.at(33) = L"                " + to_wstring(MENU_EXIT) + L". выход";

        for (int i = 0; i < totalRows; i++) {
            wstring leftCol = (i < (int)menuArt.size()) ? menuArt.at(i) : wstring(artWidth, L' ');
            wcout << L"  " << leftCol << L"      " << rightMenu.at(i) << L"\n";
        }

        wcout << L"\n" << wstring(60, L' ') << L"ваш выбор > ";

        int choice = getInt(MENU_PLAY, MENU_EXIT);
        if (choice == ERR_EOF) {
            running = false;
            continue;
        }
        if (choice == ERR_BAD_INPUT) {
            pauseScreen(L"\nНекорректный ввод. Введите число от " + to_wstring(MENU_PLAY) + L" до " + to_wstring(MENU_EXIT) + L".");
            continue;
        }

        switch (choice) {
        case MENU_PLAY:      PLAY(); break;
        case MENU_LOAD_GAME: LOAD_GAME(); break;
        case MENU_SETTINGS:  running = SETTINGS(); break;
        case MENU_ABOUT:     ABOUT(); break;
        case MENU_BUILDER:   openHorseBuilderMenu(); break;
        case MENU_EXIT:      EXIT(); running = false; break;
        }
    }

    return 0;
}

// =======================================================
// ---------- Вспомогательные функции и настройки ----------

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen(const wstring& message) {
    if (!message.empty()) {
        wcout << message << L"\n";
    }
    wcout << L"\nНажмите Enter, чтобы продолжить...";
    wstring temp;
    getline(wcin, temp);
}

int getInt(int lo, int hi) {
    wstring line;
    if (!getline(wcin, line)) {
        if (wcin.eof()) return ERR_EOF;
        wcin.clear();
        return ERR_BAD_INPUT;
    }

    wstringstream ss(line);
    int number;
    wchar_t extra;

    if (ss >> number && !(ss >> extra)) {
        if (number >= lo && number <= hi) {
            return number;
        }
    }
    return ERR_BAD_INPUT;
}

void saveSettings() {
    ofstream fout(SETTINGS_FILE, ios::binary);
    if (fout.is_open()) {
        fout << wideToUtf8(difficultyLevel) << "\n" << gameDuration << "\n";
    }
}

bool readFromFile(const string& filename) {
    ifstream fin(filename, ios::binary);
    if (!fin.is_open()) return false;

    string diff;
    int dur;
    if (getline(fin, diff) && !diff.empty() && (fin >> dur) && dur > 0) {
        if (diff.size() >= 3 && (unsigned char)diff.at(0) == 0xEF && (unsigned char)diff.at(1) == 0xBB && (unsigned char)diff.at(2) == 0xBF) {
            diff.erase(0, 3);
        }
        if (!diff.empty() && diff.back() == '\r') diff.pop_back();
        difficultyLevel = utf8ToWide(diff);
        gameDuration = dur;
        return true;
    }
    return false;
}

void initAndLoad() {
    ifstream diffCheck(DIFFICULTIES_FILE);
    if (!diffCheck.is_open()) {
        ofstream diffOut(DIFFICULTIES_FILE, ios::binary);
        diffOut << wideToUtf8(L"Легкий\nСредний\nСложный\n");
    }
    diffCheck.close();

    availableDifficulties.clear();
    ifstream diffIn(DIFFICULTIES_FILE, ios::binary);
    string line;
    bool first = true;
    while (getline(diffIn, line)) {
        if (first && line.size() >= 3 && (unsigned char)line.at(0) == 0xEF && (unsigned char)line.at(1) == 0xBB && (unsigned char)line.at(2) == 0xBF) {
            line.erase(0, 3);
        }
        first = false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) {
            availableDifficulties.insert(utf8ToWide(line));
        }
    }

    ifstream defCheck(DEFAULTS_FILE);
    if (!defCheck.is_open()) {
        ofstream defOut(DEFAULTS_FILE, ios::binary);
        defOut << wideToUtf8(L"Средний\n6\n");
    }
    defCheck.close();

    if (!readFromFile(SETTINGS_FILE)) {
        readFromFile(DEFAULTS_FILE);
        saveSettings();
    }
}

void LOAD_GAME() {
    bool inLoadMenu = true;
    while (inLoadMenu) {
        clearScreen();
        vector<SaveSlotInfo> slots = readAllSaveSlots();

        wcout << L"=== ЗАГРУЗКА ИГРЫ ===\n\n";
        for (int i = 0; i < 3; i++) {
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
        wcout << L"\n0. Назад в главное меню\n";
        wcout << L"Выберите слот для загрузки (1-3) > ";

        int choice = getInt(0, 3);
        if (choice == ERR_EOF || choice == 0) {
            inLoadMenu = false;
        }
        else if (choice == ERR_BAD_INPUT) {
            pauseScreen(L"Некорректный ввод. Введите число от 0 до 3.");
        }
        else {
            Jockey loadedPlayer(L"Алексей", 130);
            vector<Horse> loadedStable;
            int loadedDays = 1;

            if (loadGameFromSlot(choice, loadedPlayer, loadedStable, loadedDays)) {
                pauseScreen(L"\nСохранение из Слота " + to_wstring(choice) + L" успешно загружено! Возвращаемся в конюшню...");
                runGameSession(loadedPlayer, loadedStable, loadedDays);
                inLoadMenu = false;
            }
            else {
                pauseScreen(L"\nЭтот слот пуст! Выберите заполненный слот или начните новую игру.");
            }
        }
    }
}

void ABOUT() {
    clearScreen();
    pauseScreen(L"Версия 4.0. Гусаим Ирина");
}

void EXIT() {
    clearScreen();
    wcout << L"До свидания!\n";
}

bool SETTINGS() {
    bool inSettings = true;
    while (inSettings) {
        clearScreen();
        wcout << L"Настройки\n";
        wcout << SET_DIFFICULTY << L". Уровень сложности (сейчас: " << difficultyLevel << L")\n";
        wcout << SET_DURATION << L". Продолжительность игры (сейчас: " << gameDuration << L" дн.)\n";
        wcout << SET_RESET << L". Сброс настроек\n";
        wcout << SET_BACK << L". Назад в главное меню\n";
        wcout << L"> ";

        int choice = getInt(SET_BACK, SET_RESET);
        if (choice == ERR_EOF) return false;
        if (choice == ERR_BAD_INPUT) {
            pauseScreen(L"Некорректный ввод. Введите число от " + to_wstring(SET_BACK) + L" до " + to_wstring(SET_RESET) + L".");
            continue;
        }

        if (choice == SET_BACK) {
            inSettings = false;
        }
        else if (choice == SET_DIFFICULTY) {
            bool choosingDiff = true;
            while (choosingDiff) {
                clearScreen();
                wcout << L"Выберите уровень сложности:\n";
                int index = 1;
                for (const wstring& diff : availableDifficulties) {
                    wcout << index << L". " << diff << L"\n";
                    index++;
                }
                wcout << SET_BACK << L". Отмена\n> ";

                int diffChoice = getInt(SET_BACK, (int)availableDifficulties.size());
                if (diffChoice == ERR_EOF) return false;
                if (diffChoice == ERR_BAD_INPUT) {
                    pauseScreen(L"Некорректный ввод. Введите число из списка.");
                    continue;
                }

                if (diffChoice == SET_BACK) {
                    choosingDiff = false;
                }
                else {
                    int current = 1;
                    for (const wstring& diff : availableDifficulties) {
                        if (current == diffChoice) {
                            difficultyLevel = diff;
                            break;
                        }
                        current++;
                    }
                    saveSettings();
                    pauseScreen(L"Уровень сложности изменён на: " + difficultyLevel);
                    choosingDiff = false;
                }
            }
        }
        else if (choice == SET_DURATION) {
            bool choosingDur = true;
            while (choosingDur) {
                clearScreen();
                wcout << L"Выберите продолжительность игры:\n";
                wcout << L"1. 3 дн.\n";
                wcout << L"2. 6 дн.\n";
                wcout << L"3. 9 дн.\n";
                wcout << SET_BACK << L". Отмена\n> ";
                int durChoice = getInt(SET_BACK, 3);
                if (durChoice == ERR_EOF) return false;
                if (durChoice == ERR_BAD_INPUT) {
                    pauseScreen(L"Некорректный ввод. Введите число от 0 до 3.");
                    continue;
                }
                if (durChoice == SET_BACK) {
                    choosingDur = false;
                }
                else {
                    if (durChoice == 1) gameDuration = 3;
                    if (durChoice == 2) gameDuration = 6;
                    if (durChoice == 3) gameDuration = 9;
                    saveSettings();
                    pauseScreen(L"Продолжительность изменена на: " + to_wstring(gameDuration) + L" дн.");
                    choosingDur = false;
                }
            }
        }
        else if (choice == SET_RESET) {
            clearScreen();
            if (readFromFile(DEFAULTS_FILE)) {
                saveSettings();
                pauseScreen(L"Настройки сброшены к значениям по умолчанию (" + difficultyLevel + L", " + to_wstring(gameDuration) + L" дн.).");
            }
            else {
                pauseScreen(L"Ошибка: файл defaults.txt не найден или повреждён.");
            }
        }
    }
    return true;
}