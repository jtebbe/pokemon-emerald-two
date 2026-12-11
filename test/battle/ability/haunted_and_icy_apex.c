#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_util.h"
#include "battle_ai_main.h"
#include "battle_script_commands.h"

SINGLE_BATTLE_TEST("Haunted and icy Apex assignments require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_SHUPPET; ability = ABILITY_MASTER_PUPPETRY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_BANETTE; ability = ABILITY_MASTER_PUPPETRY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_BANETTE_MEGA; ability = ABILITY_MASTER_PUPPETRY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_DUSKULL; ability = ABILITY_SOUL_STRIKES; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_DUSCLOPS; ability = ABILITY_SOUL_STRIKES; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_DUSKNOIR; ability = ABILITY_SOUL_STRIKES; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_TROPIUS; ability = ABILITY_TALLY_ME_BANANA; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CHINGLING; ability = ABILITY_BELLS_OF_DEATH; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CHIMECHO; ability = ABILITY_BELLS_OF_DEATH; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ABSOL; ability = ABILITY_CALAMITY_HERALD; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SNORUNT; ability = ABILITY_SHIVERING_MESS; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GLALIE; ability = ABILITY_FRIGID_FACE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GLALIE_MEGA; ability = ABILITY_FRIGID_FACE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SPHEAL; ability = ABILITY_RUBBER_BLUBBER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SEALEO; ability = ABILITY_RUBBER_BLUBBER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_WALREIN; ability = ABILITY_RUBBER_BLUBBER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN { PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

DOUBLE_BATTLE_TEST("Master Puppetry redirects a queued opposing move into its partner and pays HP once")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(90); }
        PLAYER(SPECIES_BANETTE) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); Speed(80); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(70); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(60); HP(800); MaxHP(800); }
    } WHEN {
        TURN { SWITCH(playerLeft, 2); MOVE(opponentLeft, MOVE_WATER_GUN, target: playerRight); }
        TURN { SWITCH(playerLeft, 0); }
        TURN { SWITCH(playerLeft, 2); MOVE(opponentLeft, MOVE_WATER_GUN, target: playerRight); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_MASTER_PUPPETRY);
        HP_BAR(playerLeft, hp: 400);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, opponentLeft);
        HP_BAR(opponentRight);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, opponentLeft);
        HP_BAR(playerRight);
    } THEN { EXPECT_EQ(playerLeft->hp, 400); EXPECT(GetBattlerPartyState(B_BATTLER_0)->masterPuppetryUsed); }
}

DOUBLE_BATTLE_TEST("Master Puppetry spends no HP or once-per-battle use when retargeting fails")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_SURF; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        PLAYER(SPECIES_BANETTE) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { SWITCH(playerLeft, 2); MOVE(opponentLeft, move); } }
    SCENE { NOT ABILITY_POPUP(playerLeft, ABILITY_MASTER_PUPPETRY); }
    THEN { EXPECT(!GetBattlerPartyState(B_BATTLER_0)->masterPuppetryUsed); }
}

DOUBLE_BATTLE_TEST("Master Puppetry initial redirection lasts one turn without consuming its once-per-battle use")
{
    GIVEN {
        PLAYER(SPECIES_BANETTE) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); }
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_WATER_GUN, target: playerRight); }
        TURN { MOVE(opponentLeft, MOVE_WATER_GUN, target: playerRight); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_MASTER_PUPPETRY);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, opponentLeft);
        HP_BAR(playerLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, opponentLeft);
        HP_BAR(playerRight);
    } THEN { EXPECT(!GetBattlerPartyState(B_BATTLER_0)->masterPuppetryUsed); }
}

SINGLE_BATTLE_TEST("Soul Strikes always crits through Protect and reduces final damage by one quarter", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN { PLAYER(SPECIES_DUSKNOIR) { Item(item); Ability(ABILITY_PRESSURE); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { if (item == ITEM_NONE) MOVE(player, MOVE_WATER_GUN, criticalHit: TRUE); else { MOVE(player, MOVE_WATER_GUN); MOVE(opponent, MOVE_PROTECT); } } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); MESSAGE("A critical hit!"); }
    FINALLY { EXPECT_EQ(results[1].damage, max(1, results[0].damage * 3 / 4)); }
}

SINGLE_BATTLE_TEST("Soul Strikes still respects Battle Armor")
{
    GIVEN { PLAYER(SPECIES_DUSKNOIR) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); } }
    WHEN { TURN { MOVE(player, MOVE_WATER_GUN); } }
    SCENE { NOT MESSAGE("A critical hit!"); }
}

