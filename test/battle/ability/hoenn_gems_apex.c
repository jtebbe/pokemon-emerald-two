#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"
#include "battle_stat_change.h"

SINGLE_BATTLE_TEST("Gem-route Apex assignments require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item = ITEM_NONE;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_SKITTY; ability = ABILITY_LAP_OF_LUXURY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_DELCATTY; ability = ABILITY_LAP_OF_LUXURY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SABLEYE; ability = ABILITY_GEM_GREMLIN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SABLEYE_MEGA; ability = ABILITY_GEM_GREMLIN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MAWILE; ability = ABILITY_TRAPJAW; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MAWILE_MEGA; ability = ABILITY_TRAPJAW; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ARON; ability = ABILITY_ARMORED_TITAN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LAIRON; ability = ABILITY_ARMORED_TITAN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_AGGRON; ability = ABILITY_ARMORED_TITAN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_AGGRON_MEGA; ability = ABILITY_ARMORED_TITAN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MEDITITE; ability = ABILITY_ASCENSION; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MEDICHAM; ability = ABILITY_ASCENSION; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MEDICHAM_MEGA; ability = ABILITY_ASCENSION; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ELECTRIKE; ability = ABILITY_AMPED_UP; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MANECTRIC; ability = ABILITY_AMPED_UP; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MANECTRIC_MEGA; ability = ABILITY_AMPED_UP; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_PLUSLE; ability = ABILITY_TRUE_ANODE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MINUN; ability = ABILITY_TRUE_CATHODE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN { PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

SINGLE_BATTLE_TEST("Lap of Luxury's Normal attacks are exactly twice effective across all target typings", s16 damage)
{
    enum Species target;
    PARAMETRIZE { target = SPECIES_WOBBUFFET; }
    PARAMETRIZE { target = SPECIES_DUSKULL; }
    PARAMETRIZE { target = SPECIES_ARON; }
    PARAMETRIZE { target = SPECIES_PROBOPASS; }
    PARAMETRIZE { target = SPECIES_SPIRITOMB; }
    GIVEN {
        PLAYER(SPECIES_SKITTY) { Item(ITEM_APEX_METEORITE); Attack(100); }
        OPPONENT(target) { Ability(ABILITY_BATTLE_ARMOR); Defense(100); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, MOVE_POUND, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { EFFECTIVENESS_SE(opponent, SE_SUPER_EFFECTIVE); HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { for (u32 j = 1; j < 5; j++) EXPECT_EQ(results[0].damage, results[j].damage); }
}

SINGLE_BATTLE_TEST("Lap of Luxury keeps immunity abilities intact")
{
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { ability = ABILITY_WONDER_GUARD; move = MOVE_POUND; }
    PARAMETRIZE { ability = ABILITY_SOUNDPROOF; move = MOVE_HYPER_VOICE; }
    PARAMETRIZE { ability = ABILITY_HYPERSONIC_WINGS; move = MOVE_POUND; }
    GIVEN {
        PLAYER(SPECIES_DELCATTY) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, move); } }
    SCENE { ABILITY_POPUP(opponent, ability); NOT HP_BAR(opponent); }
}

SINGLE_BATTLE_TEST("Lap of Luxury supplies Fur Coat including against Psyshock", s16 damage)
{
    enum Item item;
    enum Move move;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_POUND; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_PSYSHOCK; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SWIFT; }
    }
    GIVEN {
        PLAYER(SPECIES_SKITTY) { Ability(ABILITY_FUR_COAT); Item(item); Defense(100); SpDefense(100); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, move, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { for (u32 j = 0; j < 3; j++) EXPECT_EQ(results[j].damage, results[j + 3].damage); }
}

SINGLE_BATTLE_TEST("Lap of Luxury doubles secondary-effect chances with Serene Grace")
{
    PASSES_RANDOMLY(6, 10, RNG_SECONDARY_EFFECT);
    GIVEN {
        PLAYER(SPECIES_SKITTY) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, MOVE_LICK); } }
    SCENE { STATUS_ICON(opponent, paralysis: TRUE); }
}

