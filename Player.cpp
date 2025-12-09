#include "Player.h"
#include <iostream>

// ----- Player implementation -----

Player::Player() = default;

Player::Player(std::string name,
               PlayerPosition position,
               std::string team_name,
               int jersey_number,
               int rating)
    : m_name(std::move(name)),
      m_position(position),
      m_team_name(std::move(team_name)),
      m_jersey_number(jersey_number),
      m_rating(rating),
      m_game_stats{} {}

// this == QB, receiver is WR/TE
bool Player::execPassingPlay(Player* receiver,
                             Scoreboard* scoreboard,
                             int seed)
{
    if (!receiver || !scoreboard) {
        return false;
    }

    // QB attempts a pass
    m_game_stats.num_pass_attempts++;

    // success chance based on QB + receiver ratings
    double p = (m_rating + receiver->m_rating) / 300.0;
    if (p < 0.0) p = 0.0;
    if (p > 1.0) p = 1.0;

    bool ok = observeBernoulli(p, seed);
    if (ok) {
        m_game_stats.num_pass_completions++;

        int yards = observeUniformInt(1, 10, seed + 7);
        m_game_stats.yards_passing      += yards;
        receiver->m_game_stats.yards_passing += yards;

        scoreboard->yards_to_go -= yards;

        if (scoreboard->yards_to_go <= 0) {
            m_game_stats.num_touchdowns++;
            receiver->m_game_stats.num_touchdowns++;

            if (scoreboard->possession == "home") {
                scoreboard->home_score += 6;
            } else {
                scoreboard->away_score += 6;
            }

            std::cout << "Touchdown scored." << std::endl;
            return true;
        }
    } else {
        std::cout << "Passing play is NOT successful." << std::endl;
    }

    return false;
}

// this == QB, back is RB
bool Player::execRushingPlay(Player* back,
                             Scoreboard* scoreboard,
                             int seed)
{
    if (!back || !scoreboard) {
        return false;
    }

    // RB attempts a rush
    back->m_game_stats.num_rush_attempts++;

    // success chance based on QB + RB ratings
    double p = (m_rating + back->m_rating) / 300.0;
    if (p < 0.0) p = 0.0;
    if (p > 1.0) p = 1.0;

    bool ok = observeBernoulli(p, seed);
    if (ok) {
        int yards = observeUniformInt(1, 5, seed + 11);

        back->m_game_stats.yards_rushing += yards;
        scoreboard->yards_to_go          -= yards;

        if (scoreboard->yards_to_go <= 0) {
            back->m_game_stats.num_touchdowns++;

            if (scoreboard->possession == "home") {
                scoreboard->home_score += 6;
            } else {
                scoreboard->away_score += 6;
            }

            std::cout << "Touchdown scored." << std::endl;
            return true;
        }
    } else {
        std::cout << "Rushing play is NOT successful." << std::endl;
    }

    return false;
}
