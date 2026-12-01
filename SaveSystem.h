#pragma once
#include <string>
#include <vector>
#include "GameLogic.h"

struct SaveSlotInfo {
    int slotNumber;         // Номер слота (1..3)
    bool isUsed;            // Занят ли слот
    std::wstring timestamp; // Дата и время сохранения
    int totalDays;          // Текущий день карьеры
    std::wstring diffLevel; // Уровень сложности сохранения
    int duration;           // Длительность рейсов (в днях)
    Jockey player;          // Данные жокея
    std::vector<Horse> stable; // Список скакунов в конюшне

    SaveSlotInfo();
};

// Чтение информации обо всех 3 слотах из единого файла saves.txt
std::vector<SaveSlotInfo> readAllSaveSlots();

// Функция сохранения игры в выбранный слот (1..3)
bool saveGameToSlot(int slotIndex, const Jockey& player, const std::vector<Horse>& stable, int totalDays);

// Функция загрузки игры из выбранного слота (1..3)
bool loadGameFromSlot(int slotIndex, Jockey& outPlayer, std::vector<Horse>& outStable, int& outTotalDays);

// Меню выбора слота для сохранения (вызывается из Конюшни)
void openSaveMenu(const Jockey& player, const std::vector<Horse>& stable, int totalDays);
#pragma once
