#include <iostream>
#include <fstream>
#include <windows.h> 
#undef max
#include <limits>
#include <random>
using namespace std;


const string saveFile = "hammurabi_save.txt";

static std::mt19937 gen(std::random_device{}());
const std::string BOLD = "\033[1m";
const std::string RESET = "\033[0m";


const int kRounds = 10; // количество раундов
const float plagueChance = 0.15f;

//Поля, связанные с питанием
const int kFoodPerPerson = 20;
const float starveLimit = 0.45f;

//Поля, связанные с акрами и их обработкой
const int kAcrePerPerson = 10;
const float kWheatPerAcre = 0.5f;

struct GameState {

    int currRound = 1;
    int population = 100;

    int wheatBusheles = 2800;
    int kAcres = 1000;
    int priceAcre = 0;

    //Поля с инфо по прошлому раунду
    int kStarved = 0;
    int kNewbies = 0;
    bool plague = false;

    int harvestedAll = 0;
    int harvestedAcre = 0;
    int wheatEatenByRats = 0;

    float starvedAll = 0;
};

bool SaveGame(const GameState& s) {
    std::ofstream out(saveFile);
    if (!out) return false;
    out << s.currRound << ' ' << s.population << ' ' << s.wheatBusheles << ' ' << s.kAcres << ' '
        << s.priceAcre << ' ' << s.kStarved << ' ' << s.kNewbies << ' ' << s.plague << ' '
        << s.harvestedAll << ' ' << s.harvestedAcre << ' ' << s.wheatEatenByRats << ' ' << s.starvedAll << '\n';
    return static_cast<bool>(out);
}

bool LoadGame(GameState& s) {
    std::ifstream in(saveFile);
    if (!in) return false;
    GameState newState;
    in >> newState.currRound >> newState.population >> newState.wheatBusheles >> newState.kAcres >> newState.priceAcre
        >> newState.kStarved >> newState.kNewbies >> newState.plague >> newState.harvestedAll
        >> newState.harvestedAcre >> newState.wheatEatenByRats >> newState.starvedAll;
    if (!in || newState.currRound < 1 || newState.currRound > kRounds || newState.population <= 0) return false;
    s = newState;
    return true;
}

void DeleteSave() { remove(saveFile.c_str()); }

void AdviserReport(GameState& s) {

    if (s.currRound == 1) cout << "Здравствуй, новый повелитель." << endl;
    cout << endl << "Мой повелитель, соизволь поведать тебе\n" << "в году " << s.currRound << " твоего величайшего правления" << endl;

    if(s.currRound!=1) cout << BOLD << s.kStarved << RESET << " умерло с голоду, и " << BOLD << s.kNewbies 
        << RESET << " человек прибыли в наш великий город" << endl;
    if (s.plague && s.currRound != 1) cout << "Чума уничтожила половину населения" << endl;
    cout << "Население города сейчас составляет " << BOLD << s.population << RESET << endl;

    if (s.currRound != 1) {
        cout << "Мы собрали " << BOLD << s.harvestedAll << RESET << " бушелей пшеницы, по " 
            << BOLD << s.harvestedAcre << RESET << " бушеля с акра" << endl;
        cout << "Крысы истребили " << BOLD << s.wheatEatenByRats << RESET << " бушелей пшеницы, оставив " 
            << BOLD << s.wheatBusheles << RESET <<" бушеля в амбарах" << endl;
    }

    cout << "Город сейчас занимает " << BOLD << s.kAcres << RESET << " акров" << endl;
    if(s.currRound<=kRounds) cout << "1 акр земли стоит сейчас " << BOLD << s.priceAcre << RESET << " бушель" << endl;

}

void FinalScore(GameState& s) {

    AdviserReport(s);
    float P = s.starvedAll / kRounds;
    float L = static_cast<float>(s.kAcres) / s.population;

    cout << "Ваше правление окончено." << endl;
    if (P > 33 && L < 7) cout << "Из-за вашей некомпетентности в "
        "управлении, народ устроил бунт, и изгнал вас их города.Теперь вы "
        "вынуждены влачить жалкое существование в изгнании" << endl;
    else if (P > 10 && L < 9) cout << "Вы правили железной "
        "рукой, подобно Нерону и Ивану Грозному.Народ вздохнул с "
        "облегчением, и никто больше не желает видеть вас правителем" << endl;
    else if (P > 3 && L < 10) cout << "Вы справились вполне неплохо, у вас, "
        "конечно, есть недоброжелатели, но многие хотели бы увидеть вас во "
        "главе города снова" << endl;
    else cout << "Фантастика! Карл Великий,"
        "Дизраэли и Джефферсон вместе не справились бы лучше" << endl;
    DeleteSave();

}