SINGLE_BATTLE_TEST("Gem Gremlin absorbs Rock attacks into an omniboost without healing")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_ROCK_THROW; }
    PARAMETRIZE { move = MOVE_POWER_GEM; }
    GIVEN {
        PLAYER(SPECIES_SABLEYE) { Item(ITEM_APEX_METEORITE); HP(200); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN { TURN { MOVE(opponent, move); } }
    SCENE { ABILITY_POPUP(player, ABILITY_GEM_GREMLIN); NOT HP_BAR(player); }
    THEN {
        EXPECT_EQ(player->hp, 200);
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Gem Gremlin consumes entry rocks before hazards, preserving Spikes")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_SABLEYE) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SPIKES); }
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { SWITCH(player, 1); }
    } THEN {
        EXPECT_EQ(player->hp, 700);
        EXPECT(!IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_STEALTH_ROCK));
        EXPECT(IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_SPIKES));
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Gem Gremlin consumes newly set Stealth Rock on each use")
{
    GIVEN {
        PLAYER(SPECIES_SABLEYE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
    } THEN {
        EXPECT(!IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_STEALTH_ROCK));
        EXPECT_EQ(gBattleStruct->numHazards[B_SIDE_PLAYER], 0);
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + 3);
    }
}

DOUBLE_BATTLE_TEST("Gem Gremlin consumes Snot Rocks before they damage either ally")
{
    GIVEN {
        PLAYER(SPECIES_SABLEYE) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_NOSEPASS) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(playerLeft, MOVE_POUND, target: opponentLeft, WITH_RNG(RNG_SNOT_ROCKS, 1)); } }
    SCENE { ABILITY_POPUP(opponentLeft, ABILITY_SNOT_ROCKS); ABILITY_POPUP(playerLeft, ABILITY_GEM_GREMLIN); NONE_OF { HP_BAR(playerLeft); HP_BAR(playerRight); } }
    THEN { EXPECT(!IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_STEALTH_ROCK)); EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1); }
}

SINGLE_BATTLE_TEST("Gem Gremlin supplies Prankster, including its Dark-type restriction")
{
    enum Species target;
    PARAMETRIZE { target = SPECIES_WOBBUFFET; }
    PARAMETRIZE { target = SPECIES_UMBREON; }
    GIVEN {
        WITH_CONFIG(B_PRANKSTER_DARK_TYPES, GEN_9);
        PLAYER(SPECIES_SABLEYE) { Item(ITEM_APEX_METEORITE); Speed(1); }
        OPPONENT(target) { Speed(200); }
    } WHEN { TURN { MOVE(player, MOVE_TAUNT); MOVE(opponent, MOVE_BITE); } }
    SCENE {
        if (target == SPECIES_WOBBUFFET) ANIMATION(ANIM_TYPE_MOVE, MOVE_TAUNT, player);
        else NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_TAUNT, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BITE, opponent);
    } THEN { EXPECT_EQ(!!opponent->volatiles.tauntTimer, target == SPECIES_WOBBUFFET); }
}

