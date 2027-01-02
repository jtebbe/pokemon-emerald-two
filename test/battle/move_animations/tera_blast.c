#include "global.h"
#include "test/battle.h"
#include "battle_anim.h"
#include "random.h"
#include "sprite.h"
#include "task.h"

extern void AnimTask_ScaleMonAndRestore(u8 taskId);

// Victory animations temporarily borrow the fields used by the faint animation.
static void ExpectBattlerSpriteRestored(u32 position, u16 species)
{
    u32 battler = GetBattlerAtPosition(position);
    u32 spriteId = gBattlerSpriteIds[battler];

    EXPECT(spriteId < MAX_SPRITES);
    EXPECT(gSprites[spriteId].inUse);
    EXPECT_EQ(gSprites[spriteId].data[0], battler);
    EXPECT_EQ(gSprites[spriteId].data[2], species);
}

DOUBLE_BATTLE_TEST("Tera Blast selects a valid Normal-type beam orb animation before Porygon2 Terastallizes")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_PORYGON2) { Ability(ABILITY_DOWNLOAD); TeraType(TYPE_FAIRY); }
        OPPONENT(SPECIES_DONDOZO);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_TERA_BLAST, target: playerRight); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TERA_BLAST, opponentLeft, playerRight);
        HP_BAR(playerRight);
    } THEN {
        struct Sprite orb = {0};
        rng_value_t previous = gRng2Value;

        FORCE_MOVE_ANIM(FALSE);
        // This seed used to select index 7, past the seven big orb animations.
        SeedRng2(13);
        gBattleAnimAttacker = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        gBattleAnimTarget = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
        AnimHyperBeamOrb(&orb);
        gRng2Value = previous;
        EXPECT_LT(orb.animNum, 7);
        EXPECT_EQ(gAnimVisualTaskCount, 0);
    }
}

DOUBLE_BATTLE_TEST("Tera Blast completes for Wyatt's Fairy Porygon2 on Route 113")
{
    bool32 right, fast;
    for (u32 i = 0; i < 4; i++)
        PARAMETRIZE { right = i & 1; fast = i >> 1; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        Environment(BATTLE_ENVIRONMENT_SAND);
        gSaveBlock2Ptr->optionsBattleSpeed = fast;
        PLAYER(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
        PLAYER(SPECIES_WYNAUT) { HP(9999); MaxHP(9999); }
        OPPONENT(SPECIES_PORYGON2) { Ability(ABILITY_DOWNLOAD); TeraType(TYPE_FAIRY); Item(ITEM_MENTAL_HERB); }
        OPPONENT(SPECIES_DONDOZO) { Ability(ABILITY_OBLIVIOUS); Item(ITEM_LEFTOVERS); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_TERA_BLAST, gimmick: GIMMICK_TERA, target: right ? playerRight : playerLeft); }
        TURN { MOVE(opponentLeft, MOVE_TERA_BLAST, target: right ? playerLeft : playerRight); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_TERA_CHARGE, opponentLeft);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_TERA_ACTIVATE, opponentLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TERA_BLAST, opponentLeft, right ? playerRight : playerLeft);
        HP_BAR(right ? playerRight : playerLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TERA_BLAST, opponentLeft, right ? playerLeft : playerRight);
        HP_BAR(right ? playerLeft : playerRight);
    } THEN {
        static const u16 tags[] = {
            ANIM_TAG_TERA_CRYSTAL, ANIM_TAG_TERA_SHATTER, ANIM_TAG_TERA_SYMBOL,
            ANIM_TAG_PINK_HEART, ANIM_TAG_RED_HEART, ANIM_TAG_EXPLOSION,
        };

        FORCE_MOVE_ANIM(FALSE);
        // Tera activation is the last general animation and takes no argument.
        EXPECT_EQ(gBattleSpritesDataPtr->animationData->animArg, 0);
        EXPECT(!gAnimScriptActive);
        EXPECT_EQ(gAnimVisualTaskCount, 0);
        EXPECT_EQ(gAnimSoundTaskCount, 0);
        for (u32 i = 0; i < ARRAY_COUNT(tags); i++)
        {
            EXPECT_EQ(IndexOfSpriteTileTag(tags[i]), 0xFF);
            EXPECT_EQ(IndexOfSpritePaletteTag(tags[i]), 0xFF);
        }
    }
}

