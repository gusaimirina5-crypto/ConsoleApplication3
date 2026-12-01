#pragma once
#include <string>
#include <vector>

extern std::wstring difficultyLevel;
extern int gameDuration;

void clearScreen();
void pauseScreen(const std::wstring& message = L"");
int getInt(int lo, int hi);

// =======================================================

class Jockey {
private:
    std::wstring name;
    int skill;      // Навык управления (1..100)
    int stamina;    // Бодрость жокея (0..100)
    int money;      // Казна игрока
    int wins;       // Количество побед в заездах
    int rating;     // Рейтинг игрока

    int clampValue(int val, int minVal, int maxVal) const;

public:
    Jockey(std::wstring jockeyName, int startMoney);

    std::wstring getName() const;
    int getSkill() const;
    int getStamina() const;
    int getMoney() const;
    int getWins() const;
    int getRating() const;
    std::wstring getRankTitle() const;


    void recoverStamina(int amount);
    void spendRaceEnergy();
    bool spendMoney(int amount);
    void addMoney(int amount);
    void recordStageWin();
    void changeRating(int delta);
    void printInfo() const;

    void setLoadedState(int loadedSkill, int loadedStamina, int loadedWins, int loadedRating);

};

class Horse {
private:
    std::wstring name;
    int speed;          // Скорость (1..maxStat)
    int endurance;      // Выносливость (1..maxStat)
    int maxStat;        // Потолок потенциала развития лошади
    int stamina;        // Запас сил / стамина (0..100)
    int bonusType;      // Код пассивного бонуса: 1 - рывок, 2 - дыхание, 3 - свежие силы
    int bonusValue;     // Величина бонуса

    int clampValue(int val, int minVal, int maxVal) const;

public:
    Horse(std::wstring hName, int spd, int endur, int potentialCap, int bType, int bVal);

    std::wstring getName() const;
    int getSpeed() const;
    int getEndurance() const;
    int getMaxStat() const;
    int getStamina() const;
    int getBonusType() const;
    int getBonusValue() const;

    std::wstring getBonusName() const;
    int getTrainCost(const std::wstring& gameDiff) const;
    int getBuyPrice() const;
    int getSellPrice() const;

    bool train(Jockey& owner, const std::wstring& gameDiff);
    void recoverStamina(int amount);
    void spendRaceStamina();
    int calculatePassiveBonus() const;
    void printInfo() const;

    void setStamina(int loadedStamina);

};

class Race {
private:
    std::wstring title;
    int targetScore;

public:
    Race(std::wstring rTitle, const std::wstring& gameDiff, int dayInExpedition, int jockeyRating);
    bool runDailyStage(Jockey& jockey, Horse& horse);
};

// ---------- Функции игрового процесса (Лабораторная №3) ----------
void PLAY();
void runGameSession(Jockey& player, std::vector<Horse>& stable, int startTotalDays);
void runExpedition(Jockey& player, Horse& horse, int& totalDays);
