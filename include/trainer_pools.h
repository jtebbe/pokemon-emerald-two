#ifndef GUARD_TRAINER_POOLS_H
#define GUARD_TRAINER_POOLS_H

#include "pokemon.h"
#include "data.h"
#include "global.h"

#define POOL_SLOT_DISABLED  0xff

//  Unlimited is set to 0 so that the default is unlimited
#define POOL_MEMBER_COUNT_UNLIMITED 0
#define POOL_MEMBER_COUNT_NONE      0xff

enum PoolRulesets {
    POOL_RULESET_BASIC,
    POOL_RULESET_DOUBLES,
    POOL_RULESET_WEATHER_SINGLES,
    POOL_RULESET_WEATHER_DOUBLES,
    POOL_RULESET_SUPPORT_DOUBLES,
};

enum PoolPickFunctions {
    POOL_PICK_DEFAULT,
    POOL_PICK_LOWEST,
};

enum PoolPruneOptions {
    POOL_PRUNE_NONE,
    POOL_PRUNE_TEST,
    POOL_PRUNE_RANDOM_TAG,
};

enum PoolTags {
    //  Lead and Ace has special handling, leave them be
    POOL_TAG_LEAD = 0,
    POOL_TAG_ACE = 1,
    //  No special handling for these
    POOL_TAG_WEATHER_SETTER = 2,
    POOL_TAG_WEATHER_ABUSER = 3,
    POOL_TAG_SUPPORT = 4,
    POOL_TAG_MEGA = 5,
    POOL_TAG_TERA = 6,
    POOL_TAG_TAG8 = 7,
    //  Must be the last element
    POOL_NUM_TAGS = 8
};

#define MON_POOL_TAG_LEAD           1 << POOL_TAG_LEAD
#define MON_POOL_TAG_ACE            1 << POOL_TAG_ACE
#define MON_POOL_TAG_WEATHER_SETTER 1 << POOL_TAG_WEATHER_SETTER
#define MON_POOL_TAG_WEATHER_ABUSER 1 << POOL_TAG_WEATHER_ABUSER
#define MON_POOL_TAG_SUPPORT        1 << POOL_TAG_SUPPORT
#define MON_POOL_TAG_MEGA           1 << POOL_TAG_MEGA
#define MON_POOL_TAG_TERA           1 << POOL_TAG_TERA
#define MON_POOL_TAG_TAG8           1 << POOL_TAG_TAG8

// Frontier metadata occupies the high bits, outside the eight legacy trainer pool slots.
#define MON_POOL_TAG_RESTRICTED (1u << 8)
#define MON_POOL_TAG_NONRESTRICTED (1u << 9)
#define MON_POOL_TAG_LEGENDARY (1u << 10)
#define MON_POOL_TAG_SUBLEGENDARY (1u << 11)
#define MON_POOL_TAG_MYTHICAL (1u << 12)
#define MON_POOL_TAG_NONLEGENDARY (1u << 13)
#define MON_POOL_TAG_NORMAL (1u << 14)
#define MON_POOL_TAG_FIGHTING (1u << 15)
#define MON_POOL_TAG_FLYING (1u << 16)
#define MON_POOL_TAG_POISON (1u << 17)
#define MON_POOL_TAG_GROUND (1u << 18)
#define MON_POOL_TAG_ROCK (1u << 19)
#define MON_POOL_TAG_BUG (1u << 20)
#define MON_POOL_TAG_GHOST (1u << 21)
#define MON_POOL_TAG_STEEL (1u << 22)
#define MON_POOL_TAG_FIRE (1u << 23)
#define MON_POOL_TAG_WATER (1u << 24)
#define MON_POOL_TAG_GRASS (1u << 25)
#define MON_POOL_TAG_ELECTRIC (1u << 26)
#define MON_POOL_TAG_PSYCHIC (1u << 27)
#define MON_POOL_TAG_ICE (1u << 28)
#define MON_POOL_TAG_DRAGON (1u << 29)
#define MON_POOL_TAG_DARK (1u << 30)
#define MON_POOL_TAG_FAIRY (1u << 31)

struct PoolRules
{
    u8 speciesClause:1;
    u8 excludeForms:1;
    u8 itemClause:1;
    u8 itemClauseExclusions:1;
    u8 megaStoneClause:1;
    u8 zCrystalClause:1;
    u8 tagMaxMembers[POOL_NUM_TAGS];
    bool8 tagRequired[POOL_NUM_TAGS];
};

struct PickFunctions
{
    u32 (*LeadFunction)(const struct Trainer *, u8 *, u32, u32, u32, struct PoolRules *);
    u32 (*AceFunction)(const struct Trainer *, u8 *, u32, u32, u32, struct PoolRules *);
    u32 (*OtherFunction)(const struct Trainer *, u8 *, u32, u32, u32, struct PoolRules *);
};

// Returns FALSE when the caller gets the fixed party order instead of a draft.
bool32 DoTrainerPartyPool(const struct Trainer *trainer, u32 *monIndices, u8 monsCount, u32 battleTypeFlags);

#endif