DOUBLE_BATTLE_TEST("Tera Blast retargets after Dondozo knocks out the selected target in Trick Room")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        Environment(BATTLE_ENVIRONMENT_SAND);
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
        PLAYER(SPECIES_WYNAUT) { HP(9999); MaxHP(9999); Speed(110); }
        OPPONENT(SPECIES_PORYGON2) { Ability(ABILITY_DOWNLOAD); TeraType(TYPE_FAIRY); Speed(60); }
        OPPONENT(SPECIES_DONDOZO) { Ability(ABILITY_OBLIVIOUS); Speed(35); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_TRICK_ROOM); }
        TURN {
            MOVE(opponentRight, MOVE_LIQUIDATION, target: playerLeft);
            MOVE(opponentLeft, MOVE_TERA_BLAST, gimmick: GIMMICK_TERA, target: playerLeft);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRICK_ROOM, opponentLeft);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_TERA_ACTIVATE, opponentLeft);
        MESSAGE("Wobbuffet fainted!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TERA_BLAST, opponentLeft, playerRight);
        HP_BAR(playerRight);
    } THEN {
        FORCE_MOVE_ANIM(FALSE);
        EXPECT(!gAnimScriptActive);
        EXPECT_EQ(gAnimVisualTaskCount, 0);
        EXPECT_EQ((u32)gBattleStruct->battlerKOAnimsRunning, 0);
        ExpectBattlerSpriteRestored(B_POSITION_OPPONENT_LEFT, SPECIES_PORYGON2);
        ExpectBattlerSpriteRestored(B_POSITION_OPPONENT_RIGHT, SPECIES_DONDOZO);
    }
}

DOUBLE_BATTLE_TEST("Tera Blast can knock out a target and Porygon2 can faint safely on the next turn")
{
    bool32 fast;
    PARAMETRIZE { fast = FALSE; }
    PARAMETRIZE { fast = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        Environment(BATTLE_ENVIRONMENT_SAND);
        gSaveBlock2Ptr->optionsBattleSpeed = fast;
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_PORYGON2) { HP(1); Ability(ABILITY_DOWNLOAD); TeraType(TYPE_FAIRY); }
        OPPONENT(SPECIES_DONDOZO) { Ability(ABILITY_OBLIVIOUS); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_TERA_BLAST, gimmick: GIMMICK_TERA, target: playerLeft); }
        TURN { MOVE(playerRight, MOVE_FLASH_CANNON, target: opponentLeft); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_TERA_ACTIVATE, opponentLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TERA_BLAST, opponentLeft, playerLeft);
        MESSAGE("Wobbuffet fainted!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_FLASH_CANNON, playerRight, opponentLeft);
        MESSAGE("The opposing Porygon2 fainted!");
    } THEN {
        FORCE_MOVE_ANIM(FALSE);
        EXPECT_EQ((u32)gBattleStruct->battlerKOAnimsRunning, 0);
        ExpectBattlerSpriteRestored(B_POSITION_PLAYER_RIGHT, SPECIES_WYNAUT);
        ExpectBattlerSpriteRestored(B_POSITION_OPPONENT_RIGHT, SPECIES_DONDOZO);
    }
}

TEST("Tera Blast skips scaling when the target sprite is missing")
{
    static const u8 spriteIds[] = { SPRITE_NONE, MAX_SPRITES, 0 };
    u8 previousTarget = gBattleAnimTarget;
    u8 previousSpriteId = gBattlerSpriteIds[B_POSITION_PLAYER_LEFT];
    s16 previousSelector = gBattleAnimArgs[3];

    ResetSpriteData();
    gBattleAnimTarget = B_POSITION_PLAYER_LEFT;
    gBattleAnimArgs[3] = ANIM_TARGET;
    for (u32 i = 0; i < ARRAY_COUNT(spriteIds); i++)
    {
        u8 taskId = CreateTask(TaskDummy, 0);
        gAnimVisualTaskCount = 1;
        gBattlerSpriteIds[gBattleAnimTarget] = spriteIds[i];

        AnimTask_ScaleMonAndRestore(taskId);

        EXPECT(!gTasks[taskId].isActive);
        EXPECT_EQ(gAnimVisualTaskCount, 0);
    }
    gBattleAnimArgs[3] = previousSelector;
    gBattlerSpriteIds[gBattleAnimTarget] = previousSpriteId;
    gBattleAnimTarget = previousTarget;
}
