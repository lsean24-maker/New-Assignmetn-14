#include "Team.h"

#include <fstream>
#include <sstream>
#include <iostream>

// ----- small helpers -----

static std::string rosterPath(const std::string& team)
{
    return std::string("teams/") + team + ".csv";
}

static bool toPosition(const std::string& s, PlayerPosition& out)
{
    if (s == "QB") { out = PlayerPosition::QB; return true; }
    if (s == "RB") { out = PlayerPosition::RB; return true; }
    if (s == "WR") { out = PlayerPosition::WR; return true; }
    if (s == "TE") { out = PlayerPosition::TE; return true; }
    return false;
}

static std::string posToStr(PlayerPosition p)
{
    switch (p) {
    case PlayerPosition::QB: return "QB";
    case PlayerPosition::RB: return "RB";
    case PlayerPosition::WR: return "WR";
    case PlayerPosition::TE: return "TE";
    default: break;
    }
    return "";
}

// ----- Team implementation -----

Team::Team() = default;

Team::Team(std::string name)
    : m_name(std::move(name))
{
    std::ifstream fin(rosterPath(m_name).c_str());
    if (fin) {
        loadTeam(fin);
    }
}

double Team::calcPlayProb()
{
    // match old calcPlayProb logic:
    // passing: WR + TE ratings
    // rushing: QB + RB + TE ratings
    double passSum = 0.0, passCnt = 0.0;
    double runSum  = 0.0, runCnt  = 0.0;

    for (const Player& p : m_roster) {
        if (p.m_position == PlayerPosition::WR ||
            p.m_position == PlayerPosition::TE) {
            passSum += p.m_rating;
            passCnt += 1.0;
        }
        if (p.m_position == PlayerPosition::QB ||
            p.m_position == PlayerPosition::RB ||
            p.m_position == PlayerPosition::WR ||
            p.m_position == PlayerPosition::TE) {
            runSum += p.m_rating;
            runCnt += 1.0;
        }
    }

    double ap = passCnt ? passSum / passCnt : 0.0;
    double ar = runCnt ? runSum  / runCnt  : 0.0;

    if (ap + ar == 0.0) return 0.5;
    return ap / (ap + ar);
}

Player* Team::getQB()
{
    for (Player& p : m_roster) {
        if (p.m_position == PlayerPosition::QB) {
            return &p;
        }
    }
    // assume at least one player exists
    return m_roster.empty() ? nullptr : &m_roster[0];
}

Player* Team::getPlayer(Play play, int seed)
{
    PlayerPosition wanted =
        (play == Play::PASSING) ? PlayerPosition::WR : PlayerPosition::RB;

    int count = 0;
    for (const Player& p : m_roster) {
        if (p.m_position == wanted) {
            ++count;
        }
    }

    // fall back to QB if none
    if (count == 0) {
        return getQB();
    }

    int pick = observeUniformInt(1, count, seed);
    int seen = 0;

    for (Player& p : m_roster) {
        if (p.m_position == wanted) {
            ++seen;
            if (seen == pick) {
                return &p;
            }
        }
    }

    return getQB();
}

void Team::simulatePossession(Scoreboard* scoreboard)
{
    if (!scoreboard) return;

    Player* qb = getQB();
    if (!qb) return;

    // simple deterministic seeding based on scores + downs
    int baseSeed = scoreboard->home_score * 17 +
                   scoreboard->away_score * 31 + 1;

    scoreboard->current_down = 1;
    scoreboard->yards_to_go  = 10;

    while (scoreboard->yards_to_go > 0 &&
           scoreboard->current_down <= 4) {

        int seed = baseSeed + scoreboard->current_down;

        // choose passing vs rushing
        bool pass = observeBernoulli(calcPlayProb(), seed);
        Play play = pass ? Play::PASSING : Play::RUSHING;

        if (play == Play::PASSING) {
            Player* recv = getPlayer(play, seed + 33);
            if (recv && qb->execPassingPlay(recv, scoreboard, seed + 101)) {
                return; // touchdown ends drive
            }
        } else {
            Player* back = getPlayer(play, seed + 44);
            if (back && qb->execRushingPlay(back, scoreboard, seed + 202)) {
                return; // touchdown
            }
        }

        scoreboard->current_down++;
    }
}

void Team::displayTeamStats() const
{
    for (const Player& p : m_roster) {
        std::cout << p.m_name << " contributed to "
                  << p.m_game_stats.num_touchdowns
                  << " touchdown(s). He had "
                  << p.m_game_stats.num_pass_attempts
                  << " pass attempt(s) out of "
                  << p.m_game_stats.num_pass_completions
                  << " attempt(s) with "
                  << p.m_game_stats.yards_passing
                  << " passed yard(s). He had "
                  << p.m_game_stats.num_rush_attempts
                  << " rush attempt(s) with "
                  << p.m_game_stats.yards_rushing
                  << " rushed yard(s)." << std::endl;
    }
}

void Team::loadTeam(std::ifstream& fin)
{
    m_roster.clear();

    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string name, posStr, jerseyStr, ratingStr;

        std::getline(ss, name,      ',');
        std::getline(ss, posStr,    ',');
        std::getline(ss, jerseyStr, ',');
        std::getline(ss, ratingStr, ',');

        PlayerPosition pos;
        if (!toPosition(posStr, pos)) {
            continue;
        }

        int jersey = std::stoi(jerseyStr);
        int rating = std::stoi(ratingStr);

        m_roster.emplace_back(name, pos, m_name, jersey, rating);
    }
}

std::string Team::chooseOpponent(std::vector<std::string>& team_names,
                                 int seed)
{
    if (team_names.empty()) return m_name;

    int idx = observeUniformInt(0,
                                static_cast<int>(team_names.size()) - 1,
                                seed);

    for (std::size_t k = 0; k < team_names.size(); ++k) {
        const std::string& candidate =
            team_names[(idx + k) % team_names.size()];
        if (candidate != m_name) {
            return candidate;
        }
    }

    return m_name;
}

Error Team::displayPlayers() const
{
    std::ifstream fin(rosterPath(m_name).c_str());
    if (!fin) {
        std::cout
            << "The team provided is not available. Please try again."
            << std::endl;
        return Error::UNAVAILABLE;
    }

    Team temp(m_name);
    // already loaded by constructor; just print roster
    for (const Player& p : temp.m_roster) {
        std::cout << p.m_name
                  << " (" << posToStr(p.m_position) << ") #"
                  << p.m_jersey_number
                  << " Rating:" << p.m_rating
                  << std::endl;
    }

    return Error::SUCCESS;
}

Error Team::addPlayer(const std::string& name,
                      const std::string& str_position,
                      int jersey_number,
                      int rating)
{
    // append directly to CSV
    std::ofstream fout(rosterPath(m_name).c_str(), std::ios::app);
    fout << "\n"
         << name << ","
         << str_position << ","
         << jersey_number << ","
         << rating;

    std::cout << name << " is added to the "
              << m_name << "'s roster." << std::endl;

    return Error::SUCCESS;
}

std::string Team::getName()
{
    return m_name;
}

void Team::setName(std::string name)
{
    m_name = std::move(name);
}