SINGLE_BATTLE_TEST("Trapjaw reduces physical and special contact damage to a third", s16 damage)
{
    enum Move move;
    enum Item item;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { move = MOVE_POUND; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { move = MOVE_DRAINING_KISS; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { move = MOVE_SWIFT; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN {
        PLAYER(SPECIES_MAWILE) { Ability(ABILITY_BATTLE_ARMOR); Item(item); HP(2000); MaxHP(2000); Defense(100); SpDefense(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(opponent, move, criticalHit: FALSE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[3].damage, max(1, results[0].damage / 3)); EXPECT_EQ(results[4].damage, max(1, results[1].damage / 3)); EXPECT_EQ(results[5].damage, results[2].damage); }
}

SINGLE_BATTLE_TEST("Trapjaw traps a contact attacker and deals quarter HP every turn without disabling physical moves")
{
    GIVEN {
        PLAYER(SPECIES_MAWILE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(opponent, MOVE_POUND); } TURN {} }
    SCENE { ABILITY_POPUP(player, ABILITY_TRAPJAW); HP_BAR(opponent, damage: 500); HP_BAR(opponent, damage: 500); }
    THEN { EXPECT(IsTrapjawActive(B_BATTLER_1)); EXPECT(!CanBattlerEscape(B_BATTLER_1)); EXPECT(!IsSpikyGripPreventingMove(B_BATTLER_1, MOVE_POUND, FALSE)); }
}

SINGLE_BATTLE_TEST("Trapjaw ends when the holder switches, even into another Trapjaw holder")
{
    GIVEN {
        PLAYER(SPECIES_MAWILE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        PLAYER(SPECIES_MAWILE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(opponent, MOVE_POUND); } TURN { SWITCH(player, 1); } }
    THEN { EXPECT_EQ(opponent->hp, 1500); EXPECT(!IsTrapjawActive(B_BATTLER_1)); EXPECT(CanBattlerEscape(B_BATTLER_1)); }
}

SINGLE_BATTLE_TEST("Trapjaw ends when its holder faints")
{
    GIVEN {
        PLAYER(SPECIES_MAWILE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        PLAYER(SPECIES_MAWILE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(opponent, MOVE_POUND); } TURN { MOVE(player, MOVE_MEMENTO); SEND_OUT(player, 1); } }
    THEN { EXPECT_EQ(opponent->hp, 1500); EXPECT(!IsTrapjawActive(B_BATTLER_1)); }
}

SINGLE_BATTLE_TEST("Trapjaw does not follow an attacker through a pivot")
{
    GIVEN {
        PLAYER(SPECIES_MAWILE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(opponent, MOVE_U_TURN); SEND_OUT(opponent, 1); } }
    THEN { EXPECT_EQ(opponent->hp, 2000); EXPECT(!IsTrapjawActive(B_BATTLER_1)); }
}

SINGLE_BATTLE_TEST("Trapjaw respects Protective Pads and Long Reach, with Magic Guard preventing residual damage")
{
    enum Ability ability;
    enum Item item;
    bool32 trap;
    PARAMETRIZE { ability = ABILITY_PRESSURE; item = ITEM_PROTECTIVE_PADS; trap = FALSE; }
    PARAMETRIZE { ability = ABILITY_LONG_REACH; item = ITEM_NONE; trap = FALSE; }
    PARAMETRIZE { ability = ABILITY_MAGIC_GUARD; item = ITEM_NONE; trap = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MAWILE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Item(item); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(opponent, MOVE_POUND); } }
    THEN { EXPECT_EQ(IsTrapjawActive(B_BATTLER_1), trap); EXPECT_EQ(opponent->hp, 2000); }
}

SINGLE_BATTLE_TEST("Trapjaw does not trap attacks blocked by Protect or Substitute")
{
    GIVEN {
        PLAYER(SPECIES_MAWILE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN { TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_POUND); } TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_POUND); } }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_TRAPJAW); }
    THEN { EXPECT(!IsTrapjawActive(B_BATTLER_1)); }
}

SINGLE_BATTLE_TEST("Armored Titan halves physical damage while leaving special Psyshock damage intact", s16 damage)
{
    enum Item item;
    enum Move move;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_POUND; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SWIFT; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_PSYSHOCK; }
    }
    GIVEN {
        PLAYER(SPECIES_ARON) { Ability(ABILITY_BATTLE_ARMOR); Item(item); Defense(100); SpDefense(100); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, move, criticalHit: FALSE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[3].damage, max(1, results[0].damage / 2)); EXPECT_EQ(results[4].damage, results[1].damage); EXPECT_EQ(results[5].damage, results[2].damage); }
}

SINGLE_BATTLE_TEST("Armored Titan uses Attack for special damage including Mind Crush", s16 damage)
{
    enum Item item;
    enum Move move;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SWIFT; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_MIND_CRUSH; }
    }
    GIVEN {
        PLAYER(SPECIES_AGGRON) { Ability(ABILITY_PRESSURE); Item(item); Attack(item == ITEM_NONE ? 1 : 200); SpAttack(item == ITEM_NONE ? 200 : 1); SpDefense(item == ITEM_NONE ? 200 : 1); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); SpDefense(100); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, move, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[2].damage); EXPECT_EQ(results[1].damage, results[3].damage); }
}

