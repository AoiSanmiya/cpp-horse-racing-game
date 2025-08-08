#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <thread>
#include <chrono>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <numeric>

// 乱数生成のための準備
std::random_device rd;
std::mt19937 gen(rd());


// --- ジョッキークラス ---
class Jockey {
private:
    std::string name;
    int skill;
public:
    Jockey(std::string n, int s) : name(n), skill(s) {}
    std::string getName() const { return name; }
    int getSkill() const { return skill; }
};


// --- 馬クラス ---
class Horse {
private:
    std::string name;
    int speed;
    int stamina;
    double position;
    double condition;
    const Jockey* jockey;
    bool has_finished;

public:
    Horse(std::string n, int s, int st)
        : name(n), speed(s), stamina(st), position(0.0), jockey(nullptr), has_finished(false) {
    }

    void setJockey(const Jockey* j) { jockey = j; }
    void run() {
        if (!jockey) return;
        double effective_speed = speed * condition * (jockey->getSkill() / 100.0);
        if (stamina < 40) effective_speed *= 0.8;
        std::uniform_real_distribution<> wave_dist(-0.1, 0.1);
        double speed_fluctuation = 1.0 + wave_dist(gen);
        std::uniform_int_distribution<> propulsion_dist(85, 100);
        double propulsion = propulsion_dist(gen) / 100.0;
        position += effective_speed * propulsion * speed_fluctuation;

        if (!has_finished) {
            stamina -= 4;
            if (stamina < 0) stamina = 0;
        }
    }
    void reset() {
        position = 0;
        has_finished = false;
        std::uniform_int_distribution<> dis_stamina(-10, 10);
        stamina = 100 + dis_stamina(gen);
        std::uniform_real_distribution<> dis_condition(0.95, 1.05);
        condition = dis_condition(gen);
    }

    bool hasFinished() const { return has_finished; }
    void setFinished(bool status) { has_finished = status; }

    std::string getName() const { return name; }
    double getPosition() const { return position; }
    const Jockey* getJockey() const { return jockey; }

    int getSpeed() const { return speed; }
    int getStamina() const { return stamina; }
};