int InputDecision(const string& decision) {
    cout << RESET << decision << BOLD;
    while (true) {
        int value;
        if (cin >> value) {
            if (value >= 0 && value < std::numeric_limits<int>::max()) return value;
            else cout << RESET<< "Повелитель, назови правдивое число " << endl;
        }
        else {
            cin.clear();
            cin.ignore();
            cout << RESET << "Повелитель, я просил вас назвать число " << endl;
        }
    }
}

bool DecisionChecker(const int& acre, const int& wheat, const int& acre_plant, GameState& s) {

    if ((acre * s.priceAcre + wheat + acre_plant * kWheatPerAcre) > s.wheatBusheles) return false; // сравнение расходов и имеющихся бушелей
    if (s.population * 10 < acre_plant || s.kAcres + acre < acre_plant) return false; // посев акров
    return true;
}

bool DecisionExecution(const int& acre, const int& wheat_food, const int& acre_plant, GameState& s) {

    s.plague = false;
    s.kStarved = 0;

    s.kAcres += acre;
    s.wheatBusheles -= (acre * s.priceAcre + wheat_food + acre_plant*kWheatPerAcre);

    uniform_int_distribution<int> distHarv(1, 6);
    s.harvestedAcre = distHarv(gen);
    s.harvestedAll = s.harvestedAcre * acre_plant;
    s.wheatBusheles += s.harvestedAll;

    uniform_real_distribution<float> dist(0.0, 0.07);
    s.wheatEatenByRats = s.wheatBusheles * dist(gen);
    s.wheatBusheles -= s.wheatEatenByRats;

    if (s.population * kFoodPerPerson > wheat_food) {
        s.kStarved = s.population - wheat_food / kFoodPerPerson;
        //cout << s.kStarved;
    }
    s.starvedAll += static_cast<float>(s.kStarved) / s.population * 100;
    if (static_cast<float>(s.kStarved) / s.population >= starveLimit) return false;
    s.population -= s.kStarved;
    
    int newcomers = s.kStarved / 2 + (5 - s.harvestedAcre) * s.wheatBusheles / 600 + 1;
    if (newcomers < 0) s.kNewbies = 0;
    else if (newcomers > 50) s.kNewbies = 50;
    else s.kNewbies = newcomers;
    s.population += s.kNewbies;

    uniform_real_distribution<float> plagueDist(0, 1);
    if (plagueDist(gen) <= plagueChance) { s.plague = true; s.population /= 2; }
    return true;
}

bool GameRound(GameState& s) {

    uniform_int_distribution<int> distPrice(17,26);
    s.priceAcre = distPrice(gen);
    SaveGame(s);

    AdviserReport(s);
    cout << endl << "Что пожелаешь, повелитель?" << endl;

    int acre;
    int wheats_to_eat;
    int acre_plant;
    while (true) {

        acre = InputDecision("Сколько акров земли повелеваешь купить? ");
        wheats_to_eat = InputDecision("Сколько бушелей пшеницы повелеваешь съесть? ");
        acre_plant = InputDecision("Сколько акров земли повелеваешь засеять? ");

        if (DecisionChecker(acre, wheats_to_eat, acre_plant, s)) break;
        cout << RESET << "Повелитель, пощади нас! У нас только " << BOLD << s.population << RESET << " людей, " << BOLD << s.wheatBusheles 
            << RESET << " бушелей пшеницы, " << BOLD << s.kAcres << RESET << " акров земли!" << endl;
    }
    s.currRound++;
    return DecisionExecution(acre, wheats_to_eat, acre_plant, s);
}

int main()
{
    setlocale(LC_ALL, "Russian");
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    GameState state;
    GameState saved;

    if (LoadGame(saved)) {
        char c;
        cout << "Вы хотите продолжить игру (c) или начать новую игру (n)? ";
        cin >> c;
        if (c == 'c' || c == 'C') state = saved;
    }
    while (state.currRound <= kRounds) {
        char c;
        cout << endl << RESET << "Продолжить игру (c) или Выйти и сохранить (q): ";
        cin >> c;

        if (c == 'c' || c == 'C') {
            if (!GameRound(state)) {
                cout << "Повелитель, вы никчемны! Уходите из города, пока жители вас не растерзали! \nВведите любую клавишу" << endl;
                if (cin >> c) {
                    DeleteSave();
                    return 0;
                }
            }
        }
        else if (c == 'q' || c == 'Q') {
            SaveGame(state);
            return 0;
        }
        else {
            cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
            cout << "Неккоректное значение \n";
        }
    }
    FinalScore(state);
}
