#pragma once
#include <string>
#include <vector>
#include "GameLogic.h"

// Загрузка всех созданных пользователем лошадей из файла custom_horses.txt
std::vector<Horse> loadCustomHorses();

// Сохранение списка пользовательских лошадей в файл custom_horses.txt
void saveCustomHorses(const std::vector<Horse>& customList);

// Интерактивное меню «Конструктор скакунов»
void openHorseBuilderMenu();
#pragma once