// オッズ計算
double calculateOdds(const Horse& horse) {
    const double MIN_STRENGTH = 145.0;
    const double MAX_STRENGTH = 185.0;
    const double MIN_ODDS = 10.0;
    const double MAX_ODDS = 30.0;
    double current_strength = horse.getSpeed() * 0.65 + horse.getStamina() * 0.35 + horse.getJockey()->getSkill() * 0.5;
    double normalized_strength = (current_strength - MIN_STRENGTH) / (MAX_STRENGTH - MIN_STRENGTH);
    if (normalized_strength < 0) normalized_strength = 0;
    if (normalized_strength > 1) normalized_strength = 1;
    double odds = MAX_ODDS - (normalized_strength * (MAX_ODDS - MIN_ODDS));
    std::uniform_real_distribution<> noise(-2.5, 2.5);
    odds += noise(gen);
    if (odds < MIN_ODDS) odds = MIN_ODDS;
    if (odds > MAX_ODDS) odds = MAX_ODDS;
    return odds;
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");
#endif

    const std::vector<int> race_distances = { 1600, 1800, 2000, 2400, 3000 };
    const int TOTAL_RACES = race_distances.size();
    const int GOAL_MONEY = 1000000;
    int player_money = 10000;

    std::vector<Horse> master_horse_pool;
    master_horse_pool.emplace_back("サイレンススズカ", 100, 80);
    master_horse_pool.emplace_back("ディープインパクト", 96, 100);
    master_horse_pool.emplace_back("オルフェーヴル", 92, 110);
    master_horse_pool.emplace_back("キタサンブラック", 90, 120);
    master_horse_pool.emplace_back("ウオッカ", 98, 90);
    master_horse_pool.emplace_back("ゴールドシップ", 88, 130);
    master_horse_pool.emplace_back("イクイノックス", 102, 105);
    master_horse_pool.emplace_back("アーモンドアイ", 99, 95);
    master_horse_pool.emplace_back("コントレイル", 97, 98);
    master_horse_pool.emplace_back("ロードカナロア", 105, 85);
    master_horse_pool.emplace_back("ジェンティルドンナ", 94, 108);
    master_horse_pool.emplace_back("エルコンドルパサー", 95, 102);
    master_horse_pool.emplace_back("テイエムオペラオー", 91, 125);
    master_horse_pool.emplace_back("ナリタブライアン", 93, 115);
    master_horse_pool.emplace_back("オグリキャップ", 90, 120);
    master_horse_pool.emplace_back("ドウデュース", 98, 120);
    master_horse_pool.emplace_back("グラスワンダー", 93, 97);
    master_horse_pool.emplace_back("キズナ", 96, 95);
    master_horse_pool.emplace_back("シンボリルドルフ", 100, 95);

    std::vector<Jockey> jockeys;
    jockeys.emplace_back("武豊", 120);
    jockeys.emplace_back("C・ルメール", 110);
    jockeys.emplace_back("福永祐一", 105);
    jockeys.emplace_back("戸崎圭太", 110);
    jockeys.emplace_back("横山典弘", 100);
    jockeys.emplace_back("坂井瑠星", 108);

    const std::vector<std::string> number_icons = { "-◇①◇", "-◇②◇", "-◇③◇", "-◇④◇", "-◇⑤◇", "-◇⑥◇" };
    std::vector<size_t> last_race_runners_indices;

    for (int race_num = 1; race_num <= TOTAL_RACES; ++race_num) {
        clearScreen();
        int current_race_distance = race_distances[race_num - 1];
        std::cout << "--- 第 " << race_num << " レース (" << current_race_distance << "m) ---" << std::endl;
        std::cout << "現在の所持金: " << player_money << "円\n" << std::endl;

        std::vector<Horse*> horses_in_race;
        std::vector<size_t> available_indices;

        for (size_t i = 0; i < master_horse_pool.size(); ++i) {
            bool was_in_last_race = false;
            for (size_t last_runner_idx : last_race_runners_indices) {
                if (i == last_runner_idx) {
                    was_in_last_race = true;
                    break;
                }
            }
            if (!was_in_last_race) {
                available_indices.push_back(i);
            }
        }

        std::shuffle(available_indices.begin(), available_indices.end(), gen);
        last_race_runners_indices.clear();
        for (int i = 0; i < 6; ++i) {
            size_t selected_master_index = available_indices[i];
            horses_in_race.push_back(&master_horse_pool[selected_master_index]);
            last_race_runners_indices.push_back(selected_master_index);
        }

        std::vector<int> jockey_indices = { 0, 1, 2, 3, 4, 5 };
        std::shuffle(jockey_indices.begin(), jockey_indices.end(), gen);
        for (size_t i = 0; i < horses_in_race.size(); ++i) {
            horses_in_race[i]->reset();
            horses_in_race[i]->setJockey(&jockeys[jockey_indices[i]]);
        }

        std::vector<double> odds_list;
        std::cout << "--- 出馬表 (馬番、馬名、騎手、オッズ) ---" << std::endl;
        std::cout << std::fixed << std::setprecision(1);
        for (size_t i = 0; i < horses_in_race.size(); ++i) {
            double odds = calculateOdds(*horses_in_race[i]);
            odds_list.push_back(odds);
            std::cout << i + 1 << ". " << std::left << std::setw(18) << horses_in_race[i]->getName()
                << " (" << std::left << std::setw(8) << horses_in_race[i]->getJockey()->getName() << ")"
                << " オッズ: " << std::right << std::setw(4) << odds << std::endl;
        }
        std::cout << "\n--------------------------------------------------------\n" << std::endl;

        int bet_number;
        int bet_amount;
        while (true) { std::cout << "どの馬に賭けますか？ (番号を入力): "; std::cin >> bet_number; if (std::cin.fail() || bet_number < 1 || static_cast<size_t>(bet_number) > horses_in_race.size()) { std::cout << "無効な入力です。\n"; std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); continue; } break; }
        while (true) { std::cout << "いくら賭けますか？ (現在 " << player_money << "円): "; std::cin >> bet_amount; if (std::cin.fail() || bet_amount <= 0 || bet_amount > player_money) { std::cout << "無効な金額です。\n"; std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); continue; } break; }
        player_money -= bet_amount;
        std::string bet_horse_name = horses_in_race[bet_number - 1]->getName();
        std::cout << "\n" << bet_horse_name << "に " << bet_amount << "円 賭けました。\n" << "的中した場合の配当: " << (int)(bet_amount * odds_list[bet_number - 1]) << "円" << std::endl;
        std::cout << "\n===== レース開始！ =====" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(2));

        Horse* winner = nullptr;
        int disappeared_count = 0;

        while (disappeared_count < horses_in_race.size()) {
            clearScreen();
            std::cout << "--- 第 " << race_num << " レース実行中 (" << current_race_distance << "m) ---\n" << std::endl;

            for (auto& horse_ptr : horses_in_race) {
                horse_ptr->run();
                if (!horse_ptr->hasFinished() && horse_ptr->getPosition() >= current_race_distance) {
                    horse_ptr->setFinished(true);
                    if (winner == nullptr) {
                        winner = horse_ptr;
                    }
                }
            }

            std::string border(100, '-');
            std::cout << border << std::endl;

            disappeared_count = 0;
            for (size_t i = 0; i < horses_in_race.size(); ++i) {
                const int base_indent_width = 65;
                int goal_line_pos = base_indent_width + static_cast<int>((current_race_distance - 1600) / 100.0 * 3.0);

                double position = horses_in_race[i]->getPosition();
                int indent = static_cast<int>((position / current_race_distance) * goal_line_pos);

                if (indent < goal_line_pos + 6) {
                    std::string marker = number_icons[i];
                    std::string line_buffer(goal_line_pos + 10, ' ');

                    if (indent >= 0 && indent < line_buffer.length() - marker.length()) {
                        line_buffer.replace(indent, marker.length(), marker);
                    }
                    if (goal_line_pos < line_buffer.length()) {
                        line_buffer[goal_line_pos] = '|';
                    }

                    std::cout << line_buffer;
                }
                else {
                    disappeared_count++;
                }

                std::cout << "\n\n" << std::endl;
            }
            std::cout << border << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(400));
        }

        std::cout << "\n------ ゴール！ ------\n" << std::endl;
        std::cout << "1着は " << winner->getName() << " (" << winner->getJockey()->getName() << ") です！\n" << std::endl;
        if (winner->getName() == bet_horse_name) {
            int payout = static_cast<int>(bet_amount * odds_list[bet_number - 1]);
            std::cout << " おめでとうございます！予想的中です！ \n" << "配当 " << payout << "円を獲得しました！" << std::endl;
            player_money += payout;
        }
        else {
            std::cout << "予想的中ならず..." << std::endl;
        }
        std::cout << "現在の所持金: " << player_money << "円" << std::endl;
        if (player_money <= 0 && race_num < TOTAL_RACES) { std::cout << "\n所持金がなくなりました..." << std::endl; break; }
        if (race_num < TOTAL_RACES) { std::cout << "\n次のレースへ進みます...(Enterキーを押してください)"; std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); std::cin.get(); }
    }

    clearScreen();
    std::cout << "========= ゲーム終了 =========\n\n" << "最終所持金: " << player_money << "円\n" << std::endl;
    if (player_money >= GOAL_MONEY) {
        std::cout << "****** GAME CLEAR! ******\n" << "Congratulations!!!  目標金額の" << GOAL_MONEY << "円を達成しました！" << std::endl;
    }
    else {
        std::cout << "----------\n";
        if (player_money <= 0) {
            std::cout << "破産してしまいました。" << std::endl;
        }
        else {
            std::cout << "目標金額の"<< GOAL_MONEY <<"に届きませんでした。" << std::endl;
        }
    }

    return 0;
}