SINGLE_BATTLE_TEST("Soul Strikes does not let status moves bypass Protect")
{
    GIVEN { PLAYER(SPECIES_DUSKNOIR) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_WILL_O_WISP); MOVE(opponent, MOVE_PROTECT); } }
    THEN { EXPECT_EQ(opponent->status1, STATUS1_NONE); }
}

SINGLE_BATTLE_TEST("Tally Me Banana caps at three and heals distinct benched allies with lowest HP percentages")
{
    GIVEN {
        PLAYER(SPECIES_TROPIUS) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(100); MaxHP(1000); }
        PLAYER(SPECIES_WYNAUT) { HP(50); MaxHP(100); }
        PLAYER(SPECIES_ABRA) { HP(600); MaxHP(1000); }
        PLAYER(SPECIES_KADABRA) { HP(700); MaxHP(1000); }
        PLAYER(SPECIES_ALAKAZAM);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {} TURN {} TURN {} TURN {}
        TURN { SWITCH(player, 5); }
    } SCENE {
        MESSAGE("Tropius grew another banana!");
        MESSAGE("Tropius grew another banana!");
        MESSAGE("Tropius grew another banana!");
        MESSAGE("Wobbuffet, Wynaut, and Abra were healed by Tropius's bananas!");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HP), 600);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_HP), 100);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][3], MON_DATA_HP), 1000);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][4], MON_DATA_HP), 700);
        EXPECT_EQ(gBattleStruct->bananaCount[B_BATTLER_0], 0);
    }
}

SINGLE_BATTLE_TEST("Tally Me Banana does not heal allies when its holder faints")
{
    GIVEN { PLAYER(SPECIES_TROPIUS) { Item(ITEM_APEX_METEORITE); HP(1); } PLAYER(SPECIES_WOBBUFFET) { HP(1); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} TURN { MOVE(opponent, MOVE_DRAGON_RAGE); SEND_OUT(player, 1); } }
    THEN { EXPECT_EQ(player->hp, 1); }
}

DOUBLE_BATTLE_TEST("Bells of Death uses Perish Song on entry and retains normal sound immunity")
{
    GIVEN {
        PLAYER(SPECIES_CHIMECHO) { Item(ITEM_APEX_METEORITE); MovesWithPP({MOVE_PERISH_SONG, 3}, {MOVE_CELEBRATE, 10}); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_SOUNDPROOF); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_BELLS_OF_DEATH); ANIMATION(ANIM_TYPE_MOVE, MOVE_PERISH_SONG, playerLeft); MESSAGE("All Pokémon that heard the song\nwill faint in three turns!"); }
    THEN {
        EXPECT(playerLeft->volatiles.perishSong); EXPECT(playerRight->volatiles.perishSong);
        EXPECT(!opponentLeft->volatiles.perishSong); EXPECT(opponentRight->volatiles.perishSong);
        EXPECT_EQ(playerLeft->pp[0], 3);
    }
}

DOUBLE_BATTLE_TEST("Calamity Herald uses Meteoric Wrath's two-turn pipeline and unconditionally KOs the whole field")
{
    GIVEN {
        PLAYER(SPECIES_ABSOL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_WONDER_GUARD); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_PURE_BLISS); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MAGIC_GUARD); }
    } WHEN {
        TURN {}
        TURN { MOVE(playerRight, MOVE_SUBSTITUTE); }
        TURN { MOVE(playerLeft, MOVE_PROTECT); MOVE(opponentRight, MOVE_FLY, target: playerLeft); }
    } SCENE { MESSAGE("A devastating meteor is approaching!"); MESSAGE("The meteor crashed into the battlefield!"); }
    THEN { EXPECT_EQ(playerLeft->hp, 0); EXPECT_EQ(playerRight->hp, 0); EXPECT_EQ(opponentLeft->hp, 0); EXPECT_EQ(opponentRight->hp, 0); }
}

DOUBLE_BATTLE_TEST("Shivering Mess frostbites itself allies and opponents including Ice types")
{
    GIVEN {
        PLAYER(SPECIES_SNORUNT) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_GLALIE) { Ability(ABILITY_INNER_FOCUS); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MAGMA_ARMOR); }
    } WHEN { TURN {} }
    THEN {
        EXPECT(playerLeft->status1 & STATUS1_FROSTBITE); EXPECT(playerRight->status1 & STATUS1_FROSTBITE);
        EXPECT(opponentLeft->status1 & STATUS1_FROSTBITE); EXPECT_EQ(opponentRight->status1, STATUS1_NONE);
    }
}

