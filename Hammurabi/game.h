#ifndef HAMMURABI_GAME_H_
#define HAMMURABI_GAME_H_

#include <string>

constexpr int kTotalYears = 10;
constexpr int kStartPopulation = 100;
constexpr int kStartWheat = 2800;
constexpr int kStartAcres = 1000;

constexpr int kWheatPerPerson = 20;
constexpr int kAcresPerPerson = 10;

constexpr int kMinLandPrice = 17;
constexpr int kMaxLandPrice = 26;
constexpr int kMinYield = 1;
constexpr int kMaxYield = 6;
constexpr double kMaxRatsShare = 0.07;
constexpr int kPlagueChancePercent = 15;
constexpr double kMaxStarvedShare = 0.45;
constexpr int kMaxArrived = 50;

struct GameState {
  int year = 1;
  int population = kStartPopulation;
  int wheat = kStartWheat;
  int acres = kStartAcres;
  int land_price = 0;

  int starved = 0;
  int arrived = 0;
  bool plague = false;
  int harvest = 0;
  int wheat_per_acre = 0;
  int rats_ate = 0;

  double starved_percent_sum = 0;
};

struct Orders {
  int buy = 0;
  int sell = 0;
  int eat = 0;
  int sow = 0;
};

enum class YearResult { kOk, kStarvation, kEveryoneDied };

GameState NewGame();

void PrintReport(const GameState& state);
Orders AskOrders(const GameState& state);
YearResult PlayYear(GameState& state, const Orders& orders);
void PrintFinalResult(const GameState& state);

bool SaveGame(const GameState& state, const std::string& file_name);
bool LoadGame(GameState& state, const std::string& file_name);

int ReadNumber(const std::string& question);
bool AskYesNo(const std::string& question);

#endif  // HAMMURABI_GAME_H_
