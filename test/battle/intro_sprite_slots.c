#include "global.h"
#include "test/battle.h"
#include "sprite.h"

AI_DOUBLE_BATTLE_TEST("Edward's opening send-out fits in the sprite pool")
{
    u8 textSpeed = OPTIONS_TEXT_SPEED_FAST;
    PARAMETRIZE { textSpeed = OPTIONS_TEXT_SPEED_FAST; }
    PARAMETRIZE { textSpeed = OPTIONS_TEXT_SPEED_INSTANT; }
    GIVEN {
        FORCE_MOVE_ANIM(TRUE);
        gBattleTestRunnerState->data.fixture.textSpeed = textSpeed;
        gBattleTestRunnerState->data.fixture.battleFlags |= BATTLE_TYPE_DOUBLE_TESTING;
        PLAYER(SPECIES_WOBBUFFET) { Level(5); }
        PLAYER(SPECIES_WOBBUFFET) { Level(5); }
        OPPONENT(SPECIES_ELECTRODE) { Level(100); Ball(BALL_MASTER); Item(ITEM_APEX_METEORITE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_LANDORUS_THERIAN) { Level(100); Ball(BALL_LUXURY); Ability(ABILITY_INTIMIDATE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MAROWAK_ALOLA) { Level(100); }
    } WHEN {
        TURN { EXPECT_MOVE(opponentLeft, MOVE_CELEBRATE); EXPECT_MOVE(opponentRight, MOVE_CELEBRATE); }
    } THEN {
        u32 count = 0;
        for (u32 i = 0; i < MAX_SPRITES; i++)
            count += gSprites[i].inUse;
        EXPECT_LT(count, MAX_SPRITES);
        FORCE_MOVE_ANIM(FALSE);
    }
}
