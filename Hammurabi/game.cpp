#include "game.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

namespace {

std::mt19937 random_engine(std::random_device{}());

int RandomInt(int from, int to) {
  std::uniform_int_distribution<int> distribution(from, to);
  return distribution(random_engine);
}

int SeedsNeeded(int acres) {
  return (acres + 1) / 2;
}

void Complain(int population, int wheat, int acres) {
  std::cout << "О, повелитель, пощади нас! У нас только " << population
            << " человек, " << wheat << " бушелей пшеницы и " << acres
            << " акров земли!\n";
}

void PrintLastYearEvents(const GameState& state) {
  if (state.starved > 0 && state.arrived > 0) {
    std::cout << state.starved << " человек умерли с голоду, и "
              << state.arrived << " человек прибыли в наш великий город;\n";
  } else if (state.starved > 0) {
    std::cout << state.starved << " человек умерли с голоду;\n";
  } else if (state.arrived > 0) {
    std::cout << state.arrived << " человек прибыли в наш великий город;\n";
  }
  if (state.plague) {
    std::cout << "Чума уничтожила половину населения;\n";
  }
  std::cout << "Население города сейчас составляет " << state.population
            << " человек;\n";
  std::cout << "Мы собрали " << state.harvest << " бушелей пшеницы, по "
            << state.wheat_per_acre << " бушеля с акра;\n";
  std::cout << "Крысы истребили " << state.rats_ate
            << " бушелей пшеницы, оставив " << state.wheat
            << " бушеля в амбарах;\n";
}

}

GameState NewGame() {
  GameState state;
  state.land_price = RandomInt(kMinLandPrice, kMaxLandPrice);
  return state;
}

void PrintReport(const GameState& state) {
  std::cout << "\nМой повелитель, соизволь поведать тебе\n";
  std::cout << "в году " << state.year << " твоего высочайшего правления\n";
  if (state.year == 1) {
    std::cout << "Население города сейчас составляет " << state.population
              << " человек;\n";
    std::cout << "В амбарах лежит " << state.wheat << " бушелей пшеницы;\n";
  } else {
    PrintLastYearEvents(state);
  }
  std::cout << "Город сейчас занимает " << state.acres << " акров;\n";
  std::cout << "1 акр земли стоит сейчас " << state.land_price << " бушель.\n";
}

Orders AskOrders(const GameState& state) {
  Orders orders;
  std::cout << "Что пожелаешь, повелитель?\n";

  int wheat_left = state.wheat;
  int acres_left = state.acres;

  while (true) {
    orders.buy = ReadNumber("Сколько акров земли повелеваешь купить? ");
    if (orders.buy <= wheat_left / state.land_price) {
      break;
    }
    Complain(state.population, wheat_left, acres_left);
  }
  wheat_left -= orders.buy * state.land_price;
  acres_left += orders.buy;

  while (true) {
    orders.sell = ReadNumber("Сколько акров земли повелеваешь продать? ");
    if (orders.sell <= acres_left) {
      break;
    }
    Complain(state.population, wheat_left, acres_left);
  }
  wheat_left += orders.sell * state.land_price;
  acres_left -= orders.sell;

  while (true) {
    orders.eat = ReadNumber("Сколько бушелей пшеницы повелеваешь съесть? ");
    if (orders.eat <= wheat_left) {
      break;
    }
    Complain(state.population, wheat_left, acres_left);
  }
  wheat_left -= orders.eat;

  while (true) {
    orders.sow = ReadNumber("Сколько акров земли повелеваешь засеять? ");
    bool enough_land = orders.sow <= acres_left;
    bool enough_people = orders.sow <= state.population * kAcresPerPerson;
    bool enough_seeds = SeedsNeeded(orders.sow) <= wheat_left;
    if (enough_land && enough_people && enough_seeds) {
      break;
    }
    Complain(state.population, wheat_left, acres_left);
  }

  return orders;
}

YearResult PlayYear(GameState& state, const Orders& orders) {
  // Торговля землёй
  state.wheat -= orders.buy * state.land_price;
  state.wheat += orders.sell * state.land_price;
  state.acres += orders.buy - orders.sell;

  // Еда и семена
  state.wheat -= orders.eat;
  state.wheat -= SeedsNeeded(orders.sow);

  // Урожай
  state.wheat_per_acre = RandomInt(kMinYield, kMaxYield);
  state.harvest = orders.sow * state.wheat_per_acre;
  state.wheat += state.harvest;

  // Крысы
  int max_rats = static_cast<int>(state.wheat * kMaxRatsShare);
  state.rats_ate = RandomInt(0, max_rats);
  state.wheat -= state.rats_ate;

  // Голод
  int fed = orders.eat / kWheatPerPerson;
  state.starved = 0;
  if (fed < state.population) {
    state.starved = state.population - fed;
  }
  double starved_share = static_cast<double>(state.starved) / state.population;
  state.starved_percent_sum += starved_share * 100;
  if (starved_share > kMaxStarvedShare) {
    return YearResult::kStarvation;
  }
  state.population -= state.starved;

  // Приезжие
  int arrived =
      state.starved / 2 + (5 - state.wheat_per_acre) * state.wheat / 600 + 1;
  if (arrived < 0) {
    arrived = 0;
  }
  if (arrived > kMaxArrived) {
    arrived = kMaxArrived;
  }
  state.arrived = arrived;
  state.population += arrived;

  // Чума
  state.plague = RandomInt(1, 100) <= kPlagueChancePercent;
  if (state.plague) {
    state.population /= 2;
  }
  if (state.population == 0) {
    return YearResult::kEveryoneDied;
  }

  // Следующий год
  state.land_price = RandomInt(kMinLandPrice, kMaxLandPrice);
  state.year++;
  return YearResult::kOk;
}