SINGLE_BATTLE_TEST("Frigid Face frostbites contact in either direction")
{
    bool32 attacking;
    PARAMETRIZE { attacking = TRUE; }
    PARAMETRIZE { attacking = FALSE; }
    GIVEN { PLAYER(SPECIES_GLALIE) { Item(ITEM_APEX_METEORITE); HP(1000); MaxHP(1000); } OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); } }
    WHEN { TURN { if (attacking) MOVE(player, MOVE_TACKLE); else MOVE(opponent, MOVE_TACKLE); } }
    SCENE { ABILITY_POPUP(player, ABILITY_FRIGID_FACE); STATUS_ICON(opponent, frostbite: TRUE); }
    THEN { EXPECT(opponent->status1 & STATUS1_FROSTBITE); }
}

DOUBLE_BATTLE_TEST("Frigid Face heals every living holder when any frostbitten battler faints")
{
    GIVEN {
        PLAYER(SPECIES_GLALIE) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); }
        PLAYER(SPECIES_GLALIE) { Item(ITEM_APEX_METEORITE); HP(200); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Status1(STATUS1_FROSTBITE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN { TURN { MOVE(playerLeft, MOVE_WATER_GUN, target: opponentLeft); SEND_OUT(opponentLeft, 2); } }
    THEN { EXPECT_EQ(playerLeft->hp, 800); EXPECT_EQ(playerRight->hp, 800); }
}

SINGLE_BATTLE_TEST("Rubber Blubber halves physical damage and reflects half actual lost HP per hit", s16 damage; s16 reflected)
{
    PARAMETRIZE {}
    GIVEN { PLAYER(SPECIES_WALREIN) { Item(ITEM_APEX_METEORITE); HP(1000); MaxHP(1000); } OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); } }
    WHEN { TURN { MOVE(opponent, MOVE_DOUBLE_KICK); } }
    SCENE {
        HP_BAR(player, captureDamage: &results[0].damage);
        ABILITY_POPUP(player, ABILITY_RUBBER_BLUBBER);
        HP_BAR(opponent, captureDamage: &results[0].reflected);
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_RUBBER_BLUBBER);
        HP_BAR(opponent);
    } THEN { EXPECT_EQ(results[0].reflected, max(1, results[0].damage / 2)); }
}

SINGLE_BATTLE_TEST("Rubber Blubber reflects a fatal hit's actual HP loss and respects indirect immunity")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_PRESSURE; }
    PARAMETRIZE { ability = ABILITY_MAGIC_GUARD; }
    PARAMETRIZE { ability = ABILITY_FORTIFICATION; }
    GIVEN { PLAYER(SPECIES_WALREIN) { Item(ITEM_APEX_METEORITE); HP(10); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); Ability(ability); } }
    WHEN { TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); SEND_OUT(player, 1); } }
    THEN { EXPECT_EQ(opponent->hp, ability == ABILITY_PRESSURE ? 995 : 1000); }
}

SINGLE_BATTLE_TEST("Rubber Blubber includes Thick Fat's Fire and Ice resistance", s16 damage)
{
    enum Move move;
    enum Ability ability;
    PARAMETRIZE { move = MOVE_EMBER; ability = ABILITY_THICK_FAT; }
    PARAMETRIZE { move = MOVE_EMBER; ability = ABILITY_RUBBER_BLUBBER; }
    PARAMETRIZE { move = MOVE_ICE_BEAM; ability = ABILITY_THICK_FAT; }
    PARAMETRIZE { move = MOVE_ICE_BEAM; ability = ABILITY_RUBBER_BLUBBER; }
    GIVEN { PLAYER(SPECIES_WOBBUFFET) { Ability(ability); HP(1000); MaxHP(1000); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, move, criticalHit: FALSE, secondaryEffect: FALSE); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); EXPECT_EQ(results[2].damage, results[3].damage); }
}

AI_SINGLE_BATTLE_TEST("Soul Strikes and Rubber Blubber share damage and protection handling with the AI")
{
    GIVEN { AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT); PLAYER(SPECIES_WALREIN) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_DUSKNOIR) { Item(ITEM_APEX_METEORITE); Moves(MOVE_WATER_GUN, MOVE_TACKLE); } }
    WHEN { TURN { MOVE(player, MOVE_PROTECT); EXPECT_MOVE(opponent, MOVE_WATER_GUN); } }
    THEN { EXPECT(CanApexAbilityBypassProtect(B_BATTLER_1, B_BATTLER_0, ABILITY_SOUL_STRIKES, MOVE_TACKLE)); }
}

