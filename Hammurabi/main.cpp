#include <windows.h>

#include <cstdio>
#include <iostream>
#include <string>

#include "game.h"

constexpr char kSaveFile[] = "hammurabi_save.txt";

int main() {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);

  std::cout << "===================================================\n";
  std::cout << "                      ХАММУРАПИ                    \n";
  std::cout << "===================================================\n";
  std::cout << "Тебе предстоит 10 лет управлять городом: покупать и\n";
  std::cout << "продавать землю, кормить народ и засевать поля.    \n";

  GameState state = NewGame();

  GameState saved;
  if (LoadGame(saved, kSaveFile)) {
    std::string question = "\nНайдена сохранённая игра (год " 
        + std::to_string(saved.year) + "). Продолжить её?";
    if (AskYesNo(question)) {
      state = saved;
    }
  }

  while (state.year <= kTotalYears) {
    std::cout << "\n----------------------------------------------\n";
    std::string question = "Начинается год " + std::to_string(state.year) +
                           ". Сохранить игру и выйти?";
    if (AskYesNo(question)) {
      if (SaveGame(state, kSaveFile)) {
        std::cout << "Игра сохранена в файл " << kSaveFile
                  << ". До встречи, повелитель!\n";
        return 0;
      }
      std::cout << "Не получилось сохранить игру, играем дальше.\n";
    }

    PrintReport(state);
    Orders orders = AskOrders(state);
    YearResult result = PlayYear(state, orders);

    if (result == YearResult::kStarvation) {
      std::cout << "\nЗа этот год от голода умерло " << state.starved
                << " человек - больше 45% населения!\n";
      std::cout << "Народ устроил бунт и сверг тебя. Игра окончена.\n";
      std::remove(kSaveFile);
      return 0;
    }
    if (result == YearResult::kEveryoneDied) {
      std::cout << "\nВ городе не осталось ни одного жителя. Игра окончена.\n";
      std::remove(kSaveFile);
      return 0;
    }
  }

  std::remove(kSaveFile);
  PrintFinalResult(state);
  return 0;
}