SINGLE_BATTLE_TEST("Armored Titan's special attacks use Attack stages instead of Special Attack stages", s16 damage)
{
    enum Move boost;
    PARAMETRIZE { boost = MOVE_CELEBRATE; }
    PARAMETRIZE { boost = MOVE_SWORDS_DANCE; }
    PARAMETRIZE { boost = MOVE_NASTY_PLOT; }
    GIVEN {
        PLAYER(SPECIES_AGGRON) { Item(ITEM_APEX_METEORITE); Attack(100); SpAttack(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, boost); } TURN { MOVE(player, MOVE_SWIFT, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_GT(results[1].damage, results[0].damage); EXPECT_EQ(results[0].damage, results[2].damage); }
}

SINGLE_BATTLE_TEST("Ascension makes Meditate an omniboost at plus-three priority")
{
    GIVEN {
        PLAYER(SPECIES_MEDITITE) { Item(ITEM_APEX_METEORITE); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(200); }
    } WHEN { TURN { MOVE(player, MOVE_MEDITATE); MOVE(opponent, MOVE_QUICK_ATTACK); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_MEDITATE, player); ANIMATION(ANIM_TYPE_MOVE, MOVE_QUICK_ATTACK, opponent); }
    THEN {
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE); EXPECT_EQ(player->statStages[STAT_EVASION], DEFAULT_STAT_STAGE);
        EXPECT_EQ(GetBattleMovePriorityForTarget(B_BATTLER_0, ABILITY_ASCENSION, MOVE_MEDITATE, B_BATTLER_0), 3);
    }
}

SINGLE_BATTLE_TEST("Ascension's Meditate succeeds when Attack is already capped")
{
    GIVEN {
        PLAYER(SPECIES_MEDICHAM) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_BELLY_DRUM); } TURN { MOVE(player, MOVE_MEDITATE); } }
    THEN { EXPECT_EQ(player->statStages[STAT_ATK], MAX_STAT_STAGE); for (enum Stat stat = STAT_DEF; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + 1); }
}

SINGLE_BATTLE_TEST("Ascension caps all core stages and leaves other boosts unchanged")
{
    GIVEN { PLAYER(SPECIES_MEDITITE) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { for (u32 turn = 0; turn < 7; turn++) TURN { MOVE(player, MOVE_MEDITATE); } }
    THEN { for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], MAX_STAT_STAGE); EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE); }
}

SINGLE_BATTLE_TEST("Amped Up doubles Speed in terrain and Special Attack only with terrain plus rain", s16 damage)
{
    bool32 terrain, rain;
    PARAMETRIZE { terrain = FALSE; rain = FALSE; }
    PARAMETRIZE { terrain = FALSE; rain = TRUE; }
    PARAMETRIZE { terrain = TRUE; rain = FALSE; }
    PARAMETRIZE { terrain = TRUE; rain = TRUE; }
    GIVEN {
        PLAYER(SPECIES_ELECTRIKE) { Item(ITEM_APEX_METEORITE); Speed(100); SpAttack(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); Speed(150); SpDefense(100); HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { if (terrain) MOVE(opponent, MOVE_ELECTRIC_TERRAIN); }
        TURN { if (rain) MOVE(opponent, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_SWIFT, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    THEN { EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_AMPED_UP, HOLD_EFFECT_NONE), terrain ? 200 : 100); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); EXPECT_EQ(results[0].damage, results[2].damage); EXPECT_GT(results[3].damage, results[0].damage * 3 / 2); }
}

SINGLE_BATTLE_TEST("True Anode and True Cathode double Special Attack without needing a partner", s16 damage)
{
    enum Species species;
    enum Item item;
    u32 spatk;
    PARAMETRIZE { species = SPECIES_PLUSLE; item = ITEM_APEX_METEORITE; spatk = 100; }
    PARAMETRIZE { species = SPECIES_PLUSLE; item = ITEM_NONE; spatk = 200; }
    PARAMETRIZE { species = SPECIES_MINUN; item = ITEM_APEX_METEORITE; spatk = 100; }
    PARAMETRIZE { species = SPECIES_MINUN; item = ITEM_NONE; spatk = 200; }
    GIVEN {
        PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); SpAttack(spatk); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); SpDefense(100); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, MOVE_SWIFT, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); EXPECT_EQ(results[2].damage, results[3].damage); }
}

