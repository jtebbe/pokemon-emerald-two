#include "global.h"
#include "test/battle.h"
#include "battle_anim.h"
#include "sprite.h"

static void CheckCustomMoveAnimationFinished(void)
{
    static const u16 tags[] =
    {
        ANIM_TAG_SLASH, ANIM_TAG_IMPACT, ANIM_TAG_SPARKLE_3, ANIM_TAG_THIN_RING,
        ANIM_TAG_SPARK_2, ANIM_TAG_RAIN_DROPS, ANIM_TAG_ORBS, ANIM_TAG_IMPACT_2,
        ANIM_TAG_POWER_GEM, ANIM_TAG_METEOR, ANIM_TAG_EXPLOSION, ANIM_TAG_SMALL_BUBBLES,
        ANIM_TAG_WHIP_HIT, ANIM_TAG_SMALL_EMBER, ANIM_TAG_HORN_HIT, ANIM_TAG_FLAT_ROCK,
        ANIM_TAG_BLUE_RING_2, ANIM_TAG_BUBBLE, ANIM_TAG_CUT, ANIM_TAG_FINGER_2,
        ANIM_TAG_FLASH_CANNON_BALL, ANIM_TAG_FLYING_DIRT, ANIM_TAG_GOLD_RING, ANIM_TAG_GREEN_SPARKLE,
        ANIM_TAG_HANDS_AND_FEET, ANIM_TAG_ICE_CRYSTALS, ANIM_TAG_JAGGED_MUSIC_NOTE, ANIM_TAG_LEER,
        ANIM_TAG_MUD_SAND, ANIM_TAG_NEEDLE, ANIM_TAG_PINK_CLOUD, ANIM_TAG_POISON_BUBBLE,
        ANIM_TAG_ROCKS, ANIM_TAG_SHADOW_BALL, ANIM_TAG_SHARP_TEETH, ANIM_TAG_SPIDER_WEB,
        ANIM_TAG_STRING, ANIM_TAG_STUN_SPORE, ANIM_TAG_THOUGHT_BUBBLE, ANIM_TAG_WEB_THREAD,
        ANIM_TAG_WISP_FIRE, ANIM_TAG_WISP_ORB,
        ANIM_TAG_CIRCLE_OF_LIGHT, ANIM_TAG_SUNLIGHT, ANIM_TAG_YELLOW_STAR, ANIM_TAG_BLUE_STAR, ANIM_TAG_PINK_PETAL,
    };

    FORCE_MOVE_ANIM(FALSE);
    EXPECT(!gAnimScriptActive);
    EXPECT(!gBattleStruct->hauntingShrieksBgActive);
    EXPECT_EQ(gAnimVisualTaskCount, 0);
    EXPECT_EQ(gAnimSoundTaskCount, 0);
    for (u32 i = 0; i < ARRAY_COUNT(tags); i++)
    {
        EXPECT_EQ(IndexOfSpriteTileTag(tags[i]), 0xFF);
        EXPECT_EQ(IndexOfSpritePaletteTag(tags[i]), 0xFF);
    }
#if T_SHOULD_RUN_MOVE_ANIM
    EXPECT_EQ(gLoadFail, FALSE);
    EXPECT_EQ(gSpriteAllocs, 0);
#endif
}

