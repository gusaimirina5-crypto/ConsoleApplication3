#include "HorseBuilder.h"
#include "SaveSystem.h"
#pragma execution_character_set("utf-8")
#include "GameLogic.h"
#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <set>

using namespace std;

const int ERR_BAD_INPUT = -1;
const int ERR_EOF = -2;

// =======================================================
// ---------- Реализация методов класса Jockey ----------

int Jockey::clampValue(int val, int minVal, int maxVal) const {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

Jockey::Jockey(wstring jockeyName, int startMoney) {
    name = jockeyName;
    skill = 25;
    stamina = 100;
    money = startMoney;
    wins = 0;
    rating = 100;
}

wstring Jockey::getName() const { return name; }
int Jockey::getSkill() const { return skill; }
int Jockey::getStamina() const { return stamina; }
int Jockey::getMoney() const { return money; }
int Jockey::getWins() const { return wins; }
int Jockey::getRating() const { return rating; }

void Jockey::recoverStamina(int amount) {
    stamina = clampValue(stamina + amount, 0, 100);
}

void Jockey::spendRaceEnergy() {
    stamina = clampValue(stamina - 20, 0, 100);
}

bool Jockey::spendMoney(int amount) {
    if (amount < 0 || money < amount) return false;
    money -= amount;
    return true;
}

void Jockey::addMoney(int amount) {
    if (amount > 0) money += amount;
}

void Jockey::recordStageWin() {
    wins++;
    skill = clampValue(skill + 2, 1, 100);
}

void Jockey::changeRating(int delta) {
    rating = clampValue(rating + delta, 0, 10000);
}

wstring Jockey::getRankTitle() const {
    if (rating < 80) return L"Новичок манежа";
    if (rating < 130) return L"Наездник";
    if (rating < 190) return L"Мастер заездов";
    if (rating < 260) return L"Чемпион дерби";
    return L"Легенда ипподрома";
}

void Jockey::printInfo() const {
    wcout << L"  Жокей: " << name
        << L"  |  Навык: " << skill
        << L"  |  Бодрость: " << stamina << L"%"
        << L"  |  Казна: " << money << L" мон."
        << L"  |  Побед: " << wins
        << L"  |  Рейтинг: " << rating << L" [" << getRankTitle() << L"]\n";
}

// =======================================================
// ---------- Реализация методов восстановления состояния ----------
void Jockey::setLoadedState(int loadedSkill, int loadedStamina, int loadedWins, int loadedRating) {
    skill = clampValue(loadedSkill, 1, 100);
    stamina = clampValue(loadedStamina, 0, 100);
    wins = (loadedWins >= 0) ? loadedWins : 0;
    rating = clampValue(loadedRating, 0, 10000);
}

void Horse::setStamina(int loadedStamina) {
    stamina = clampValue(loadedStamina, 0, 100);
}

// =======================================================
// ---------- Реализация методов класса Horse ----------

int Horse::clampValue(int val, int minVal, int maxVal) const {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

Horse::Horse(wstring hName, int spd, int endur, int potentialCap, int bType, int bVal) {
    name = hName;
    maxStat = potentialCap;
    speed = clampValue(spd, 1, maxStat);
    endurance = clampValue(endur, 1, maxStat);
    stamina = 100;
    bonusType = bType;
    bonusValue = bVal;
}

wstring Horse::getName() const { return name; }
int Horse::getSpeed() const { return speed; }
int Horse::getEndurance() const { return endurance; }
int Horse::getMaxStat() const { return maxStat; }
int Horse::getStamina() const { return stamina; }
int Horse::getBonusType() const { return bonusType; }
int Horse::getBonusValue() const { return bonusValue; }

wstring Horse::getBonusName() const {
    if (bonusType == 1) return L"Молниеносный рывок (постоянный бонус к скорости)";
    if (bonusType == 2) return L"Железное дыхание (бонус от выносливости)";
    if (bonusType == 3) return L"Второе дыхание (бонус при стамине >= 60%)";
    return L"Без бонуса";
}

int Horse::getTrainCost(const wstring& gameDiff) const {
    int baseCost = (gameDiff == L"Легкий") ? 15 : (gameDiff == L"Сложный" || gameDiff == L"хардкор") ? 25 : 20;
    return baseCost + (speed + endurance) / 4;
}

int Horse::getBuyPrice() const {
    return (speed + endurance) * 2 + maxStat + bonusValue * 3;
}

int Horse::getSellPrice() const {
    return (speed + endurance) * 2 + bonusValue * 2 - 25;
}

bool Horse::train(Jockey& owner, const wstring& gameDiff) {
    if (speed >= maxStat && endurance >= maxStat) {
        wcout << name << L" уже достигла предела своего потенциала (" << maxStat << L"/" << maxStat << L")!\n";
        wcout << L"Дальнейшие тренировки не дадут прироста. Вы можете выгодно продать этого скакуна.\n";
        return false;
    }
    if (stamina < 25) {
        wcout << name << L" слишком устала для тренировки (нужно минимум 25% стамины)!\n";
        return false;
    }
    int cost = getTrainCost(gameDiff);
    if (!owner.spendMoney(cost)) {
        wcout << L"Недостаточно монет! Стоимость тренировки на манеже сейчас: " << cost << L" мон.\n";
        return false;
    }

    speed = clampValue(speed + 5, 1, maxStat);
    endurance = clampValue(endurance + 5, 1, maxStat);
    stamina = clampValue(stamina - 25, 0, 100);

    wcout << name << L" прошла тренировку на манеже (-" << cost << L" мон.)!\n";
    wcout << L"Скорость: " << speed << L"/" << maxStat
        << L", выносливость: " << endurance << L"/" << maxStat
        << L", стамина: " << stamina << L"% (цена продажи: " << getSellPrice() << L" мон.).\n";
    return true;
}

void Horse::recoverStamina(int amount) {
    stamina = clampValue(stamina + amount, 0, 100);
}

void Horse::spendRaceStamina() {
    int loss = 38 - (endurance / 15);
    if (loss < 25) loss = 25;
    stamina = clampValue(stamina - loss, 0, 100);
}

int Horse::calculatePassiveBonus() const {
    if (bonusType == 1) return bonusValue;
    if (bonusType == 2) return bonusValue + (endurance / 12);
    if (bonusType == 3 && stamina >= 60) return bonusValue;
    return 0;
}

void Horse::printInfo() const {
    wcout << L"Скакун: " << name
        << L" | Скорость: " << speed << L"/" << maxStat
        << L" | Выносливость: " << endurance << L"/" << maxStat
        << L" | Стамина: " << stamina << L"%"
        << L" | Продажа: " << getSellPrice() << L" мон.\n"
        << L"   Пассивный бонус: " << getBonusName() << L" (+" << bonusValue << L")\n";
}

// =======================================================
// ---------- Реализация методов класса Race ----------

Race::Race(wstring rTitle, const wstring& gameDiff, int dayInExpedition, int jockeyRating) {
    title = rTitle;
    int dayScaling = (dayInExpedition - 1) * 3;
    int extraRating = (jockeyRating > 100) ? (jockeyRating - 100) : 0;
    int ratingScaling = 0;

    if (gameDiff == L"Легкий") {
        ratingScaling = extraRating / 25;
        targetScore = 65 + dayScaling + ratingScaling;
    }
    else if (gameDiff == L"Сложный" || gameDiff == L"хардкор") {
        ratingScaling = extraRating / 10;
        targetScore = 88 + dayScaling + ratingScaling;
    }
    else {
        ratingScaling = extraRating / 15;
        targetScore = 78 + dayScaling + ratingScaling;
    }
}

bool Race::runDailyStage(Jockey& jockey, Horse& horse) {
    clearScreen();
    wcout << L"=== " << title << L" ===\n";
    wcout << L"Сложность: " << difficultyLevel
        << L" | Участник: " << jockey.getName() << L" на скакуне " << horse.getName() << L"\n\n";

    int horseBase = (horse.getSpeed() + horse.getEndurance()) / 2;
    int jockeyBase = jockey.getSkill() / 2;

    int fatiguePenalty = 0;
    if (horse.getStamina() < 30) fatiguePenalty -= 15;
    if (jockey.getStamina() < 25) fatiguePenalty -= 10;

    int passiveBonus = horse.calculatePassiveBonus();
    int randomLuck = (rand() % 31) - 10;

    int totalScore = horseBase + jockeyBase + fatiguePenalty + passiveBonus + randomLuck;

    wcout << L"Проверка характеристик на трассе:\n";
    wcout << L" - Показатели скакуна: " << horseBase << L"\n";
    wcout << L" - Навык жокея: " << jockeyBase << L"\n";
    if (fatiguePenalty < 0) {
        wcout << L" - Штраф за усталость (низкая стамина/бодрость): " << fatiguePenalty << L"\n";
    }
    wcout << L" - Пассивный бонус (" << horse.getBonusName() << L"): +" << passiveBonus << L"\n";
    wcout << L" - Случайность на трассе: " << (randomLuck >= 0 ? L"+" : L"") << randomLuck << L"\n";
    wcout << L"------------------------------------------\n";
    wcout << L"Ваш результат:        " << totalScore << L" очков\n";
    wcout << L"Результат соперников: " << targetScore << L" очков\n\n";

    jockey.spendRaceEnergy();
    horse.spendRaceStamina();

    if (totalScore >= targetScore) {
        wcout << L"ПОБЕДА В ЗАЕЗДЕ! Очко победы записано в зачёт рейса.\n";
        jockey.recordStageWin();
        return true;
    }
    else {
        wcout << L"ПОРАЖЕНИЕ В ЗАЕЗДЕ. Соперники пришли раньше.\n";
        return false;
    }
}

// =======================================================
// ---------- Игровой процесс: Конюшня и Рейс ----------

void PLAY() {
    clearScreen();
    wcout << L"=== НОВАЯ КАРЬЕРА ===\n";
    wcout << L"Сложность: " << difficultyLevel << L" | Длительность рейсов: " << (gameDuration ) << L" дн.\n\n";

    wcout << L"Введите имя вашего жокея (или нажмите Enter для имени 'Алексей'):\n> ";
    wstring playerName;
    getline(wcin, playerName);
    if (playerName.empty()) playerName = L"Алексей";

    int startMoney = (difficultyLevel == L"Легкий") ? 150 : (difficultyLevel == L"Сложный" || difficultyLevel == L"хардкор") ? 120 : 130;

    Jockey player(playerName, startMoney);
    vector<Horse> stable;
    stable.push_back(Horse(L"Буран", 48, 44, 70, 1, 12));
    stable.push_back(Horse(L"Грация", 44, 50, 70, 2, 10));

    runGameSession(player, stable, 1);
}

void runGameSession(Jockey& player, vector<Horse>& stable, int startTotalDays) {
    int totalDays = startTotalDays;
    const int MAX_ACTIONS_PER_DAY = 2;
    int actionsLeft = MAX_ACTIONS_PER_DAY;

    int expeditionFee = (difficultyLevel == L"Легкий") ? 35 : (difficultyLevel == L"Сложный" || difficultyLevel == L"хардкор") ? 75 : 55;
    wstring headerLine(95, L'\u2500');

    bool onBase = true;
    while (onBase) {
        if (player.getMoney() < expeditionFee && stable.size() <= 1) {
            clearScreen();
            wcout << L"=== БАНКРОТСТВО (GAME OVER) ===\n";
            wcout << L"В казне осталось " << player.getMoney() << L" монет, а взнос на рейс стоит " << expeditionFee << L" монет.\n";
            wcout << L"В конюшне осталась всего одна лошадь — продать больше некого.\n";
            wcout << L"Прожито дней в карьере: " << totalDays << L"\n\n";
            player.printInfo();
            pauseScreen(L"\nНачните новую игру, чтобы попробовать снова.");
            return;
        }

        clearScreen();
        wcout << L"\n";
        wcout << L"  КОНЮШНЯ «ЗОЛОТАЯ ПОДКОВА»   |   День: " << totalDays
            << L"   |   Осталось дел сегодня: " << actionsLeft << L"/" << MAX_ACTIONS_PER_DAY
            << L"   |   Сложность: " << difficultyLevel << L"\n";
        player.printInfo();
        wcout << L"  " << headerLine << L"\n\n";

        wcout << L"  УПРАВЛЕНИЕ КОНЮШНЕЙ (скакунов в стойлах: " << stable.size() << L"):\n\n";
        wcout << L"  1. осмотреть стойла и характеристики скакунов\n";
        wcout << L"  2. конный рынок — купить скакуна (1 дело)\n";
        wcout << L"  3. продать скакуна из конюшни (1 дело)\n";
        wcout << L"  4. манеж — тренировка скакуна (платно, 1 дело)\n";
        wcout << L"  5. отбой — завершить день (ночёвка, +10% сил)\n";
        wcout << L"  6. выехать на турнирный рейс (" << (gameDuration) << L" дн., взнос: " << expeditionFee << L" мон.)\n";
        wcout << L"  7. сохранить игру (3 слота)\n";
        wcout << L"  8. рейтинг жокея и таблица титулов\n";
        wcout << L"  0. вернуться в главное меню\n\n";
        wcout << L"  ваш выбор > ";

        int action = getInt(0, 8);
        if (action == ERR_EOF) return;
        if (action == ERR_BAD_INPUT) {
            pauseScreen(L"\nНекорректный ввод. Введите число от 0 до 6.");
            continue;
        }

        clearScreen();

        if (action == 0) {
            onBase = false;
        }
        else if (action == 1) {
            wcout << L"=== СОСТОЯНИЕ ЖОКЕЯ И СТОЙЛ КОНЮШНИ ===\n";
            player.printInfo();
            wcout << L"\nВаши скакуны:\n";
            for (size_t i = 0; i < stable.size(); i++) {
                wcout << (i + 1) << L". ";
                stable.at(i).printInfo();
            }
            pauseScreen();
        }
        else if (action == 5) {
            totalDays++;
            actionsLeft = MAX_ACTIONS_PER_DAY;
            player.recoverStamina(10);
            for (size_t i = 0; i < stable.size(); i++) {
                stable.at(i).recoverStamina(10);
            }
            pauseScreen(L"Наступил День " + to_wstring(totalDays) + L"! За ночь жокей и скакуны немного восстановили силы (+10%).");
        }
        else if (action == 6) {
            if (player.getMoney() < expeditionFee) {
                pauseScreen(L"Не хватает монет на стартовый взнос (" + to_wstring(expeditionFee) + L" мон.)! Продайте одного из скакунов.");
                continue;
            }

            wcout << L"Выберите ОДНОГО скакуна для отправки в рейс (заменить его в пути будет нельзя):\n";
            for (size_t i = 0; i < stable.size(); i++) {
                wcout << (i + 1) << L". ";
                stable.at(i).printInfo();
            }
            wcout << L"0. Отмена\n> ";

            int hChoice = getInt(0, (int)stable.size());
            if (hChoice > 0) {
                player.spendMoney(expeditionFee);
                runExpedition(player, stable.at(hChoice - 1), totalDays);
                actionsLeft = MAX_ACTIONS_PER_DAY;
            }
        }
        else if (action == 7) {
            openSaveMenu(player, stable, totalDays);
        }
        else if (action == 8) {
            clearScreen();
            wcout << L"=== СИСТЕМА РЕЙТИНГА И ТИТУЛОВ ЖОКЕЯ ===\n\n";
            wcout << L"Текущий жокей: " << player.getName() << L"\n";
            wcout << L"Текущий рейтинг: " << player.getRating() << L" очков\n";
            wcout << L"Присвоенный титул: «" << player.getRankTitle() << L"»\n";
            wcout << L"Всего побед в заездах: " << player.getWins() << L"\n\n";
            wcout << L"Шкала рейтинговых званий:\n";
            wcout << L"  • до 79 очк.    — Новичок манежа\n";
            wcout << L"  • 80 – 129 очк. — Наездник\n";
            wcout << L"  • 130 – 189 очк.— Мастер заездов\n";
            wcout << L"  • 190 – 259 очк.— Чемпион дерби\n";
            wcout << L"  • от 260 очк.   — Легенда ипподрома\n\n";
            wcout << L"Примечание: чем выше ваш рейтинг и сложность («" << difficultyLevel << L"»),\n";
            wcout << L"тем более сильные соперники выходят против вас на трассу.\n";
            pauseScreen();
        }

        else {
            if (actionsLeft <= 0) {
                pauseScreen(L"Жокей и скакуны уже вымотались и не в настроении работать дальше!\nВыберите «5. отбой — завершить день», чтобы отдохнуть до завтра.");
                continue;
            }

            if (action == 2) {
                vector<Horse> market;
                set<wstring> seenNames; // Множество уникальных кличек

                // Запоминаем клички лошадей
                for (size_t i = 0; i < stable.size(); i++) {
                    seenNames.insert(stable.at(i).getName());
                }

                // Базовые скакуны рынка
                vector<Horse> baseMarket;
                baseMarket.push_back(Horse(L"Ветер", 56, 48, 85, 1, 15));
                baseMarket.push_back(Horse(L"Бастион", 46, 62, 85, 2, 12));
                baseMarket.push_back(Horse(L"Альтаир", 54, 54, 85, 3, 18));

                for (size_t i = 0; i < baseMarket.size(); i++) {
                    if (seenNames.insert(baseMarket.at(i).getName()).second) {
                        market.push_back(baseMarket.at(i));
                    }
                }

                // Добавляем уникальных скакунов, созданных игроком в Конструкторе
                vector<Horse> customHorses = loadCustomHorses();
                size_t standardCount = market.size();
                for (size_t i = 0; i < customHorses.size(); i++) {
                    if (seenNames.insert(customHorses.at(i).getName()).second) {
                        market.push_back(customHorses.at(i));
                    }
                }

                wcout << L"=== КОННЫЙ РЫНОК (В казне: " << player.getMoney() << L" мон.) ===\n";
                if (market.empty()) {
                    pauseScreen(L"Все доступные скакуны уже куплены в вашу конюшню!");
                    continue;
                }

                for (size_t i = 0; i < market.size(); i++) {
                    wcout << (i + 1) << L". ";
                    if (i >= standardCount) {
                        wcout << L"[Из Конструктора] ";
                    }
                    wcout << market.at(i).getName()
                        << L" | Скорость: " << market.at(i).getSpeed() << L"/" << market.at(i).getMaxStat()
                        << L" | Выносливость: " << market.at(i).getEndurance() << L"/" << market.at(i).getMaxStat()
                        << L" | Цена: " << market.at(i).getBuyPrice() << L" мон.\n"
                        << L"   Пассивный бонус: " << market.at(i).getBonusName() << L" (+" << market.at(i).getBonusValue() << L")\n";
                }
                wcout << L"0. Отмена\n> ";

                int buyChoice = getInt(0, (int)market.size());
                if (buyChoice > 0) {
                    Horse selected = market.at(buyChoice - 1);
                    if (player.spendMoney(selected.getBuyPrice())) {
                        stable.push_back(selected);
                        actionsLeft--;
                        pauseScreen(L"Вы купили скакуна " + selected.getName() + L"! (Осталось дел на сегодня: " + to_wstring(actionsLeft) + L")");
                    }
                    else {
                        pauseScreen(L"Недостаточно монет в казне для покупки!");
                    }
                }
            }

            else if (action == 3) {
                if (stable.size() <= 1) {
                    pauseScreen(L"Нельзя продать последнего скакуна в конюшне!");
                    continue;
                }
                wcout << L"=== ПРОДАЖА СКАКУНА (последнего продать нельзя) ===\n";
                for (size_t i = 0; i < stable.size(); i++) {
                    wcout << (i + 1) << L". ";
                    stable.at(i).printInfo();
                }
                wcout << L"0. Отмена\n> ";

                int sellChoice = getInt(0, (int)stable.size());
                if (sellChoice > 0) {
                    int idx = sellChoice - 1;
                    int price = stable.at(idx).getSellPrice();
                    wstring soldName = stable.at(idx).getName();

                    player.addMoney(price);
                    stable.erase(stable.begin() + idx);
                    actionsLeft--;
                    pauseScreen(L"Скакун " + soldName + L" продан за " + to_wstring(price) + L" мон.! (Осталось дел на сегодня: " + to_wstring(actionsLeft) + L")");
                }
            }
            else if (action == 4) {
                wcout << L"=== МАНЕЖ: ВЫБЕРИТЕ СКАКУНА ДЛЯ ТРЕНИРОВКИ ===\n";
                for (size_t i = 0; i < stable.size(); i++) {
                    wcout << (i + 1) << L". [Цена тренировки: " << stable.at(i).getTrainCost(difficultyLevel) << L" мон.] ";
                    stable.at(i).printInfo();
                }
                wcout << L"0. Отмена\n> ";

                int hChoice = getInt(0, (int)stable.size());
                if (hChoice > 0) {
                    clearScreen();
                    if (stable.at(hChoice - 1).train(player, difficultyLevel)) {
                        actionsLeft--;
                        wcout << L"(Осталось дел на сегодня: " << actionsLeft << L")\n";
                    }
                    pauseScreen();
                }
            }
        } 
    }
}

void runExpedition(Jockey& player, Horse& horse, int& totalDays) {
    int expeditionDays = gameDuration;
    int stageWins = 0;

    for (int day = 1; day <= expeditionDays; day++) {
        bool dayDone = false;
        while (!dayDone) {
            clearScreen();
            wcout << L"=== ТУРНИРНЫЙ РЕЙС: ДЕНЬ " << day << L" ИЗ " << expeditionDays
                << L" (Общий день карьеры: " << totalDays << L") ===\n";
            player.printInfo();
            horse.printInfo();
            wcout << L"Побед в этом рейсе: " << stageWins << L"\n\n";

            wcout << L"Выберите действие на сегодня:\n";
            wcout << L"1. Участвовать в заезде дня\n";
            wcout << L"2. Привал и восстановление сил (+45% стамины и бодрости)\n> ";

            int choice = getInt(1, 2);
            if (choice == ERR_EOF) return;
            if (choice == ERR_BAD_INPUT) {
                pauseScreen(L"Некорректный ввод. Введите 1 или 2.");
                continue;
            }

            if (choice == 1) {
                Race dailyRace(L"Этап рейса #" + to_wstring(day), difficultyLevel, day, player.getRating());
                if (dailyRace.runDailyStage(player, horse)) {
                    stageWins++;
                }
                dayDone = true;
            }
            else {
                clearScreen();
                horse.recoverStamina(45);
                player.recoverStamina(45);
                wcout << L"Вы устроили привал. Стамина скакуна и бодрость жокея восстановлены на +45%!\n";
                dayDone = true;
            }

            if (day < expeditionDays) {
                horse.recoverStamina(10);
                player.recoverStamina(10);
                wcout << L"\nНаступила ночь. За время ночёвки силы немного восстановились (+10%).\n";
            }
            totalDays++;
            pauseScreen();
        }
    }

    clearScreen();
    wcout << L"=== ИТОГИ МНОГОДНЕВНОГО РЕЙСА ===\n";
    wcout << L"Выиграно заездов: " << stageWins << L" из " << expeditionDays << L"\n\n";

    int winPay = (difficultyLevel == L"Легкий") ? 30 : (difficultyLevel == L"Сложный" || difficultyLevel == L"хардкор") ? 65 : 45;
    int bonusPay = (difficultyLevel == L"Легкий") ? 40 : (difficultyLevel == L"Сложный" || difficultyLevel == L"хардкор") ? 110 : 70;
    int bonusRating = (difficultyLevel == L"Легкий") ? 20 : (difficultyLevel == L"Сложный" || difficultyLevel == L"хардкор") ? 45 : 30;
    int failRating = (difficultyLevel == L"Легкий") ? 10 : (difficultyLevel == L"Сложный" || difficultyLevel == L"хардкор") ? 35 : 20;

    if (stageWins == 0) {
        player.changeRating(-failRating);
        wcout << L"Рейс провален (0 побед). Вы не получили призовых, а рейтинг снизился на -" << failRating << L" очков.\n";
    }
    else {
        int totalPrize = stageWins * winPay;
        int totalRating = stageWins * 5;

        wcout << L"Выплата за победы (" << stageWins << L" x " << winPay << L" мон.): +" << totalPrize << L" монет.\n";

        if (stageWins > expeditionDays / 2) {
            totalPrize += bonusPay;
            totalRating += bonusRating;
            wcout << L"Бонус за успешный рейс (выиграно больше половины заездов): +" << bonusPay << L" монет и +" << bonusRating << L" к рейтингу!\n";
        }
        player.addMoney(totalPrize);
        player.changeRating(totalRating);
        wcout << L"\nИтого получено: +" << totalPrize << L" монет и +" << totalRating << L" к рейтингу.\n";
    }
    pauseScreen(L"Возвращение в конюшню...");
}