DOUBLE_BATTLE_TEST("True polarities get fifty-percent Speed only from a living opposite polarity")
{
    enum Species species;
    enum Ability partnerAbility;
    bool32 healthy, boosted;
    PARAMETRIZE { species = SPECIES_PLUSLE; partnerAbility = ABILITY_MINUS; healthy = TRUE; boosted = TRUE; }
    PARAMETRIZE { species = SPECIES_PLUSLE; partnerAbility = ABILITY_TRUE_CATHODE; healthy = TRUE; boosted = TRUE; }
    PARAMETRIZE { species = SPECIES_PLUSLE; partnerAbility = ABILITY_PLUS; healthy = TRUE; boosted = FALSE; }
    PARAMETRIZE { species = SPECIES_MINUN; partnerAbility = ABILITY_PLUS; healthy = TRUE; boosted = TRUE; }
    PARAMETRIZE { species = SPECIES_MINUN; partnerAbility = ABILITY_TRUE_ANODE; healthy = TRUE; boosted = TRUE; }
    PARAMETRIZE { species = SPECIES_MINUN; partnerAbility = ABILITY_MINUS; healthy = TRUE; boosted = FALSE; }
    PARAMETRIZE { species = SPECIES_PLUSLE; partnerAbility = ABILITY_MINUS; healthy = FALSE; boosted = FALSE; }
    GIVEN {
        PLAYER(species) { Item(ITEM_APEX_METEORITE); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Ability(partnerAbility); HP(healthy ? 800 : 1); Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(20); }
    } WHEN { TURN { if (!healthy) MOVE(opponentLeft, MOVE_POUND, target: playerRight); } }
    THEN { EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, GetBattlerAbility(B_BATTLER_0), HOLD_EFFECT_NONE), boosted ? 150 : 100); }
}

AI_SINGLE_BATTLE_TEST("Ascension AI values Meditate beyond Attack and recognizes plus-three priority")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(200); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_MEDICHAM) { Item(ITEM_APEX_METEORITE); Speed(1); HP(2000); MaxHP(2000); Moves(MOVE_MEDITATE, MOVE_CELEBRATE); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_MEDITATE); SCORE_GT(opponent, MOVE_MEDITATE, MOVE_CELEBRATE); } }
    THEN {
        opponent->statStages[STAT_ATK] = MAX_STAT_STAGE;
        EXPECT(AI_CanAnyStatChange(B_BATTLER_1, B_BATTLER_1, MOVE_MEDITATE));
        EXPECT(AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_MEDITATE, MOVE_QUICK_ATTACK, CONSIDER_PRIORITY));
    }
}

AI_SINGLE_BATTLE_TEST("Gem Gremlin AI avoids feeding Rock attacks and Stealth Rock")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_SABLEYE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_POWER_GEM, MOVE_STEALTH_ROCK, MOVE_SURF); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_SURF); SCORE_LT(opponent, MOVE_POWER_GEM, MOVE_SURF); SCORE_LT(opponent, MOVE_STEALTH_ROCK, MOVE_SURF); } }
}

AI_SINGLE_BATTLE_TEST("Armored Titan AI forecasts Attack-based special damage and half physical damage")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_AGGRON) { Item(ITEM_APEX_METEORITE); Attack(200); SpAttack(1); Moves(MOVE_SWIFT); }
    } WHEN { TURN {} }
    THEN {
        struct AiCalcValues calc = { .move = MOVE_SWIFT };
        struct SimulatedDamage powered = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_1] = ABILITY_NONE;
        struct SimulatedDamage normal = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        EXPECT_GT(powered.median, normal.median * 2);
        gAiLogicData->abilities[B_BATTLER_1] = ABILITY_ARMORED_TITAN;
    }
}

AI_DOUBLE_BATTLE_TEST("True polarity AI calculates both partners' Speed using known abilities")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(200); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(20); }
        OPPONENT(SPECIES_PLUSLE) { Item(ITEM_APEX_METEORITE); Speed(100); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MINUN) { Item(ITEM_APEX_METEORITE); Speed(100); Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(gAiLogicData->speedStats[B_BATTLER_1], 150);
        EXPECT_EQ(gAiLogicData->speedStats[B_BATTLER_3], 150);
        enum Ability savedAbility = gAiLogicData->abilities[B_BATTLER_3];
        bool32 savedCalc = gAiLogicData->aiCalcInProgress;
        gAiLogicData->aiCalcInProgress = TRUE;
        gAiLogicData->abilities[B_BATTLER_3] = ABILITY_NONE;
        EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_1, ABILITY_TRUE_ANODE, HOLD_EFFECT_NONE), 100);
        gAiLogicData->abilities[B_BATTLER_3] = savedAbility;
        gAiLogicData->aiCalcInProgress = savedCalc;
    }
}