SINGLE_BATTLE_TEST("Master Puppetry cannot spend its retargeting use in singles")
{
    GIVEN { PLAYER(SPECIES_WOBBUFFET); PLAYER(SPECIES_BANETTE) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { SWITCH(player, 1); } }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_MASTER_PUPPETRY); }
    THEN { EXPECT_EQ(player->hp, 800); EXPECT(!GetBattlerPartyState(B_BATTLER_0)->masterPuppetryUsed); }
}

DOUBLE_BATTLE_TEST("Master Puppetry replacement entry redirects the next turn without spending HP")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        PLAYER(SPECIES_BANETTE) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_WATER_GUN, target: playerLeft); SEND_OUT(playerLeft, 2); }
        TURN { MOVE(opponentLeft, MOVE_WATER_GUN, target: playerRight); }
        TURN { MOVE(opponentLeft, MOVE_WATER_GUN, target: playerRight); }
    } SCENE {
        HP_BAR(playerLeft, hp: 0);
        ABILITY_POPUP(playerLeft, ABILITY_MASTER_PUPPETRY);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, opponentLeft);
        HP_BAR(playerLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, opponentLeft);
        HP_BAR(playerRight);
    } THEN { EXPECT(!GetBattlerPartyState(B_BATTLER_0)->masterPuppetryUsed); }
}

DOUBLE_BATTLE_TEST("Tally Me Banana never heals an active ally or a fainted reserve")
{
    GIVEN {
        PLAYER(SPECIES_TROPIUS) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(1); MaxHP(800); }
        PLAYER(SPECIES_WYNAUT) { HP(200); MaxHP(800); }
        PLAYER(SPECIES_ABRA) { HP(0); }
        PLAYER(SPECIES_KADABRA);
        OPPONENT(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} TURN { SWITCH(playerLeft, 4); } }
    SCENE { MESSAGE("Wynaut was healed by Tropius's bananas!"); }
    THEN {
        EXPECT_EQ(playerRight->hp, 1);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_HP), 600);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][3], MON_DATA_HP), 0);
    }
}

SINGLE_BATTLE_TEST("Bells of Death does not overwrite an existing Perish Song count")
{
    GIVEN { PLAYER(SPECIES_WOBBUFFET); PLAYER(SPECIES_CHIMECHO) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_PERISH_SONG); } TURN { SWITCH(player, 1); } }
    THEN { EXPECT_EQ((u32)opponent->volatiles.perishSongTimer, 1); EXPECT_EQ((u32)player->volatiles.perishSongTimer, 2); }
}

SINGLE_BATTLE_TEST("Shivering Mess respects existing status and Misty Terrain")
{
    bool32 terrain;
    PARAMETRIZE { terrain = FALSE; }
    PARAMETRIZE { terrain = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SNORUNT) { Item(ITEM_APEX_METEORITE); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); Speed(100); Ability(terrain ? ABILITY_MISTY_SURGE : ABILITY_PRESSURE); }
    } WHEN { TURN {} }
    THEN { EXPECT(opponent->status1 & STATUS1_POISON); EXPECT_EQ(!!(player->status1 & STATUS1_FROSTBITE), !terrain); }
}

SINGLE_BATTLE_TEST("Frigid Face does not trigger on non-contact attacks or through Protective Pads")
{
    enum Move move;
    enum Item item;
    PARAMETRIZE { move = MOVE_WATER_GUN; item = ITEM_NONE; }
    PARAMETRIZE { move = MOVE_TACKLE; item = ITEM_PROTECTIVE_PADS; }
    GIVEN { PLAYER(SPECIES_GLALIE) { Item(ITEM_APEX_METEORITE); HP(1000); MaxHP(1000); } OPPONENT(SPECIES_WOBBUFFET) { Item(item); } }
    WHEN { TURN { MOVE(opponent, move); } }
    THEN { EXPECT_EQ(opponent->status1, STATUS1_NONE); }
}

SINGLE_BATTLE_TEST("Rubber Blubber does not reflect special attacks or damage to a Substitute")
{
    bool32 substitute;
    PARAMETRIZE { substitute = FALSE; }
    PARAMETRIZE { substitute = TRUE; }
    GIVEN { PLAYER(SPECIES_WALREIN) { Item(ITEM_APEX_METEORITE); HP(1000); MaxHP(1000); } OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); } }
    WHEN { TURN { if (substitute) MOVE(player, MOVE_SUBSTITUTE); } TURN { MOVE(opponent, substitute ? MOVE_TACKLE : MOVE_DRAGON_RAGE); } }
    THEN { EXPECT_EQ(opponent->hp, 1000); }
}