void PrintFinalResult(const GameState& state) {
  double p = state.starved_percent_sum / kTotalYears;
  double l = static_cast<double>(state.acres) / state.population;

  std::cout << "\nИтоги последнего года:\n";
  PrintLastYearEvents(state);
  std::cout << "Город занимает " << state.acres << " акров.\n";

  std::cout << "\nТвоё " << kTotalYears << "-летнее правление окончено.\n";
  std::cout << "Среднегодовой процент умерших от голода (P): " << p << "%\n";
  std::cout << "Акров земли на одного жителя (L): " << l << "\n\n";

  if (p > 33 || l < 7) {
    std::cout << "Оценка: плохо.\n"
              << "Из-за вашей некомпетентности в управлении, народ устроил "
                 "бунт, и изгнал вас из города. Теперь вы вынуждены влачить "
                 "жалкое существование в изгнании.\n";
  } else if (p > 10 || l < 9) {
    std::cout << "Оценка: удовлетворительно.\n"
              << "Вы правили железной рукой, подобно Нерону и Ивану Грозному. "
                 "Народ вздохнул с облегчением, и никто больше не желает видеть "
                 "вас правителем.\n";
  } else if (p > 3 || l < 10) {
    std::cout << "Оценка: хорошо.\n"
              << "Вы справились вполне неплохо, у вас, конечно, есть "
                 "недоброжелатели, но многие хотели бы увидеть вас во главе "
                 "города снова.\n";
  } else {
    std::cout << "Оценка: отлично.\n"
              << "Фантастика! Карл Великий, Дизраэли и Джефферсон вместе не "
                 "справились бы лучше.\n";
  }
}

bool SaveGame(const GameState& state, const std::string& file_name) {
  std::ofstream file(file_name);
  if (!file.is_open()) {
    return false;
  }
  file.precision(15);
  file << state.year << "\n"
       << state.population << "\n"
       << state.wheat << "\n"
       << state.acres << "\n"
       << state.land_price << "\n"
       << state.starved << "\n"
       << state.arrived << "\n"
       << state.plague << "\n"
       << state.harvest << "\n"
       << state.wheat_per_acre << "\n"
       << state.rats_ate << "\n"
       << state.starved_percent_sum << "\n";
  return true;
}

bool LoadGame(GameState& state, const std::string& file_name) {
  std::ifstream file(file_name);
  if (!file.is_open()) {
    return false;
  }
  GameState loaded;
  file >> loaded.year >> loaded.population >> loaded.wheat >> loaded.acres >>
      loaded.land_price >> loaded.starved >> loaded.arrived >> loaded.plague >>
      loaded.harvest >> loaded.wheat_per_acre >> loaded.rats_ate >>
      loaded.starved_percent_sum;
  if (file.fail()) {
    return false;
  }
  if (loaded.year < 1 || kTotalYears < loaded.year || loaded.population <= 0 ||
      loaded.wheat < 0 || loaded.acres < 0 || loaded.land_price <= 0) {
    return false;
  }
  state = loaded;
  return true;
}

int ReadNumber(const std::string& question) {
  while (true) {
    std::cout << question;
    int value = 0;
    if (std::cin >> value && value >= 0) {
      std::cin.ignore(10000, '\n');
      return value;
    }
    if (std::cin.eof()) {
      std::cout << "\nВвод закончился, выходим из игры.\n";
      std::exit(0);
    }
    std::cout << "Повелитель, нужно целое неотрицательное число.\n";
    std::cin.clear();
    std::cin.ignore(10000, '\n');
  }
}

bool AskYesNo(const std::string& question) {
  while (true) {
    std::cout << question << " (y/n): ";
    std::string answer;
    if (!(std::cin >> answer)) {
      std::cout << "\nВвод закончился, выходим из игры.\n";
      std::exit(0);
    }
    if (answer == "y" || answer == "Y") {
      return true;
    }
    if (answer == "n" || answer == "N") {
      return false;
    }
    std::cout << "Ответь y или n.\n";
  }
}