SINGLE_BATTLE_TEST("Custom move animations finish and release their resources from either side")
{
    u32 move = MOVE_NONE;
    bool32 opponentUsesMove = FALSE;
    for (u32 j = 0; j < 2; j++) {
        for (u32 id = MOVE_RIBBON_SNAP; id <= MOVE_PIXIE_BARRAGE; id++) {
            PARAMETRIZE { move = id; opponentUsesMove = j; }
        }
        PARAMETRIZE { move = MOVE_SERRATED_SLICE; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_DAZZLING_DASH; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_CORRODE; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_MIND_CRUSH; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_HAUNTING_SHRIEKS; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_VOLTAIC_RUSH; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_STORM_SACRIFICE; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_SUNBLOOM; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_INFERNAL_FISTS; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_FRIGID_CLAWS; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_CREEPING_CUTS; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_AURA_PULSE; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_FIERCE_RUSHDOWN; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_DARK_IMITATION; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_SIMPLIFY; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_MUD_BATH; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_GEMSHOT; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_HARSH_ZEPHYR; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_METEORIC_WRATH; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_INVERSION; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_CLOTHESLINE; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_ANGSTY_SCREAM; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_VOID_BLAST; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_SAPPING_VINES; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_SOULTORCH_SWING; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_SEA_HORN; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_SUPERPOWER; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_VINE_WHIP; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_FLAME_WHEEL; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_HORN_ATTACK; opponentUsesMove = j; }
        PARAMETRIZE { move = MOVE_POWER_GEM; opponentUsesMove = j; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN {
            if (opponentUsesMove) { MOVE(opponent, move); MOVE(player, move == MOVE_DARK_IMITATION ? MOVE_TACKLE : MOVE_CELEBRATE); }
            else { MOVE(player, move); MOVE(opponent, move == MOVE_DARK_IMITATION ? MOVE_TACKLE : MOVE_CELEBRATE); }
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, opponentUsesMove ? opponent : player);
    } THEN {
        CheckCustomMoveAnimationFinished();
    }
}

DOUBLE_BATTLE_TEST("Custom move animation - spread attacks finish on both sides with one or two affected foes")
{
    u32 move = MOVE_NONE;
    bool32 opponentUsesMove = FALSE;
    u32 protect = 0;
    for (u32 side = 0; side < 2; side++) {
        for (u32 blocked = 0; blocked < 3; blocked++) {
            for (u32 id = MOVE_STAMPEDE; id <= MOVE_SNOWBALL_BARRAGE; id++) {
                PARAMETRIZE { move = id; opponentUsesMove = side; protect = blocked; }
            }
            PARAMETRIZE { move = MOVE_GEMSHOT; opponentUsesMove = side; protect = blocked; }
            PARAMETRIZE { move = MOVE_PIXIE_BARRAGE; opponentUsesMove = side; protect = blocked; }
            PARAMETRIZE { move = MOVE_HARSH_ZEPHYR; opponentUsesMove = side; protect = blocked; }
        }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); Speed(50); }
        PLAYER(SPECIES_WYNAUT) { HP(9999); MaxHP(9999); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); Speed(50); }
        OPPONENT(SPECIES_WYNAUT) { HP(9999); MaxHP(9999); Speed(100); }
    } WHEN {
        TURN {
            MOVE(playerRight, opponentUsesMove && protect == 2 ? MOVE_PROTECT : MOVE_TAILWIND);
            MOVE(opponentRight, !opponentUsesMove && protect == 2 ? MOVE_PROTECT : MOVE_TAILWIND);
            if (opponentUsesMove) {
                MOVE(opponentLeft, move, target: playerLeft);
                if (protect == 1) { MOVE(playerLeft, MOVE_PROTECT); }
            } else {
                MOVE(playerLeft, move, target: opponentLeft);
                if (protect == 1) { MOVE(opponentLeft, MOVE_PROTECT); }
            }
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, opponentUsesMove ? opponentLeft : playerLeft);
    } THEN {
        CheckCustomMoveAnimationFinished();
    }
}

SINGLE_BATTLE_TEST("Custom move animation - Haunting Shrieks restores its dark background after a full volley or an early knockout")
{
    u32 hp;
    PARAMETRIZE { hp = 9999; }
    PARAMETRIZE { hp = 1; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_GASTLY) { HP(0); }
        PLAYER(SPECIES_SHUPPET) { HP(0); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(hp); MaxHP(9999); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_HAUNTING_SHRIEKS); if (hp == 1) { SEND_OUT(opponent, 1); } }
    } SCENE {
        for (u32 j = 0; j < (hp == 1 ? 1 : 3); j++) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_HAUNTING_SHRIEKS, player);
            HP_BAR(opponent);
        }
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HAUNTING_SHRIEKS_END, player);
    } THEN {
        CheckCustomMoveAnimationFinished();
    }
}

SINGLE_BATTLE_TEST("Custom move animation - Meteoric Wrath impact animation releases resources from either side after switching")
{
    bool32 opponentUsesMove;
    PARAMETRIZE { opponentUsesMove = FALSE; }
    PARAMETRIZE { opponentUsesMove = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN {
            if (opponentUsesMove) { MOVE(opponent, MOVE_METEORIC_WRATH); }
            else { MOVE(player, MOVE_METEORIC_WRATH); }
        }
        TURN { SWITCH(player, 1); SWITCH(opponent, 1); }
        TURN { SEND_OUT(player, 0); SEND_OUT(opponent, 0); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_METEORIC_WRATH_IMPACT, opponentUsesMove ? opponent : player);
    } THEN {
        CheckCustomMoveAnimationFinished();
    }
}

DOUBLE_BATTLE_TEST("Custom move animation - Meteoric Wrath impact animation finishes with four active battlers")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponentRight, MOVE_METEORIC_WRATH); }
        TURN {}
        TURN {}
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_METEORIC_WRATH_IMPACT, opponentRight);
    } THEN {
        CheckCustomMoveAnimationFinished();
    }
}
