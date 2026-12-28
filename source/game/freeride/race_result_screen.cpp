#include "shared.h"
#include "race_result_screen.h"

#include "flash/flash_localization.h"
#include "flash/gs_flash.h"
#include "game/flash_mouse.h"
#include "input/gs_input.h"
#include "system/cmd_line.h"

namespace {
constexpr uint32_t kEndMenuFrame = 692; // the root's label 'end_menu' [DATA]
constexpr int32_t kTableLines = 8;
} // namespace

bool RaceResultScreen::load() {
    if ( player.isLoaded() ) {
        return true;
    }
    FlashMovie *pMovie = gpFlash != nullptr ? gpFlash->getMovie( "results" ) : nullptr;
    if ( pMovie == nullptr || !player.load( pMovie ) ) {
        OTDU_LOG_WARN( "RaceResultScreen: RESULTS.vmf (FrontEnd/HiRes/results.bnk) not available\n" );
        return false;
    }
    player.setVariableNumber( "/:WhatPlatform", 1.0 ); // PC: the button glyphs
    player.setEnterFrameHandlers( true );              // LoopRaceOver() waits in an onEnterFrame
    player.setFSCommandCallback( [this]( const std::string &command, const std::string & ) { onCommand( command ); } );
    ApplyFlashLocalization( player );
    player.tick( 0.0f );
    return true;
}

void RaceResultScreen::unload() {
    bOpen = false;
    player.unload();
}

void RaceResultScreen::onCommand( const std::string &command ) {
    if ( CmdLine::HasArg( "-loglicenses" ) ) {
        OTDU_LOG_INFO( "RaceResultScreen: FSCommand '%s' (BtValid '%s')\n", command.c_str(),
                       player.getVariable( "/:BtValid" ).c_str() );
    }
    if ( command == "sbdd" ) {
        ApplyFlashLocalization( player );
    } else if ( !bOpen ) {
        return;
    } else if ( command == "dbxo" ) {
        bAnswer = true;
    } else if ( command == "rest" ) {
        choice = eChoice::Retry;
    } else if ( command == "gofr" ) {
        choice = eChoice::Quit;
    } else if ( command == "quit" ) {
        choice = player.getVariable( "/:BtValid" ) == "next" ? eChoice::Next : eChoice::Quit;
    }
}

bool RaceResultScreen::open( const Info &newInfo ) {
    if ( !load() ) {
        return false;
    }
    info = newInfo;
    choice = eChoice::None;
    bAnswer = false;
    bRewardShown = false;
    stickRepeat = 0.0f;
    autoPress = 0.0f;
    // What the pages read [DATA: the movie's scripts and edit texts].
    player.setVariable( "/:fake", "" );
    player.setVariable( "/:WhatChaType", "solo" );
    player.setVariable( "/:whatcha", info.Kind );
    player.setVariable( "/:ChallengeName", info.Title );
    player.setVariableNumber( "/:IsRaceOver", 1.0 );
    player.setVariableBool( "/:IsTraining", false );
    player.setVariableBool( "/:InterClub", false );
    player.setVariableBool( "/:IsCup", info.bCup );
    player.setVariableBool( "/:LooseCup", info.bLostCup );
    player.setVariableBool( "/:IsPenalty", false );
    player.setVariableBool( "/:IsCupReward", false );
    player.setVariableBool( "/:GME_RefTime", false );
    player.setVariableBool( "/:ScoreSeen", false );
    player.setVariableBool( "/:Input", false );
    player.setVariableNumber( "/:IsRetry", info.bCanRetry ? 1.0 : 0.0 );
    player.setVariableNumber( "/:IsRankings", 0.0 ); // the online world ranking
    player.setVariableNumber( "/:LockReplay", 1.0 ); // no replays in the port
    // The medal / place cart: 1 .. 3 the medals, 0 the number with its suffix.
    player.setVariableNumber( "/:WhatCup", info.Place <= 3 ? info.Place : 0 );
    player.setVariable( "/:PlayerRanking", std::to_string( info.Place ) );
    player.setVariable( "/:Exposant", info.Place == 1 ? "st" : info.Place == 2 ? "nd" : info.Place == 3 ? "rd" : "th" );
    player.setVariable( "/:final_score", info.Score );
    player.setVariable( "/:player_record", info.Best );
    player.setVariable( "/:MoneyTransfert", info.Money );
    player.setVariable( "/:Championship_icon", info.ContestIcon );
    player.setVariable( "/:Championship_num", info.ContestNumber );
    player.setVariable( "/:champ_reward_message", info.RewardMessage );
    player.setVariable( "/:champ_reward_money", info.RewardMoney );
    if ( info.bFailed && !info.Message.empty() ) {
        player.setVariable( "/:m_EventFailed", info.Message );
    }
    player.gotoLabel( "/", info.bFailed ? "failed" : "results", true, true );
    bOpen = true;
    OTDU_LOG_INFO( "RaceResultScreen: '%s' %s, place %d, score %s, %zu / %zu row(s)%s%s\n", info.Title.c_str(),
                   info.bFailed ? info.Message.c_str() : "ranked", info.Place, info.Score.c_str(), info.RaceRows.size(),
                   info.ContestRows.size(), info.RewardMessage.empty() ? "" : ", reward: ", info.RewardMessage.c_str() );
    return true;
}

