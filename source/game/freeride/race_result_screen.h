#pragma once

#include "flash/flash_player.h"

#include <string>
#include <vector>

class Renderer2D;

// The pages after a championship or cup race: the retail RESULTS.vmf, the 'solo' challenge part of it
// (docs/re/race_inventory_mac.md 4) [DATA: the movie's own scripts]:
//
//   results -> score            the place (or medal), the time / points / average, the prize
//           -> challenge_rank   the race's table   (arrays/results, the movie asks for it with "rcha")
//           -> contest_rank     the championship's points table (arrays/contest, "rcon"); a cup has none
//           -> champ_reward     the message and the prize of a finished championship (the game jumps there)
//           -> end_menu         Next / Retry, or Retry / Quit after a lost cup race (/:LooseCup)
//   failed                      no result to rank (a target missed, a gate missed, out of time): A retries, B leaves
//
// The movie answers with FSCommands: "rest" retry, "quit" with /:BtValid 'next' or 'quit', "gofr" (go to the free
// ride) from the failed page. It asks "are you sure" through DBXO, which the port answers with yes [INF].
class RaceResultScreen {
public:
    enum class eChoice { None, Next, Retry, Quit };

    struct Row {
        std::string Name;
        std::string Car;
        std::string Value; // the time, the points ...
        bool bPlayer = false;
    };
    struct Info {
        std::string Title;            // the race's name
        std::string Kind;             // "timeAttack", "race", "speedtrap", "speed" (the movie's names)
        bool bFailed = false;         // the 'failed' page
        std::string Message;          // failed: why
        int32_t Place = 1;            // 1 .. 8
        std::string Score, Best;
        std::string Money;            // the prize ("$12,000")
        std::vector<Row> RaceRows;    // best first
        std::vector<Row> ContestRows; // Value: the points
        std::string ContestIcon;      // "asphalt", "dirt_h", "cup" ... (ChampionshipFamily)
        std::string ContestNumber;    // the class digit on the icon
        bool bCup = false;
        bool bLostCup = false;        // a cup race that was not won: Retry / Quit
        bool bCanRetry = false;
        std::string RewardMessage, RewardMoney; // not empty: the champ_reward page
    };

    void unload();
    inline bool isOpen() const { return bOpen; }
    bool open( const Info &newInfo ); // false without RESULTS.vmf
    void close();
    void tick( float deltaTime );
    void draw( Renderer2D &renderer );
    eChoice takeChoice(); // one shot

private:
    bool load();
    void onCommand( const std::string &command );
    void fillTable( const char *pClip, const std::vector<Row> &rows );

    FlashPlayer player;
    Info info;
    bool bOpen = false;
    bool bAnswer = false;      // a yes / no question waits for its answer
    bool bRewardShown = false;
    eChoice choice = eChoice::None;
    float stickRepeat = 0.0f;
    float autoPress = 0.0f;
};
