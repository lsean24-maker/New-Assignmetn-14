#include "Game.h"

#include <iostream>
#include <fstream>

// small helper for stats filenames
static std::string statsFileName(const std::string& team, int jersey)
{
    return team + "_" + std::to_string(jersey) + ".csv";
}

Game::Game() = default;

Game::Game(Team* home_team,
           Team* away_team,
           Scoreboard* scoreboard)
    : m_home_team(home_team),
      m_away_team(away_team),
      m_scoreboard(scoreboard)
{}

// ----- core FSM states -----

void Game::simulatePregame(int seed)
{
    if (!m_home_team || !m_away_team || !m_scoreboard) return;

    const std::string home = m_home_team->getName();
    const std::string away = m_away_team->getName();

    std::cout << away << " @" << home << std::endl;

    // same rule as before: seed%4==2 -> home starts
    bool homeStarts = (seed % 4 == 2);
    m_scoreboard->possession = homeStarts ? "home" : "away";

    const std::string starter = homeStarts ? home : away;
    std::cout << starter << " starts the game." << std::endl;
    std::cout << "Pregame is over." << std::endl;
}

void Game::simulateHalftime()
{
    if (!m_home_team || !m_away_team || !m_scoreboard) return;

    std::cout << "First half is over." << std::endl;
    displayScoreboard(m_home_team->getName(),
                      m_away_team->getName(),
                      m_scoreboard);

    m_home_team->displayTeamStats();
    m_away_team->displayTeamStats();

    // swap possession for second half
    if (m_scoreboard->possession == "home") {
        m_scoreboard->possession = "away";
    } else {
        m_scoreboard->possession = "home";
    }
}

void Game::simulateEndgame()
{
    if (!m_home_team || !m_away_team || !m_scoreboard) return;

    std::cout << "Game is over." << std::endl;
    displayScoreboard(m_home_team->getName(),
                      m_away_team->getName(),
                      m_scoreboard);

    m_home_team->displayTeamStats();
    m_away_team->displayTeamStats();

    const std::string& homeName = m_home_team->getName();
    const std::string& awayName = m_away_team->getName();

    if (m_scoreboard->home_score > m_scoreboard->away_score) {
        std::cout << homeName << " win the game." << std::endl;
    } else if (m_scoreboard->home_score < m_scoreboard->away_score) {
        std::cout << awayName << " win the game." << std::endl;
    } else {
        std::cout << "The game ends in a tie." << std::endl;
    }
}

void Game::simulateGameDay(int seed)
{
    if (!m_home_team || !m_away_team || !m_scoreboard) return;

    simulatePregame(seed);

    Team* first =
        (m_scoreboard->possession == "home") ? m_home_team : m_away_team;
    std::string firstName = first->getName();

    std::cout << firstName << " have the possession" << std::endl;
    std::cout << "Possession" << std::endl;
    first->simulatePossession(m_scoreboard);

    simulateHalftime();

    Team* second =
        (m_scoreboard->possession == "home") ? m_home_team : m_away_team;
    std::string secondName = second->getName();

    std::cout << secondName << " have the possession" << std::endl;
    std::cout << "Possession" << std::endl;
    second->simulatePossession(m_scoreboard);

    simulateEndgame();
}

// write individual player stats out to CSV files
void Game::saveGameStats()
{
    if (m_home_team) {
        for (const Player& p : m_home_team->m_roster) {
            std::ofstream fout(
                statsFileName(m_home_team->m_name, p.m_jersey_number).c_str(),
                std::ios::app);

            fout << m_home_team->m_name << "@"
                 << p.m_name << ","
                 << p.m_game_stats.num_pass_attempts << ","
                 << p.m_game_stats.num_pass_completions << ","
                 << p.m_game_stats.num_rush_attempts << ","
                 << p.m_game_stats.num_touchdowns << ","
                 << p.m_game_stats.yards_passing << ","
                 << p.m_game_stats.yards_rushing
                 << "\n";
        }
    }

    if (m_away_team) {
        for (const Player& p : m_away_team->m_roster) {
            std::ofstream fout(
                statsFileName(m_away_team->m_name, p.m_jersey_number).c_str(),
                std::ios::app);

            fout << m_away_team->m_name << "@"
                 << p.m_name << ","
                 << p.m_game_stats.num_pass_attempts << ","
                 << p.m_game_stats.num_pass_completions << ","
                 << p.m_game_stats.num_rush_attempts << ","
                 << p.m_game_stats.num_touchdowns << ","
                 << p.m_game_stats.yards_passing << ","
                 << p.m_game_stats.yards_rushing
                 << "\n";
        }
    }
}

// ----- free helper -----

void displayScoreboard(const std::string& home_name,
                       const std::string& away_name,
                       const Scoreboard* scoreboard)
{
    if (!scoreboard) return;

    std::cout << "Score" << std::endl;
    std::cout << home_name << " : " << scoreboard->home_score << std::endl;
    std::cout << away_name << " : " << scoreboard->away_score << std::endl;
}