void RaceResultScreen::close() {
    if ( bOpen && player.isLoaded() ) {
        player.gotoLabel( "/", "init", false );
    }
    bOpen = false;
}

RaceResultScreen::eChoice RaceResultScreen::takeChoice() {
    const eChoice taken = choice;
    choice = eChoice::None;
    return taken;
}

// The table's lines hold their own texts (content: pos, player_name, player_car_name, score; isplayer lights the line).
// The movie opens all eight, so the unused ones are hidden.
void RaceResultScreen::fillTable( const char *pClip, const std::vector<Row> &rows ) {
    if ( player.findClip( pClip ) == nullptr ) {
        return;
    }
    for ( int32_t n = 0; n < kTableLines; n++ ) {
        const std::string number = std::to_string( n + 1 );
        const std::string line = std::string( pClip ) + "/line" + number;
        const bool bUsed = n < static_cast<int32_t>( rows.size() );
        player.setClipVisible( line, bUsed );
        if ( !bUsed ) {
            player.setClipVisible( std::string( pClip ) + "/bkgd" + number, false );
            continue;
        }
        const Row &row = rows[static_cast<size_t>( n )];
        const std::string content = line + "/content:";
        player.setVariable( content + "pos", number );
        player.setVariable( content + "player_name", row.Name );
        player.setVariable( content + "player_car_name", row.Car );
        player.setVariable( content + "score", row.Value );
        player.setVariableNumber( content + "isplayer", row.bPlayer ? 1.0 : 0.0 );
    }
}

void RaceResultScreen::tick( float deltaTime ) {
    if ( !bOpen ) {
        return;
    }
    static const struct {
        eInputAction Action;
        uint8_t SwfKey;
    } kKeys[] = {
        { eInputAction::IA_MenuUp, 14 },   { eInputAction::IA_MenuDown, 15 },      { eInputAction::IA_MenuLeft, 1 },
        { eInputAction::IA_MenuRight, 2 }, { eInputAction::IA_MenuValidate, 13 }, { eInputAction::IA_MenuBack, 8 },
    };
    for ( const auto &key : kKeys ) {
        if ( gpInput->wasPressed( key.Action ) ) {
            player.sendKey( key.SwfKey );
        }
    }
    SendMouse( player ); // the prompt bar and the menu lines have their own handlers [DATA]
    const float stickY = gpInput->getLeftStickY();
    stickRepeat = std::fabs( stickY ) > 0.6f ? Max( 0.0f, stickRepeat - deltaTime ) : 0.0f;
    if ( std::fabs( stickY ) > 0.6f && stickRepeat <= 0.0f ) {
        player.sendKey( stickY < 0.0f ? 14 : 15 );
        stickRepeat = 0.3f;
    }
    // -autoresults [s] (test): OK every few seconds, through the pages to the menu's first line.
    if ( CmdLine::HasArg( "-autoresults" ) ) {
        autoPress += deltaTime;
        if ( autoPress > static_cast<float>( Max( 1, CmdLine::GetArgInt( "-autoresults", 3 ) ) ) ) {
            autoPress = 0.0f;
            player.sendKey( 13 );
        }
    }
    player.tick( deltaTime );
    if ( bAnswer ) {
        bAnswer = false;
        player.setVariable( "/:PlayerAnswer", "a" );
        player.invoke( "/", "DialogBox", {} );
    }
    if ( !info.RewardMessage.empty() && !bRewardShown && player.getRoot()->CurrentFrame >= kEndMenuFrame &&
         player.getRoot()->CurrentFrame < kEndMenuFrame + 5 ) {
        bRewardShown = true;
        player.gotoLabel( "/", "champ_reward", true, true );
    }
    fillTable( "/arrays/results", info.RaceRows );
    fillTable( "/arrays/contest", info.ContestRows );
}

void RaceResultScreen::draw( Renderer2D &renderer ) {
    if ( bOpen && player.isLoaded() ) {
        player.draw( renderer );
    }
}
