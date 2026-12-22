const struct AbilityInfo gAbilitiesInfo[ABILITIES_COUNT] =
{
    [ABILITY_NONE] =
    {
        .name = _("-------"),
        .description = COMPOUND_STRING("No Ability."),
        .aiRating = 0,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
    },

    [ABILITY_STENCH] =
    {
        .name = _("Stench"),
        .description = COMPOUND_STRING("Moves may cause flinching."),
        .aiRating = 1,
    },

    [ABILITY_DRIZZLE] =
    {
        .name = _("Drizzle"),
        .description = COMPOUND_STRING("Sets rain on entry."),
        .aiRating = 9,
    },

    [ABILITY_SPEED_BOOST] =
    {
        .name = _("Speed Boost"),
        .description = COMPOUND_STRING("Raises Speed at the end of each turn."),
        .aiRating = 9,
    },

    [ABILITY_BATTLE_ARMOR] =
    {
        .name = _("Battle Armor"),
        .description = COMPOUND_STRING("Blocks critical hits."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_STURDY] =
    {
        .name = _("Sturdy"),
        .description = COMPOUND_STRING(
        #if B_STURDY >= GEN_5
            "Blocks one-hit KO moves. Survives a KO hit from full HP."),
        #else
            "Blocks one-hit KO moves."),
        #endif
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_DAMP] =
    {
        .name = _("Damp"),
        .description = COMPOUND_STRING("Prevents explosive moves and Abilities."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_LIMBER] =
    {
        .name = _("Limber"),
        .description = COMPOUND_STRING("Prevents paralysis."),
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_SAND_VEIL] =
    {
        .name = _("Sand Veil"),
        .description = COMPOUND_STRING("Boosts evasion in a sandstorm."),
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_STATIC] =
    {
        .name = _("Static"),
        .description = COMPOUND_STRING("May paralyze attackers on contact."),
        .aiRating = 4,
    },

    [ABILITY_VOLT_ABSORB] =
    {
        .name = _("Volt Absorb"),
        .description = COMPOUND_STRING("Absorbs Electric moves to restore HP."),
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_WATER_ABSORB] =
    {
        .name = _("Water Absorb"),
        .description = COMPOUND_STRING("Absorbs Water moves to restore HP."),
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_OBLIVIOUS] =
    {
        .name = _("Oblivious"),
        .description = COMPOUND_STRING(
        #if B_UPDATED_INTIMIDATE >= GEN_8
            "Blocks infatuation, Taunt, and Intimidate."),
        #elif B_OBLIVIOUS_TAUNT >= GEN_6
            "Blocks infatuation and Taunt."),
        #else
            "Prevents attraction."),
        #endif
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_CLOUD_NINE] =
    {
        .name = _("Cloud Nine"),
        .description = COMPOUND_STRING("Negates weather effects."),
        .aiRating = 5,
    },

    [ABILITY_COMPOUND_EYES] =
    {
        .name = _("Compound Eyes"),
        .description = COMPOUND_STRING("Boosts accuracy."),
        .aiRating = 7,
    },

    [ABILITY_INSOMNIA] =
    {
        .name = _("Insomnia"),
        .description = COMPOUND_STRING("Prevents sleep."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_COLOR_CHANGE] =
    {
        .name = _("Color Change"),
        .description = COMPOUND_STRING("This Pokémon matches the type of moves used or received."),
        .aiRating = 2,
    },

    [ABILITY_IMMUNITY] =
    {
        .name = _("Immunity"),
        .description = COMPOUND_STRING("Prevents poisoning."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_FLASH_FIRE] =
    {
        .name = _("Flash Fire"),
        .description = COMPOUND_STRING("Absorbs Fire moves to power up its own Fire moves."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_SHIELD_DUST] =
    {
        .name = _("Shield Dust"),
        .description = COMPOUND_STRING("Blocks foes' added effects."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_OWN_TEMPO] =
    {
        .name = _("Own Tempo"),
        .description = COMPOUND_STRING("Blocks confusion and Intimidate."),
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_SUCTION_CUPS] =
    {
        .name = _("Suction Cups"),
        .description = COMPOUND_STRING("Can't be forced to switch."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_INTIMIDATE] =
    {
        .name = _("Intimidate"),
        .description = COMPOUND_STRING("Lowers foes' Atk on entry."),
        .aiRating = 7,
    },

    [ABILITY_SHADOW_TAG] =
    {
        .name = _("Shadow Tag"),
        .description = COMPOUND_STRING("Traps opposing Pokémon."),
        .aiRating = 10,
    },

    [ABILITY_ROUGH_SKIN] =
    {
        .name = _("Rough Skin"),
        .description = COMPOUND_STRING("Damages attackers on contact."),
        .aiRating = 6,
    },

    [ABILITY_WONDER_GUARD] =
    {
        .name = _("Wonder Guard"),
        .description = COMPOUND_STRING("Only super-effective attacks damage this Pokémon."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .breakable = TRUE,
    },

    [ABILITY_LEVITATE] =
    {
        .name = _("Levitate"),
        .description = COMPOUND_STRING("Immune to Ground moves and other grounded effects."),
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_EFFECT_SPORE] =
    {
        .name = _("Effect Spore"),
        .description = COMPOUND_STRING("Contact may poison, paralyze, or put the attacker to sleep."),
        .aiRating = 4,
    },

    [ABILITY_SYNCHRONIZE] =
    {
        .name = _("Synchronize"),
        .description = COMPOUND_STRING("Passes burn, paralysis, or poison back to the source."),
        .aiRating = 4,
    },

    [ABILITY_CLEAR_BODY] =
    {
        .name = _("Clear Body"),
        .description = COMPOUND_STRING("Prevents other Pokémon from lowering its stats."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_NATURAL_CURE] =
    {
        .name = _("Natural Cure"),
        .description = COMPOUND_STRING("Cures status when this Pokémon switches out."),
        .aiRating = 7,
    },

    [ABILITY_LIGHTNING_ROD] =
    {
        .name = _("Lightning Rod"),
        .description = COMPOUND_STRING(
        #if B_REDIRECT_ABILITY_IMMUNITY >= GEN_4
            "Redirects and absorbs Electric moves to raise Sp. Atk."),
        #else
            "Draws Electric moves."),
        #endif
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_SERENE_GRACE] =
    {
        .name = _("Serene Grace"),
        .description = COMPOUND_STRING("Doubles the chance of moves' added effects."),
        .aiRating = 8,
    },

    [ABILITY_SWIFT_SWIM] =
    {
        .name = _("Swift Swim"),
        .description = COMPOUND_STRING("Doubles Speed in rain."),
        .aiRating = 6,
    },

    [ABILITY_CHLOROPHYLL] =
    {
        .name = _("Chlorophyll"),
        .description = COMPOUND_STRING("Doubles Speed in sun."),
        .aiRating = 6,
    },

    [ABILITY_ILLUMINATE] =
    {
        .name = _("Illuminate"),
        .description =
        #if B_ILLUMINATE_EFFECT >= GEN_9
            COMPOUND_STRING("Blocks accuracy drops and ignores raised evasion."),
        #else
            COMPOUND_STRING("Encounter rate increases."),
        #endif
        .aiRating = 0,
        .breakable = TRUE,
    },

    [ABILITY_TRACE] =
    {
        .name = _("Trace"),
        .description = COMPOUND_STRING("Copies a foe's Ability on entry."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeTraced = TRUE, //B_UPDATED_ABILITY_DATA >= GEN_4
    },

    [ABILITY_HUGE_POWER] =
    {
        .name = _("Huge Power"),
        .description = COMPOUND_STRING("Doubles Attack."),
        .aiRating = 10,
    },

    [ABILITY_POISON_POINT] =
    {
        .name = _("Poison Point"),
        .description = COMPOUND_STRING("Contact may poison (25%) or badly poison (25%)."),
        .aiRating = 4,
    },

    [ABILITY_INNER_FOCUS] =
    {
        .name = _("Inner Focus"),
        .description = COMPOUND_STRING("Blocks flinching and Intimidate."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_MAGMA_ARMOR] =
    {
        .name = _("Magma Armor"),
        .description = COMPOUND_STRING("Blocks freezing and frostbite."),
        .aiRating = 1,
        .breakable = TRUE,
    },

    [ABILITY_WATER_VEIL] =
    {
        .name = _("Water Veil"),
        .description = COMPOUND_STRING("Prevents burns."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_MAGNET_PULL] =
    {
        .name = _("Magnet Pull"),
        .description = COMPOUND_STRING("Traps Steel-type foes."),
        .aiRating = 9,
    },

    [ABILITY_SOUNDPROOF] =
    {
        .name = _("Soundproof"),
        .description = COMPOUND_STRING("Immune to sound moves."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_RAIN_DISH] =
    {
        .name = _("Rain Dish"),
        .description = COMPOUND_STRING("Rain restores 1/8 max HP."),
        .aiRating = 3,
    },

    [ABILITY_SAND_STREAM] =
    {
        .name = _("Sand Stream"),
        .description = COMPOUND_STRING("Sets sandstorm on entry."),
        .aiRating = 9,
    },

    [ABILITY_PRESSURE] =
    {
        .name = _("Pressure"),
        .description = COMPOUND_STRING("Moves targeting this Pokémon cost foes extra PP."),
        .aiRating = 5,
    },

    [ABILITY_THICK_FAT] =
    {
        .name = _("Thick Fat"),
        .description = COMPOUND_STRING("Halves Fire and Ice damage."),
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_EARLY_BIRD] =
    {
        .name = _("Early Bird"),
        .description = COMPOUND_STRING("Sleeps for at most one action."),
        .aiRating = 4,
    },

    [ABILITY_FLAME_BODY] =
    {
        .name = _("Flame Body"),
        .description = COMPOUND_STRING("May burn attackers on contact."),
        .aiRating = 4,
    },

    [ABILITY_RUN_AWAY] =
    {
        .name = _("Run Away"),
        .description = COMPOUND_STRING("Enables a sure getaway."),
        .aiRating = 0,
    },

    [ABILITY_KEEN_EYE] =
    {
        .name = _("Keen Eye"),
        .description = COMPOUND_STRING("Blocks accuracy drops and ignores raised evasion."),
        .aiRating = 1,
        .breakable = TRUE,
    },

    [ABILITY_HYPER_CUTTER] =
    {
        .name = _("Hyper Cutter"),
        .description = COMPOUND_STRING("Attack can't be lowered."),
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_PICKUP] =
    {
        .name = _("Pickup"),
        .description = COMPOUND_STRING("May find items after battle or collect used items in battle."),
        .aiRating = 1,
    },

    [ABILITY_TRUANT] =
    {
        .name = _("Truant"),
        .description = COMPOUND_STRING("Can act only every other turn."),
        .aiRating = -2,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_HUSTLE] =
    {
        .name = _("Hustle"),
        .description = COMPOUND_STRING("Raises Attack but lowers physical move accuracy."),
        .aiRating = 7,
    },

    [ABILITY_CUTE_CHARM] =
    {
        .name = _("Cute Charm"),
        .description = COMPOUND_STRING("May infatuate attackers on contact."),
        .aiRating = 2,
    },

    [ABILITY_PLUS] =
    {
        .name = _("Plus"),
        .description =
        #if B_PLUS_MINUS_INTERACTION >= GEN_5
            COMPOUND_STRING("Boosts Sp. Atk alongside Plus or Minus."),
        #else
            COMPOUND_STRING("Boosts Sp. Atk alongside Minus."),
        #endif
        .aiRating = 0,
    },

    [ABILITY_MINUS] =
    {
        .name = _("Minus"),
        .description =
        #if B_PLUS_MINUS_INTERACTION >= GEN_5
            COMPOUND_STRING("Boosts Sp. Atk alongside Plus or Minus."),
        #else
            COMPOUND_STRING("Boosts Sp. Atk alongside Plus."),
        #endif
        .aiRating = 0,
    },

    [ABILITY_FORECAST] =
    {
        .name = _("Forecast"),
        .description = COMPOUND_STRING("Changes type and form with the weather."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeTraced = B_UPDATED_ABILITY_DATA >= GEN_4,
        .failsOnImposter = B_UPDATED_ABILITY_DATA >= GEN_5,
    },

    [ABILITY_STICKY_HOLD] =
    {
        .name = _("Sticky Hold"),
        .description = COMPOUND_STRING("Held item can't be removed."),
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_SHED_SKIN] =
    {
        .name = _("Shed Skin"),
        .description = COMPOUND_STRING("May cure its status at the end of each turn."),
        .aiRating = 7,
    },

    [ABILITY_GUTS] =
    {
        .name = _("Guts"),
        .description = COMPOUND_STRING("Raises Attack while statused and ignores burn's Attack penalty."),
        .aiRating = 6,
    },

    [ABILITY_MARVEL_SCALE] =
    {
        .name = _("Marvel Scale"),
        .description = COMPOUND_STRING("Status boosts Defense and Sp. Def by 50%."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_LIQUID_OOZE] =
    {
        .name = _("Liquid Ooze"),
        .description = COMPOUND_STRING("Draining this Pokémon costs the attacker a third of their max HP."),
        .aiRating = 3,
    },

    [ABILITY_OVERGROW] =
    {
        .name = _("Overgrow"),
        .description = COMPOUND_STRING("Ups Grass moves at low HP."),
        .aiRating = 5,
    },

    [ABILITY_BLAZE] =
    {
        .name = _("Blaze"),
        .description = COMPOUND_STRING("Ups Fire moves at low HP."),
        .aiRating = 5,
    },

    [ABILITY_TORRENT] =
    {
        .name = _("Torrent"),
        .description = COMPOUND_STRING("Ups Water moves at low HP."),
        .aiRating = 5,
    },

    [ABILITY_SWARM] =
    {
        .name = _("Swarm"),
        .description = COMPOUND_STRING("Ups Bug moves at low HP."),
        .aiRating = 5,
    },

    [ABILITY_ROCK_HEAD] =
    {
        .name = _("Rock Head"),
        .description = COMPOUND_STRING("Prevents recoil damage."),
        .aiRating = 5,
    },

    [ABILITY_DROUGHT] =
    {
        .name = _("Drought"),
        .description = COMPOUND_STRING("Sets sun on entry."),
        .aiRating = 9,
    },

    [ABILITY_ARENA_TRAP] =
    {
        .name = _("Arena Trap"),
        .description = COMPOUND_STRING("Traps grounded foes."),
        .aiRating = 9,
    },

    [ABILITY_VITAL_SPIRIT] =
    {
        .name = _("Vital Spirit"),
        .description = COMPOUND_STRING("Prevents sleep."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_WHITE_SMOKE] =
    {
        .name = _("White Smoke"),
        .description = COMPOUND_STRING("Prevents other Pokémon from lowering its stats."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_PURE_POWER] =
    {
        .name = _("Pure Power"),
        .description = COMPOUND_STRING("Doubles Attack."),
        .aiRating = 10,
    },

    [ABILITY_SHELL_ARMOR] =
    {
        .name = _("Shell Armor"),
        .description = COMPOUND_STRING("Blocks critical hits."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_AIR_LOCK] =
    {
        .name = _("Air Lock"),
        .description = COMPOUND_STRING("Negates weather effects."),
        .aiRating = 5,
    },

    [ABILITY_TANGLED_FEET] =
    {
        .name = _("Tangled Feet"),
        .description = COMPOUND_STRING("Gains an evasion stage while confused or statused."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_MOTOR_DRIVE] =
    {
        .name = _("Motor Drive"),
        .description = COMPOUND_STRING("Absorbs Electric moves to raise Speed."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_RIVALRY] =
    {
        .name = _("Rivalry"),
        .description = COMPOUND_STRING("Copies another battler's stat increases once per entry."),
        .aiRating = 1,
    },

    [ABILITY_STEADFAST] =
    {
        .name = _("Steadfast"),
        .description = COMPOUND_STRING("Flinching raises Speed two stages."),
        .aiRating = 2,
    },

    [ABILITY_SNOW_CLOAK] =
    {
        .name = _("Snow Cloak"),
        .description = COMPOUND_STRING(
        #if B_PREFERRED_ICE_WEATHER == B_ICE_WEATHER_HAIL
            "Boosts evasion in hail."),
        #elif B_PREFERRED_ICE_WEATHER == B_ICE_WEATHER_SNOW
            "Boosts evasion in snow."),
        #else
            "Ups evasion in hail or snow."),
        #endif
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_GLUTTONY] =
    {
        .name = _("Gluttony"),
        .description = COMPOUND_STRING("Eats Berries at half HP."),
        .aiRating = 3,
    },

    [ABILITY_ANGER_POINT] =
    {
        .name = _("Anger Point"),
        .description = COMPOUND_STRING("Maxes Attack when crit."),
        .aiRating = 4,
    },

    [ABILITY_UNBURDEN] =
    {
        .name = _("Unburden"),
        .description = COMPOUND_STRING("Doubles Speed after losing or using its held item."),
        .aiRating = 7,
    },

    [ABILITY_HEATPROOF] =
    {
        .name = _("Heatproof"),
        .description = COMPOUND_STRING("Halves Fire damage and reduces burn damage."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_SIMPLE] =
    {
        .name = _("Simple"),
        .description = COMPOUND_STRING("Doubles stat changes."),
        .aiRating = 8,
        .breakable = TRUE,
    },

    [ABILITY_DRY_SKIN] =
    {
        .name = _("Dry Skin"),
        .description = COMPOUND_STRING("Absorbs Water to heal. Rain heals, sun drains HP, and Fire hits harder."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_DOWNLOAD] =
    {
        .name = _("Download"),
        .description = COMPOUND_STRING("Raises Attack or Sp. Atk based on the foes' lower defense."),
        .aiRating = 7,
    },

    [ABILITY_IRON_FIST] =
    {
        .name = _("Iron Fist"),
        .description = COMPOUND_STRING("Boosts punching moves by 30%."),
        .aiRating = 6,
    },

    [ABILITY_POISON_HEAL] =
    {
        .name = _("Poison Heal"),
        .description = COMPOUND_STRING("Poison restores HP instead of dealing damage."),
        .aiRating = 8,
    },

    [ABILITY_ADAPTABILITY] =
    {
        .name = _("Adaptability"),
        .description = COMPOUND_STRING("Increases the damage bonus for moves that match its type."),
        .aiRating = 8,
    },

    [ABILITY_SKILL_LINK] =
    {
        .name = _("Skill Link"),
        .description = COMPOUND_STRING("Maxes multistrike hits."),
        .aiRating = 7,
    },

    [ABILITY_HYDRATION] =
    {
        .name = _("Hydration"),
        .description = COMPOUND_STRING("Rain cures status and restores one-sixteenth max HP each turn."),
        .aiRating = 4,
    },

    [ABILITY_SOLAR_POWER] =
    {
        .name = _("Solar Power"),
        .description = COMPOUND_STRING("Boosts Sp. Atk in sun but loses HP each turn."),
        .aiRating = 3,
    },

    [ABILITY_QUICK_FEET] =
    {
        .name = _("Quick Feet"),
        .description = COMPOUND_STRING("Boosts Speed while statused and ignores paralysis's Speed drop."),
        .aiRating = 5,
    },

    [ABILITY_NORMALIZE] =
    {
        .name = _("Normalize"),
        .description = COMPOUND_STRING("Moves turn Normal and gain 50%."),
        .aiRating = -1,
    },

    [ABILITY_SNIPER] =
    {
        .name = _("Sniper"),
        .description = COMPOUND_STRING("Powers up critical hits."),
        .aiRating = 3,
    },

    [ABILITY_MAGIC_GUARD] =
    {
        .name = _("Magic Guard"),
        .description = COMPOUND_STRING("Only damaged by attacks."),
        .aiRating = 9,
    },

    [ABILITY_NO_GUARD] =
    {
        .name = _("No Guard"),
        .description = COMPOUND_STRING("Moves by or against this Pokémon always hit."),
        .aiRating = 8,
    },

    [ABILITY_STALL] =
    {
        .name = _("Stall"),
        .description = COMPOUND_STRING("Acts last at equal priority but deals double damage."),
        .aiRating = -1,
    },

    [ABILITY_TECHNICIAN] =
    {
        .name = _("Technician"),
        .description = COMPOUND_STRING("Powers up moves with 60 base power or less."),
        .aiRating = 8,
    },

    [ABILITY_LEAF_GUARD] =
    {
        .name = _("Leaf Guard"),
        .description = COMPOUND_STRING("Blocks status in sunlight."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_KLUTZ] =
    {
        .name = _("Klutz"),
        .description = COMPOUND_STRING("Can't use held items."),
        .aiRating = -1,
    },

    [ABILITY_MOLD_BREAKER] =
    {
        .name = _("Mold Breaker"),
        .description = COMPOUND_STRING("Moves ignore Abilities."),
        .aiRating = 7,
    },

    [ABILITY_SUPER_LUCK] =
    {
        .name = _("Super Luck"),
        .description = COMPOUND_STRING("Raises critical-hit ratio."),
        .aiRating = 3,
    },

    [ABILITY_AFTERMATH] =
    {
        .name = _("Aftermath"),
        .description = COMPOUND_STRING("Hurts attackers that KO this Pokémon with contact."),
        .aiRating = 5,
    },

    [ABILITY_ANTICIPATION] =
    {
        .name = _("Anticipation"),
        .description = COMPOUND_STRING("This Pokémon reveals the first dangerous move found on entry."),
        .aiRating = 2,
    },

    [ABILITY_FOREWARN] =
    {
        .name = _("Forewarn"),
        .description = COMPOUND_STRING("Reveals a foe's strongest move on entry."),
        .aiRating = 2,
    },

    [ABILITY_UNAWARE] =
    {
        .name = _("Unaware"),
        .description = COMPOUND_STRING("Ignores other Pokémon's stat stages when attacking or defending."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_TINTED_LENS] =
    {
        .name = _("Tinted Lens"),
        .description = COMPOUND_STRING("Doubles damage from resisted moves."),
        .aiRating = 7,
    },

    [ABILITY_FILTER] =
    {
        .name = _("Filter"),
        .description = COMPOUND_STRING("Reduces damage from super-effective hits."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_SLOW_START] =
    {
        .name = _("Slow Start"),
        .description = COMPOUND_STRING("Halves Attack and Speed for its first two turns on the field."),
        .aiRating = -2,
    },

    [ABILITY_SCRAPPY] =
    {
        .name = _("Scrappy"),
        .description = COMPOUND_STRING("Normal and Fighting moves hit Ghosts. Blocks Intimidate."),
        .aiRating = 6,
    },

    [ABILITY_STORM_DRAIN] =
    {
        .name = _("Storm Drain"),
        .description = COMPOUND_STRING(
        #if B_REDIRECT_ABILITY_IMMUNITY >= GEN_4
            "Redirects and absorbs Water moves to raise Sp. Atk."),
        #else
            "Draws Water-type moves."),
        #endif
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_ICE_BODY] =
    {
        .name = _("Ice Body"),
        .description = COMPOUND_STRING("Ice weather heals 1/8 max HP."),
        .aiRating = 3,
    },

    [ABILITY_SOLID_ROCK] =
    {
        .name = _("Solid Rock"),
        .description = COMPOUND_STRING("Reduces damage from super-effective hits."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_SNOW_WARNING] =
    {
        .name = _("Snow Warning"),
    #if B_SNOW_WARNING >= GEN_9
        .description = COMPOUND_STRING("Sets snow on entry."),
    #else
        .description = COMPOUND_STRING("Sets hail on entry."),
    #endif
        .aiRating = 8,
    },

    [ABILITY_HONEY_GATHER] =
    {
        .name = _("Honey Gather"),
        .description = COMPOUND_STRING("Lowers foes' Speed and evasion on entry once per battle."),
        .aiRating = 0,
    },

    [ABILITY_FRISK] =
    {
        .name = _("Frisk"),
        .description = COMPOUND_STRING("Reveals foes' held items on entry."),
        .aiRating = 3,
    },

    [ABILITY_RECKLESS] =
    {
        .name = _("Reckless"),
        .description = COMPOUND_STRING("Powers up recoil moves."),
        .aiRating = 6,
    },

    [ABILITY_MULTITYPE] =
    {
        .name = _("Multitype"),
        .description = COMPOUND_STRING("Changes its type to match its held Plate."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = B_UPDATED_ABILITY_DATA >= GEN_5,
    },

    [ABILITY_FLOWER_GIFT] =
    {
        .name = _("Flower Gift"),
        .description = COMPOUND_STRING("Sun boosts Attack and Sp. Atk for this Pokémon and its ally."),
        .aiRating = 4,
        .cantBeCopied = TRUE,
        .cantBeTraced = B_UPDATED_ABILITY_DATA >= GEN_5,
        .breakable = TRUE,
    },

    [ABILITY_BAD_DREAMS] =
    {
        .name = _("Bad Dreams"),
        .description = COMPOUND_STRING("Damages sleeping foes."),
        .aiRating = 4,
    },

    [ABILITY_PICKPOCKET] =
    {
        .name = _("Pickpocket"),
        .description = COMPOUND_STRING("Steals a target's item by hitting it with contact."),
        .aiRating = 3,
    },

    [ABILITY_SHEER_FORCE] =
    {
        .name = _("Sheer Force"),
        .description = COMPOUND_STRING("Boosts moves with added effects and removes those effects."),
        .aiRating = 8,
    },

    [ABILITY_CONTRARY] =
    {
        .name = _("Contrary"),
        .description = COMPOUND_STRING("Reverses stat changes."),
        .aiRating = 8,
        .breakable = TRUE,
    },

    [ABILITY_UNNERVE] =
    {
        .name = _("Unnerve"),
        .description = COMPOUND_STRING("Foes can't eat Berries."),
        .aiRating = 3,
    },

    [ABILITY_DEFIANT] =
    {
        .name = _("Defiant"),
        .description = COMPOUND_STRING("Sharply raises Attack when a foe lowers its stats."),
        .aiRating = 5,
    },

    [ABILITY_DEFEATIST] =
    {
        .name = _("Defeatist"),
        .description = COMPOUND_STRING("Cuts offenses at 1/4 HP or less."),
        .aiRating = -1,
    },

    [ABILITY_CURSED_BODY] =
    {
        .name = _("Cursed Body"),
        .description = COMPOUND_STRING("Taking a hit may disable the attacker's move."),
        .aiRating = 4,
    },

    [ABILITY_HEALER] =
    {
        .name = _("Healer"),
        .description = COMPOUND_STRING("May cure ally's status."),
        .aiRating = 0,
    },

    [ABILITY_FRIEND_GUARD] =
    {
        .name = _("Friend Guard"),
        .description = COMPOUND_STRING("Reduces damage to allies."),
        .aiRating = 0,
        .breakable = TRUE,
    },

    [ABILITY_WEAK_ARMOR] =
    {
        .name = _("Weak Armor"),
        .description = COMPOUND_STRING("Physical hits lower Defense and sharply raise Speed."),
        .aiRating = 2,
    },

    [ABILITY_HEAVY_METAL] =
    {
        .name = _("Heavy Metal"),
        .description = COMPOUND_STRING("Doubles weight."),
        .aiRating = -1,
        .breakable = TRUE,
    },

    [ABILITY_LIGHT_METAL] =
    {
        .name = _("Light Metal"),
        .description = COMPOUND_STRING("Halves weight."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_MULTISCALE] =
    {
        .name = _("Multiscale"),
        .description = COMPOUND_STRING("Halves damage taken at full HP."),
        .aiRating = 8,
        .breakable = TRUE,
    },

    [ABILITY_TOXIC_BOOST] =
    {
        .name = _("Toxic Boost"),
        .description = COMPOUND_STRING("Poison doubles physical move power."),
        .aiRating = 6,
    },

    [ABILITY_FLARE_BOOST] =
    {
        .name = _("Flare Boost"),
        .description = COMPOUND_STRING("Burn doubles special move power."),
        .aiRating = 5,
    },

    [ABILITY_HARVEST] =
    {
        .name = _("Harvest"),
        .description = COMPOUND_STRING("May recover a used Berry. Always does so in sun."),
        .aiRating = 5,
    },

    [ABILITY_TELEPATHY] =
    {
        .name = _("Telepathy"),
        .description = COMPOUND_STRING("Avoids damage from its ally's attacks."),
        .aiRating = 0,
        .breakable = TRUE,
    },

    [ABILITY_MOODY] =
    {
        .name = _("Moody"),
        .description = COMPOUND_STRING("Raises one random stat and lowers another each turn."),
        .aiRating = 10,
    },

    [ABILITY_OVERCOAT] =
    {
        .name = _("Overcoat"),
        .description = COMPOUND_STRING(
        #if B_POWDER_OVERCOAT >= GEN_6
            "Blocks weather and powder."),
        #else
            "Prevents weather damage."),
        #endif
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_POISON_TOUCH] =
    {
        .name = _("Poison Touch"),
        .description = COMPOUND_STRING("Contact moves may poison."),
        .aiRating = 4,
    },

    [ABILITY_REGENERATOR] =
    {
        .name = _("Regenerator"),
        .description = COMPOUND_STRING("Restores HP upon switch."),
        .aiRating = 8,
    },

    [ABILITY_BIG_PECKS] =
    {
        .name = _("Big Pecks"),
        .description = COMPOUND_STRING("Physical Flying moves gain accuracy and crit rate."),
        .aiRating = 1,
        .breakable = TRUE,
    },

    [ABILITY_SAND_RUSH] =
    {
        .name = _("Sand Rush"),
        .description = COMPOUND_STRING("Doubles Speed in sandstorm and prevents sand damage."),
        .aiRating = 6,
    },

    [ABILITY_WONDER_SKIN] =
    {
        .name = _("Wonder Skin"),
        .description = COMPOUND_STRING("Lowers the accuracy of incoming status moves."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_ANALYTIC] =
    {
        .name = _("Analytic"),
        .description = COMPOUND_STRING("Boosts power if last to act."),
        .aiRating = 5,
    },

    [ABILITY_ILLUSION] =
    {
        .name = _("Illusion"),
        .description = COMPOUND_STRING("Appears as the last healthy Pokémon in its party."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
    },

    [ABILITY_IMPOSTER] =
    {
        .name = _("Imposter"),
        .description = COMPOUND_STRING("Transforms into the facing foe on entry."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeTraced = TRUE,
    },

    [ABILITY_INFILTRATOR] =
    {
        .name = _("Infiltrator"),
        .description = COMPOUND_STRING("Moves bypass screens, Safeguard, and Substitute."),
        .aiRating = 6,
    },

    [ABILITY_MUMMY] =
    {
        .name = _("Mummy"),
        .description = COMPOUND_STRING("Contact attackers gain Mummy."),
        .aiRating = 5,
    },

    [ABILITY_MOXIE] =
    {
        .name = _("Moxie"),
        .description = COMPOUND_STRING("Raises Attack after KOs."),
        .aiRating = 7,
    },

    [ABILITY_JUSTIFIED] =
    {
        .name = _("Justified"),
        .description = COMPOUND_STRING("Taking Dark damage raises Attack and Sp. Atk."),
        .aiRating = 4,
    },

    [ABILITY_RATTLED] =
    {
        .name = _("Rattled"),
        .description = COMPOUND_STRING("Gains Speed from Dark, Ghost, and Bug hits or Intimidate."),
        .aiRating = 3,
    },

    [ABILITY_MAGIC_BOUNCE] =
    {
        .name = _("Magic Bounce"),
        .description = COMPOUND_STRING("Reflects status moves."),
        .aiRating = 9,
        .breakable = TRUE,
    },

    [ABILITY_SAP_SIPPER] =
    {
        .name = _("Sap Sipper"),
        .description = COMPOUND_STRING("Absorbs Grass moves to raise Attack."),
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_PRANKSTER] =
    {
        .name = _("Prankster"),
        .description = COMPOUND_STRING("Status moves have priority."),
        .aiRating = 8,
    },

    [ABILITY_SAND_FORCE] =
    {
        .name = _("Sand Force"),
        .description = COMPOUND_STRING("Boosts Rock, Ground, and Steel moves in sandstorm."),
        .aiRating = 4,
    },

    [ABILITY_IRON_BARBS] =
    {
        .name = _("Iron Barbs"),
        .description = COMPOUND_STRING("Damages attackers on contact."),
        .aiRating = 6,
    },

    [ABILITY_ZEN_MODE] =
    {
        .name = _("Zen Mode"),
        .description = COMPOUND_STRING("Enters Zen Mode when sent out."),
        .aiRating = -1,
        .cantBeCopied = TRUE,
        .cantBeSwapped = B_UPDATED_ABILITY_DATA >= GEN_7,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = B_UPDATED_ABILITY_DATA >= GEN_7,
        .cantBeOverwritten = B_UPDATED_ABILITY_DATA >= GEN_7,
        .failsOnImposter = TRUE,
    },

    [ABILITY_VICTORY_STAR] =
    {
        .name = _("Victory Star"),
        .description = COMPOUND_STRING("Boosts its own and its allies' accuracy."),
        .aiRating = 6,
    },

    [ABILITY_TURBOBLAZE] =
    {
        .name = _("Turboblaze"),
        .description = COMPOUND_STRING("Moves ignore Abilities."),
        .aiRating = 7,
    },

    [ABILITY_TERAVOLT] =
    {
        .name = _("Teravolt"),
        .description = COMPOUND_STRING("Moves ignore Abilities."),
        .aiRating = 7,
    },

    [ABILITY_AROMA_VEIL] =
    {
        .name = _("Aroma Veil"),
        .description = COMPOUND_STRING("Protects its side from effects like Taunt and Encore."),
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_FLOWER_VEIL] =
    {
        .name = _("Flower Veil"),
        .description = COMPOUND_STRING("Guards this Pokémon and Grass allies from status and foe stat drops."),
        .aiRating = 0,
        .breakable = TRUE,
    },

    [ABILITY_CHEEK_POUCH] =
    {
        .name = _("Cheek Pouch"),
        .description = COMPOUND_STRING("Eating a Berry restores HP."),
        .aiRating = 4,
    },

    [ABILITY_PROTEAN] =
    {
        .name = _("Protean"),
        .description = COMPOUND_STRING("Changes type to match its move."),
        .aiRating = 8,
    },

    [ABILITY_FUR_COAT] =
    {
        .name = _("Fur Coat"),
        .description = COMPOUND_STRING("Doubles Defense against physical damage."),
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_MAGICIAN] =
    {
        .name = _("Magic Show"),
        .description = COMPOUND_STRING("Sets Magic Room on entry."),
        .aiRating = 3,
    },

    [ABILITY_BULLETPROOF] =
    {
        .name = _("Bulletproof"),
        .description = COMPOUND_STRING("Blocks ball and bomb moves."),
        .breakable = TRUE,
        .aiRating = 7,
    },

    [ABILITY_COMPETITIVE] =
    {
        .name = _("Competitive"),
        .description = COMPOUND_STRING("Sharply raises Sp. Atk when a foe lowers its stats."),
        .aiRating = 5,
    },

    [ABILITY_STRONG_JAW] =
    {
        .name = _("Strong Jaw"),
        .description = COMPOUND_STRING("Boosts biting moves."),
        .aiRating = 6,
    },

    [ABILITY_REFRIGERATE] =
    {
        .name = _("Refrigerate"),
        .description = COMPOUND_STRING("Boosts Normal moves and turns them Ice-type."),
        .aiRating = 8,
    },

    [ABILITY_SWEET_VEIL] =
    {
        .name = _("Sweet Veil"),
        .description = COMPOUND_STRING("This Pokémon and its allies can't fall asleep."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_STANCE_CHANGE] =
    {
        .name = _("Stance Change"),
        .description = COMPOUND_STRING("Attacks trigger Blade Forme. King's Shield restores Shield Forme."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_GALE_WINGS] =
    {
        .name = _("Gale Wings"),
        .description = COMPOUND_STRING(
        #if B_GALE_WINGS >= GEN_7
            "Flying moves gain priority at full HP."),
        #else
            "Flying moves gain priority."),
        #endif
        .aiRating = 6,
    },

    [ABILITY_MEGA_LAUNCHER] =
    {
        .name = _("Mega Launcher"),
        .description = COMPOUND_STRING("Powers up pulse moves."),
        .aiRating = 7,
    },

    [ABILITY_GRASS_PELT] =
    {
        .name = _("Grass Pelt"),
        .description = COMPOUND_STRING("Doubles Defense in Grassy Terrain."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_SYMBIOSIS] =
    {
        .name = _("Symbiosis"),
        .description = COMPOUND_STRING("Passes its held item to an ally that uses up theirs."),
        .aiRating = 0,
    },

    [ABILITY_TOUGH_CLAWS] =
    {
        .name = _("Tough Claws"),
        .description = COMPOUND_STRING("Powers up contact moves."),
        .aiRating = 7,
    },

    [ABILITY_PIXILATE] =
    {
        .name = _("Pixilate"),
        .description = COMPOUND_STRING("Boosts Normal moves and turns them Fairy-type."),
        .aiRating = 8,
    },

    [ABILITY_GOOEY] =
    {
        .name = _("Gooey"),
        .description = COMPOUND_STRING("Contact lowers foe's Speed."),
        .aiRating = 5,
    },

    [ABILITY_AERILATE] =
    {
        .name = _("Aerilate"),
        .description = COMPOUND_STRING("Boosts Normal moves and turns them Flying-type."),
        .aiRating = 8,
    },

    [ABILITY_PARENTAL_BOND] =
    {
        .name = _("Parental Bond"),
        .description = COMPOUND_STRING("Single-hit attacks strike twice. The second hit is weaker."),
        .aiRating = 10,
    },

    [ABILITY_DARK_AURA] =
    {
        .name = _("Dark Aura"),
        .description = COMPOUND_STRING("Ups all Dark-type moves."),
        .aiRating = 6,
        .breakable = B_UPDATED_ABILITY_DATA < GEN_8,
    },

    [ABILITY_FAIRY_AURA] =
    {
        .name = _("Fairy Aura"),
        .description = COMPOUND_STRING("Ups all Fairy-type moves."),
        .aiRating = 6,
        .breakable = B_UPDATED_ABILITY_DATA < GEN_8,
    },

    [ABILITY_AURA_BREAK] =
    {
        .name = _("Aura Break"),
        .description = COMPOUND_STRING("Makes Dark and Fairy Aura weaken those types instead."),
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_PRIMORDIAL_SEA] =
    {
        .name = _("Primordial Sea"),
        .description = COMPOUND_STRING("Sets heavy rain on entry. Fire attacks fail under it."),
        .aiRating = 10,
    },

    [ABILITY_DESOLATE_LAND] =
    {
        .name = _("Desolate Land"),
        .description = COMPOUND_STRING("Sets extreme sun on entry. Water attacks fail under it."),
        .aiRating = 10,
    },

    [ABILITY_DELTA_STREAM] =
    {
        .name = _("Delta Stream"),
        .description = COMPOUND_STRING("Sets strong winds that protect Flying types from their type weaknesses."),
        .aiRating = 10,
    },

    [ABILITY_STAMINA] =
    {
        .name = _("Stamina"),
        .description = COMPOUND_STRING("Raises Defense when hit."),
        .aiRating = 6,
    },

    [ABILITY_WIMP_OUT] =
    {
        .name = _("Wimp Out"),
        .description = COMPOUND_STRING("Flees when HP drops to 1/4 or less."),
        .aiRating = 3,
    },

    [ABILITY_EMERGENCY_EXIT] =
    {
        .name = _("Emergency Exit"),
        .description = COMPOUND_STRING("Exits when HP drops to 1/4 or less."),
        .aiRating = 3,
    },

    [ABILITY_WATER_COMPACTION] =
    {
        .name = _("Water Compaction"),
        .description = COMPOUND_STRING("Absorbs Water moves to sharply raise Defense."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_MERCILESS] =
    {
        .name = _("Merciless"),
        .description = COMPOUND_STRING("Always lands critical hits against poisoned targets."),
        .aiRating = 4,
    },

    [ABILITY_SHIELDS_DOWN] =
    {
        .name = _("Shields Down"),
        .description = COMPOUND_STRING("Shell blocks status. This Pokémon enters Core Form below half HP."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_STAKEOUT] =
    {
        .name = _("Stakeout"),
        .description = COMPOUND_STRING("Deals double damage to targets that just switched in."),
        .aiRating = 6,
    },

    [ABILITY_WATER_BUBBLE] =
    {
        .name = _("Water Bubble"),
        .description = COMPOUND_STRING("Doubles Water power, halves Fire damage taken, and blocks burns."),
        .aiRating = 8,
        .breakable = TRUE,
    },

    [ABILITY_STEELWORKER] =
    {
        .name = _("Steelworker"),
        .description = COMPOUND_STRING("Ups Steel-type moves."),
        .aiRating = 6,
    },

    [ABILITY_BERSERK] =
    {
        .name = _("Berserk"),
        .description = COMPOUND_STRING("Raises Sp. Atk when a hit drops this Pokémon to half HP or less."),
        .aiRating = 5,
    },

    [ABILITY_SLUSH_RUSH] =
    {
        .name = _("Slush Rush"),
        .description = COMPOUND_STRING(
        #if B_PREFERRED_ICE_WEATHER == B_ICE_WEATHER_HAIL
            "Boosts Speed in hail."),
        #elif B_PREFERRED_ICE_WEATHER == B_ICE_WEATHER_SNOW
            "Boosts Speed in snow."),
        #else
            "Ups Speed in hail or snow."),
        #endif
        .aiRating = 5,
    },

    [ABILITY_LONG_REACH] =
    {
        .name = _("Long Reach"),
        .description = COMPOUND_STRING("Moves don't make contact."),
        .aiRating = 3,
    },

    [ABILITY_LIQUID_VOICE] =
    {
        .name = _("Liquid Voice"),
        .description = COMPOUND_STRING("Sound moves become Water."),
        .aiRating = 5,
    },

    [ABILITY_TRIAGE] =
    {
        .name = _("Triage"),
        .description = COMPOUND_STRING("Healing moves have priority."),
        .aiRating = 7,
    },

    [ABILITY_GALVANIZE] =
    {
        .name = _("Galvanize"),
        .description = COMPOUND_STRING("Boosts Normal moves and turns them Electric-type."),
        .aiRating = 8,
    },

    [ABILITY_SURGE_SURFER] =
    {
        .name = _("Surge Surfer"),
        .description = COMPOUND_STRING("Doubles Speed in any terrain."),
        .aiRating = 4,
    },

    [ABILITY_SCHOOLING] =
    {
        .name = _("Schooling"),
        .description = COMPOUND_STRING("Forms a school with enough HP, then breaks up at low HP."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_DISGUISE] =
    {
        .name = _("Disguise"),
        .description = COMPOUND_STRING("Its disguise absorbs the first damaging hit."),
        .aiRating = 8,
        .breakable = TRUE,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_BATTLE_BOND] =
    {
        .name = _("Battle Bond"),
        .description = COMPOUND_STRING(
        #if B_BATTLE_BOND >= GEN_9
            "The first KO raises Attack, Sp. Atk, and Speed."),
        #else
            "Changes form after knocking out a foe."),
        #endif
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_POWER_CONSTRUCT] =
    {
        .name = _("Power Construct"),
        .description = COMPOUND_STRING("Becomes Complete Forme at half HP or less."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_CORROSION] =
    {
        .name = _("Corrosion"),
        .description = COMPOUND_STRING("Poison moves hit Steel neutrally. Can poison Steel and Poison types."),
        .aiRating = 5,
    },

    [ABILITY_COMATOSE] =
    {
        .name = _("Comatose"),
        .description = COMPOUND_STRING("Counts as asleep but can act and can't gain other status."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_QUEENLY_MAJESTY] =
    {
        .name = _("Queenly Majesty"),
        .description = COMPOUND_STRING("Blocks opposing priority moves aimed at its side."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_INNARDS_OUT] =
    {
        .name = _("Innards Out"),
        .description = COMPOUND_STRING("If this Pokémon is KO'd, the attacker takes the final hit's HP loss."),
        .aiRating = 5,
    },

    [ABILITY_DANCER] =
    {
        .name = _("Dancer"),
        .description = COMPOUND_STRING("Copies another Pokémon's dance without spending its turn."),
        .aiRating = 5,
    },

    [ABILITY_BATTERY] =
    {
        .name = _("Battery"),
        .description = COMPOUND_STRING("Boosts the power of its ally's special moves."),
        .aiRating = 0,
    },

    [ABILITY_FLUFFY] =
    {
        .name = _("Fluffy"),
        .description = COMPOUND_STRING("Halves contact damage and doubles Fire damage taken."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_DAZZLING] =
    {
        .name = _("Dazzling"),
        .description = COMPOUND_STRING("Blocks opposing priority moves aimed at its side."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_SOUL_HEART] =
    {
        .name = _("Soul-Heart"),
        .description = COMPOUND_STRING("Raises Sp. Atk whenever another Pokémon faints."),
        .aiRating = 7,
    },

    [ABILITY_TANGLING_HAIR] =
    {
        .name = _("Tangling Hair"),
        .description = COMPOUND_STRING("Contact lowers foe's Speed."),
        .aiRating = 5,
    },

    [ABILITY_RECEIVER] =
    {
        .name = _("Receiver"),
        .description = COMPOUND_STRING("Copies fainted ally Ability."),
        .aiRating = 0,
        .cantBeCopied = TRUE,
        .cantBeTraced = TRUE,
    },

    [ABILITY_POWER_OF_ALCHEMY] =
    {
        .name = _("Power Of Alchemy"),
        .description = COMPOUND_STRING("Copies fainted ally Ability."),
        .aiRating = 0,
        .cantBeCopied = TRUE,
        .cantBeTraced = TRUE,
    },

    [ABILITY_BEAST_BOOST] =
    {
        .name = _("Beast Boost"),
        .description = COMPOUND_STRING("Raises best stat after KOs."),
        .aiRating = 7,
    },

    [ABILITY_RKS_SYSTEM] =
    {
        .name = _("RKS System"),
        .description = COMPOUND_STRING("Changes its type to match its held Memory."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_ELECTRIC_SURGE] =
    {
        .name = _("Electric Surge"),
        .description = COMPOUND_STRING("Sets Electric Terrain on entry."),
        .aiRating = 8,
    },

    [ABILITY_PSYCHIC_SURGE] =
    {
        .name = _("Psychic Surge"),
        .description = COMPOUND_STRING("Sets Psychic Terrain on entry."),
        .aiRating = 8,
    },

    [ABILITY_MISTY_SURGE] =
    {
        .name = _("Misty Surge"),
        .description = COMPOUND_STRING("Sets Misty Terrain on entry."),
        .aiRating = 8,
    },

    [ABILITY_GRASSY_SURGE] =
    {
        .name = _("Grassy Surge"),
        .description = COMPOUND_STRING("Sets Grassy Terrain on entry."),
        .aiRating = 8,
    },

    [ABILITY_FULL_METAL_BODY] =
    {
        .name = _("Full Metal Body"),
        .description = COMPOUND_STRING("Prevents other Pokémon from lowering its stats."),
        .aiRating = 4,
    },

    [ABILITY_SHADOW_SHIELD] =
    {
        .name = _("Shadow Shield"),
        .description = COMPOUND_STRING("Halves damage taken at full HP."),
        .aiRating = 8,
    },

    [ABILITY_PRISM_ARMOR] =
    {
        .name = _("Prism Armor"),
        .description = COMPOUND_STRING("Reduces damage from super-effective hits."),
        .aiRating = 6,
    },

    [ABILITY_NEUROFORCE] =
    {
        .name = _("Neuroforce"),
        .description = COMPOUND_STRING("Boosts damage from super-effective hits."),
        .aiRating = 6,
    },

    [ABILITY_INTREPID_SWORD] =
    {
        .name = _("Intrepid Sword"),
        .description = COMPOUND_STRING(
        #if B_INTREPID_SWORD >= GEN_9
            "Ups Attack on entry once."),
        #else
            "Raises Attack on entry."),
        #endif
        .aiRating = 3,
    },

    [ABILITY_DAUNTLESS_SHIELD] =
    {
        .name = _("Dauntless Shield"),
        .description = COMPOUND_STRING(
        #if B_DAUNTLESS_SHIELD >= GEN_9
            "Ups Defense on entry once."),
        #else
            "Raises Defense on entry."),
        #endif
        .aiRating = 3,
    },

    [ABILITY_LIBERO] =
    {
        .name = _("Libero"),
        .description = COMPOUND_STRING("Changes type to match its move."),
    },

    [ABILITY_BALL_FETCH] =
    {
        .name = _("Ball Fetch"),
        .description = COMPOUND_STRING("Recovers a failed throw. Hits foes caught in a different Ball harder."),
        .aiRating = 0,
    },

    [ABILITY_COTTON_DOWN] =
    {
        .name = _("Cotton Down"),
        .description = COMPOUND_STRING("Lowers others' Speed if hit."),
        .aiRating = 3,
    },

    [ABILITY_PROPELLER_TAIL] =
    {
        .name = _("Propeller Tail"),
        .description = COMPOUND_STRING("Ignores foes' move-drawing."),
        .aiRating = 2,
    },

    [ABILITY_MIRROR_ARMOR] =
    {
        .name = _("Mirror Armor"),
        .description = COMPOUND_STRING("Reflects stat drops back at their source."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_GULP_MISSILE] =
    {
        .name = _("Gulp Missile"),
        .description = COMPOUND_STRING("Surf or Dive loads a catch. When hit, this Pokémon spits back."),
        .aiRating = 3,
        .cantBeSwapped = B_UPDATED_ABILITY_DATA < GEN_9,
        .cantBeCopied = B_UPDATED_ABILITY_DATA < GEN_9,
        .cantBeTraced = B_UPDATED_ABILITY_DATA < GEN_9,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_STALWART] =
    {
        .name = _("Stalwart"),
        .description = COMPOUND_STRING("Ignores foes' move-drawing."),
        .aiRating = 2,
    },

    [ABILITY_STEAM_ENGINE] =
    {
        .name = _("Steam Engine"),
        .description = COMPOUND_STRING("Absorbs Fire and Water moves to max out Speed."),
        .aiRating = 3,
        .breakable = TRUE,
    },

    [ABILITY_PUNK_ROCK] =
    {
        .name = _("Punk Rock"),
        .description = COMPOUND_STRING("Boosts sound moves and reduces sound damage taken."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_SAND_SPIT] =
    {
        .name = _("Sand Spit"),
        .description = COMPOUND_STRING("Summons a sandstorm if hit."),
        .aiRating = 5,
    },

    [ABILITY_ICE_SCALES] =
    {
        .name = _("Ice Scales"),
        .description = COMPOUND_STRING("Halves damage from special moves."),
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_RIPEN] =
    {
        .name = _("Ripen"),
        .description = COMPOUND_STRING("Doubles Berry effects."),
        .aiRating = 4,
    },

    [ABILITY_ICE_FACE] =
    {
        .name = _("Ice Face"),
        .description = COMPOUND_STRING(
        #if B_PREFERRED_ICE_WEATHER == B_ICE_WEATHER_HAIL
            "Blocks one physical hit. Hail restores the ice face."),
        #elif B_PREFERRED_ICE_WEATHER == B_ICE_WEATHER_SNOW
            "Blocks one physical hit. Snow restores the ice face."),
        #else
            "Blocks one physical hit. Snow or hail restores the ice face."),
        #endif
        .aiRating = 4,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .breakable = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_POWER_SPOT] =
    {
        .name = _("Power Spot"),
        .description = COMPOUND_STRING("Powers up ally's moves."),
        .aiRating = 2,
    },

    [ABILITY_MIMICRY] =
    {
        .name = _("Mimicry"),
        .description = COMPOUND_STRING("Matches its type to the terrain and gains evasion while terrain is active."),
        .aiRating = 2,
        .breakable = TRUE,
    },

    [ABILITY_SCREEN_CLEANER] =
    {
        .name = _("Screen Cleaner"),
        .description = COMPOUND_STRING("Clears both sides' screens on entry."),
        .aiRating = 3,
    },

    [ABILITY_STEELY_SPIRIT] =
    {
        .name = _("Steely Spirit"),
        .description = COMPOUND_STRING("Boosts Steel moves for this Pokémon and its allies."),
        .aiRating = 2,
    },

    [ABILITY_PERISH_BODY] =
    {
        .name = _("Perish Body"),
        .description = COMPOUND_STRING("Contact starts a Perish Song countdown for the attacker."),
        .aiRating = -1,
    },

    [ABILITY_WANDERING_SPIRIT] =
    {
        .name = _("Wandering Spirit"),
        .description = COMPOUND_STRING("Swaps Abilities on contact."),
        .aiRating = 2,
    },

    [ABILITY_GORILLA_TACTICS] =
    {
        .name = _("Gorilla Tactics"),
        .description = COMPOUND_STRING("Boosts Attack and locks this Pokémon into its first move."),
        .aiRating = 4,
    },

    [ABILITY_NEUTRALIZING_GAS] =
    {
        .name = _("Neutralizing Gas"),
        .description = COMPOUND_STRING("Nullifies others' Abilities."),
        .aiRating = 5,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_PASTEL_VEIL] =
    {
        .name = _("Pastel Veil"),
        .description = COMPOUND_STRING("Prevents and cures poison on its side."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_HUNGER_SWITCH] =
    {
        .name = _("Hunger Switch"),
        .description = COMPOUND_STRING("Changes form every turn."),
        .aiRating = 2,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_QUICK_DRAW] =
    {
        .name = _("Quick Draw"),
        .description = COMPOUND_STRING("Occasionally moves first."),
        .aiRating = 4,
    },

    [ABILITY_UNSEEN_FIST] =
    {
        .name = _("Unseen Fist"),
        .description = COMPOUND_STRING("Contact evades protection."),
        .aiRating = 6,
    },

    [ABILITY_CURIOUS_MEDICINE] =
    {
        .name = _("Curious Medicine"),
        .description = COMPOUND_STRING("Cures its ally's status and resets its stat stages on entry."),
        .aiRating = 3,
    },

    [ABILITY_TRANSISTOR] =
    {
        .name = _("Transistor"),
        .description = COMPOUND_STRING("Ups Electric-type moves."),
        .aiRating = 6,
    },

    [ABILITY_DRAGONS_MAW] =
    {
        .name = _("Dragon's Maw"),
        .description = COMPOUND_STRING("Ups Dragon-type moves."),
        .aiRating = 6,
    },

    [ABILITY_CHILLING_NEIGH] =
    {
        .name = _("Chilling Neigh"),
        .description = COMPOUND_STRING("Raises Attack after KOs."),
        .aiRating = 7,
    },

    [ABILITY_GRIM_NEIGH] =
    {
        .name = _("Grim Neigh"),
        .description = COMPOUND_STRING("Raises Sp. Atk after KOs."),
        .aiRating = 7,
    },

    [ABILITY_AS_ONE_ICE_RIDER] =
    {
        .name = _("As One"),
        .description = COMPOUND_STRING("Unnerve and Chilling Neigh."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_AS_ONE_SHADOW_RIDER] =
    {
        .name = _("As One"),
        .description = COMPOUND_STRING("Unnerve and Grim Neigh."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_LINGERING_AROMA] =
    {
        .name = _("Lingering Aroma"),
        .description = COMPOUND_STRING("Ability spreads on contact."),
        .aiRating = 5,
    },

    [ABILITY_SEED_SOWER] =
    {
        .name = _("Seed Sower"),
        .description = COMPOUND_STRING("Sets Grassy Terrain when this Pokémon takes a hit."),
        .aiRating = 5,
    },

    [ABILITY_THERMAL_EXCHANGE] =
    {
        .name = _("Thermal Exchange"),
        .description = COMPOUND_STRING("Fire hits raise Attack. Immune to burns."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_ANGER_SHELL] =
    {
        .name = _("Anger Shell"),
        .description = COMPOUND_STRING("At half HP or less, trades defenses for Attack, Sp. Atk, and Speed."),
        .aiRating = 3,
    },

    [ABILITY_PURIFYING_SALT] =
    {
        .name = _("Purifying Salt"),
        .description = COMPOUND_STRING("Blocks status and halves damage from Ghost moves."),
        .aiRating = 6,
        .breakable = TRUE,
    },

    [ABILITY_WELL_BAKED_BODY] =
    {
        .name = _("Well-Baked Body"),
        .description = COMPOUND_STRING("Absorbs Fire moves to sharply raise Defense."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_WIND_RIDER] =
    {
        .name = _("Wind Rider"),
        .description = COMPOUND_STRING("Blocks wind moves. Those moves or Tailwind raise its Attack."),
        .aiRating = 4,
        .breakable = TRUE,
    },

    [ABILITY_GUARD_DOG] =
    {
        .name = _("Guard Dog"),
        .description = COMPOUND_STRING("Intimidate boosts Attack. This Pokémon can't be forced out."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_ROCKY_PAYLOAD] =
    {
        .name = _("Rocky Payload"),
        .description = COMPOUND_STRING("Powers up Rock-type moves."),
        .aiRating = 6,
    },

    [ABILITY_WIND_POWER] =
    {
        .name = _("Wind Power"),
        .description = COMPOUND_STRING("Gains Charge when hit by wind or when its side gains Tailwind."),
        .aiRating = 4,
    },

    [ABILITY_ZERO_TO_HERO] =
    {
        .name = _("Zero to Hero"),
        .description = COMPOUND_STRING("Becomes Hero Form after switching out."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_COMMANDER] =
    {
        .name = _("Commander"),
        .description = COMPOUND_STRING("Joins ally Dondozo on the field and raises all five of its main stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
    },

    [ABILITY_ELECTROMORPHOSIS] =
    {
        .name = _("Electromorphosis"),
        .description = COMPOUND_STRING("Becomes charged when hit."),
        .aiRating = 5,
    },

    [ABILITY_PROTOSYNTHESIS] =
    {
        .name = _("Protosynthesis"),
        .description = COMPOUND_STRING("Sun or Booster Energy raises its best stat."),
        .aiRating = 7,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_QUARK_DRIVE] =
    {
        .name = _("Quark Drive"),
        .description = COMPOUND_STRING("Electric Terrain or Booster Energy raises its best stat."),
        .aiRating = 7,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_GOOD_AS_GOLD] =
    {
        .name = _("Good as Gold"),
        .description = COMPOUND_STRING("Immunity to status moves."),
        .aiRating = 8,
        .breakable = TRUE,
    },

    [ABILITY_VESSEL_OF_RUIN] =
    {
        .name = _("Vessel of Ruin"),
        .description = COMPOUND_STRING("Reduces others' Sp. Atk."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_SWORD_OF_RUIN] =
    {
        .name = _("Sword of Ruin"),
        .description = COMPOUND_STRING("Reduces others' Defense."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_TABLETS_OF_RUIN] =
    {
        .name = _("Tablets of Ruin"),
        .description = COMPOUND_STRING("Reduces others' Attack."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_BEADS_OF_RUIN] =
    {
        .name = _("Beads of Ruin"),
        .description = COMPOUND_STRING("Reduces others' Sp. Def."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_ORICHALCUM_PULSE] =
    {
        .name = _("Orichalcum Pulse"),
        .description = COMPOUND_STRING("Sets sun on entry and raises its Attack in sun."),
        .aiRating = 8,
    },

    [ABILITY_HADRON_ENGINE] =
    {
        .name = _("Hadron Engine"),
        .description = COMPOUND_STRING("Sets Electric Terrain on entry and boosts Sp. Atk in it."),
        .aiRating = 8,
    },

    [ABILITY_OPPORTUNIST] =
    {
        .name = _("Opportunist"),
        .description = COMPOUND_STRING("Copies a foe's stat boost."),
        .aiRating = 5,
    },

    [ABILITY_CUD_CHEW] =
    {
        .name = _("Cud Chew"),
        .description = COMPOUND_STRING("Eats Berry again next turn."),
        .aiRating = 4,
    },

    [ABILITY_SHARPNESS] =
    {
        .name = _("Sharpness"),
        .description = COMPOUND_STRING("Powers up slicing moves."),
        .aiRating = 7,
    },

    [ABILITY_SUPREME_OVERLORD] =
    {
        .name = _("Supreme Overlord"),
        .description = COMPOUND_STRING("Fainted partners up power."),
        .aiRating = 6,
    },

    [ABILITY_COSTAR] =
    {
        .name = _("Costar"),
        .description = COMPOUND_STRING("Copies its ally's stat stages on entry."),
        .aiRating = 5,
    },

    [ABILITY_TOXIC_DEBRIS] =
    {
        .name = _("Toxic Debris"),
        .description = COMPOUND_STRING("Physical hits scatter Toxic Spikes on the opposing side."),
        .aiRating = 4,
    },

    [ABILITY_ARMOR_TAIL] =
    {
        .name = _("Armor Tail"),
        .description = COMPOUND_STRING("Blocks opposing priority moves aimed at its side."),
        .aiRating = 5,
        .breakable = TRUE,
    },

    [ABILITY_EARTH_EATER] =
    {
        .name = _("Earth Eater"),
        .description = COMPOUND_STRING("Absorbs Ground moves to restore HP."),
        .aiRating = 7,
        .breakable = TRUE,
    },

    [ABILITY_MYCELIUM_MIGHT] =
    {
        .name = _("Mycelium Might"),
        .description = COMPOUND_STRING("Boosts Grass/Ground. Status moves act late and bypass Abilities."),
        .aiRating = 2,
    },

    [ABILITY_HOSPITALITY] =
    {
        .name = _("Hospitality"),
        .description = COMPOUND_STRING("Restores ally's HP on entry."),
        .aiRating = 5,
    },

    [ABILITY_MINDS_EYE] =
    {
        .name = _("Mind's Eye"),
        .description = COMPOUND_STRING("Normal/Fighting hit Ghosts. Blocks accuracy drops and ignores evasion."),
        .aiRating = 8,
        .breakable = TRUE,
    },

    [ABILITY_EMBODY_ASPECT_TEAL_MASK] =
    {
        .name = _("Embody Aspect"),
        .description = COMPOUND_STRING("Terastal raises Speed."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_EMBODY_ASPECT_HEARTHFLAME_MASK] =
    {
        .name = _("Embody Aspect"),
        .description = COMPOUND_STRING("Terastal raises Attack."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_EMBODY_ASPECT_WELLSPRING_MASK] =
    {
        .name = _("Embody Aspect"),
        .description = COMPOUND_STRING("Terastal raises Sp. Def."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_EMBODY_ASPECT_CORNERSTONE_MASK] =
    {
        .name = _("Embody Aspect"),
        .description = COMPOUND_STRING("Terastal raises Defense."),
        .aiRating = 6,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_TOXIC_CHAIN] =
    {
        .name = _("Toxic Chain"),
        .description = COMPOUND_STRING("Attacks may badly poison the target."),
        .aiRating = 8,
    },

    [ABILITY_SUPERSWEET_SYRUP] =
    {
        .name = _("Supersweet Syrup"),
        .description = COMPOUND_STRING("Lowers foes' evasion on entry."),
        .aiRating = 5,
    },

    [ABILITY_TERA_SHIFT] =
    {
        .name = _("Tera Shift"),
        .description = COMPOUND_STRING("Changes into Terastal Form on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
        .failsOnImposter = TRUE,
    },

    [ABILITY_TERA_SHELL] =
    {
        .name = _("Tera Shell"),
        .description = COMPOUND_STRING("At full HP, treats incoming non-immune attacks as resisted."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .breakable = TRUE,
    },

    [ABILITY_TERAFORM_ZERO] =
    {
        .name = _("Teraform Zero"),
        .description = COMPOUND_STRING("Clears weather and terrain when this Pokémon Terastallizes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
    },

    [ABILITY_POISON_PUPPETEER] =
    {
        .name = _("Poison Puppeteer"),
        .description = COMPOUND_STRING("Foes poisoned by this Pokémon also become confused."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
    },

    [ABILITY_PIERCING_DRILL] =
    {
        .name = _("Piercing Drill"),
        .description = COMPOUND_STRING("Contact evades protection."),
    },

    [ABILITY_DRAGONIZE] =
    {
        .name = _("Dragonize"),
        .description = COMPOUND_STRING("Boosts Normal moves and turns them Dragon-type."),
    },

    [ABILITY_EELEVATE] =
    {
        .name = _("Eelevate"),
        .description = COMPOUND_STRING("Levitate and Beast Boost."),
    },

    [ABILITY_314] =
    {
        .name = _("-------"),
        .description = COMPOUND_STRING("No special ability."),
    },

    [ABILITY_MEGA_SOL] =
    {
        .name = _("Mega Sol"),
        .description = COMPOUND_STRING("Gains the effects of sunlight without changing the weather."),
    },

    [ABILITY_FIRE_MANE] =
    {
        .name = _("Fire Mane"),
        .description = COMPOUND_STRING("Ups Fire-type moves."),
    },

    [ABILITY_317] =
    {
        .name = _("-------"),
        .description = COMPOUND_STRING("No special ability."),
    },

    [ABILITY_SPICY_SPRAY] =
    {
        .name = _("Spicy Spray"),
        .description = COMPOUND_STRING("Burns attackers that damage this Pokémon."),
    },

    [ABILITY_AURA_GUARD] =
    {
        .name = _("Aura Guard"),
        .description = COMPOUND_STRING("Halves damage taken from contact moves."),
    },

    [ABILITY_GRAVITATION] =
    {
        .name = _("Gravitation"),
        .description = COMPOUND_STRING("Sets Gravity on entry."),
        .aiRating = 6,
    },

    [ABILITY_ECHOING_VOICE] =
    {
        .name = _("Echoing Voice"),
        .description = COMPOUND_STRING("Sound moves echo once."),
        .aiRating = 9,
    },

    [ABILITY_TIME_DOMINUS] =
    {
        .name = _("Time Dominus"),
        .description = COMPOUND_STRING("This Pokémon's field effects last much longer. Skips charging turns."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ILEX_WHIMSY] =
    {
        .name = _("Ilex Whimsy"),
        .description = COMPOUND_STRING("Sets Mist, Safeguard, and Lucky Chant on entry."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_DISTORTION] =
    {
        .name = _("Distortion"),
        .description = COMPOUND_STRING("While active, all attacks are physical or special based on type."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SPACE_DOMINUS] =
    {
        .name = _("Space Dominus"),
        .description = COMPOUND_STRING("Attacks always hit. Moves with a high crit rate bypass Protect."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_OMNIPOTENCE] =
    {
        .name = _("Omnipotence"),
        .description = COMPOUND_STRING("Hits at least neutrally. Pierces Protect at zero or lower priority."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ROOTBOUND] =
    {
        .name = _("Rootbound"),
        .description = COMPOUND_STRING("Gains Ingrain and raises both defenses on entry. Doubles Growth's boosts."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BLAZING_GLORY] =
    {
        .name = _("Blazing Glory"),
        .description = COMPOUND_STRING("Loses HP each turn to raise Attack, Sp. Atk, and Speed."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_QUANTUM_THOUGHT] =
    {
        .name = _("Quantum Thought"),
        .description = COMPOUND_STRING("Attacks always hit and land critical hits."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SHELL_INVERSION] =
    {
        .name = _("Shell Inversion"),
        .description = COMPOUND_STRING("Trades both defenses for Attack, Sp. Atk, and Speed on entry. Blocks flinching."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_STICKY_SPRAY] =
    {
        .name = _("Sticky Spray"),
        .description = COMPOUND_STRING("Sets Sticky Web on entry. Blocks targeted Bug and Poison moves."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PSISIGHT] =
    {
        .name = _("Psisight"),
        .description = COMPOUND_STRING("Compound Eyes. Psychic STAB. Selecting a Psychic move raises Sp. Atk and Sp. Def."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_VICIOUS_STINGS] =
    {
        .name = _("Vicious Stings"),
        .description = COMPOUND_STRING("Merciless. Dark STAB. Dark moves go first at equal priority."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MACH_FLIGHT] =
    {
        .name = _("Mach Flight"),
        .description = COMPOUND_STRING("Doubles Speed. This Pokémon crits more when moving before its target."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GUARDIANS_GROWL] =
    {
        .name = _("Guardian's Growl"),
        .description = COMPOUND_STRING("Lowers foes' Attack and Sp. Atk on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_RELENTLESS_CHASE] =
    {
        .name = _("Relentless Chase"),
        .description = COMPOUND_STRING("Intercepts switches and pivot moves. Intercepting hits gain power and skip recoil."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_RIVER_ESPER] =
    {
        .name = _("River Esper"),
        .description = COMPOUND_STRING("Psychic moves boost Speed. Water moves boost Sp. Atk. In rain, both boost both."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FISTS_OF_FURY] =
    {
        .name = _("Fists of Fury"),
        .description = COMPOUND_STRING("Punches are stronger, always hit, and raise Speed after use."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SADISTIC_STREAK] =
    {
        .name = _("Sadistic Streak"),
        .description = COMPOUND_STRING("Merciless. KOs raise Attack, Sp. Atk, and Speed."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SCRAP_BRAWLER] =
    {
        .name = _("Scrap Brawler"),
        .description = COMPOUND_STRING("Tough Claws. Attacks set hazards. Contact also triggers those hazards."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SICKENING_GREED] =
    {
        .name = _("Sickening Greed"),
        .description = COMPOUND_STRING("Pay Day and KOs raise all five main stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GLORIOUS_MANE] =
    {
        .name = _("Glorious Mane"),
        .description = COMPOUND_STRING("At full HP: takes 1 HP per hit and gains Clear Body, Dazzling, and Tangling Hair."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TUNNEL_TROUBLE] =
    {
        .name = _("Tunnel Trouble"),
        .description = COMPOUND_STRING("Switches out after using a Ground move other than Dig."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MEPHITIC_DUST] =
    {
        .name = _("Mephitic Dust"),
        .description = COMPOUND_STRING("Poison moves gain priority. Poisoned foes lose priority."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MUSHROOM_MADNESS] =
    {
        .name = _("Mushroom Madness"),
        .description = COMPOUND_STRING("Draws attacks like Rage Powder. Deals double damage after taking a hit that turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ENDLESS_LUAU] =
    {
        .name = _("Endless Luau"),
        .description = COMPOUND_STRING("Dancer. Uses a random known dance at the end of each turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_DROPS_OF_GOD] =
    {
        .name = _("Drops of God"),
        .description = COMPOUND_STRING("Sets lasting rain on entry. Heals each turn in rain and loses HP outside it."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SPICED_DREAMS] =
    {
        .name = _("Spiced Dreams"),
        .description = COMPOUND_STRING("Falls asleep on entry. Can act, hits harder, and may burn foes while asleep."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SEA_HERALD] =
    {
        .name = _("Sea Herald"),
        .description = COMPOUND_STRING("Allied Water moves always hit and bypass Substitute. In rain, they bypass Protect."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_LEEK_MASTER] =
    {
        .name = _("Leek Master"),
        .description = COMPOUND_STRING("Doubles Attack. Attacks always land critical hits."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_NOBLESSE_OBLIGE] =
    {
        .name = _("Noblesse Oblige"),
        .description = COMPOUND_STRING("Raises ally defenses on entry. Crits more often and sharply lowers defenses on a crit."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MAGLEV_POLARITY] =
    {
        .name = _("Maglev Polarity"),
        .description = COMPOUND_STRING("Levitate. Deals double damage to Electric and Steel types and drains their HP."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_VOODOO_STRENGTH] =
    {
        .name = _("Voodoo Strength"),
        .description = COMPOUND_STRING("This Pokémon and its ally each gain a sharp random stat boost on entry and per turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FICKLE_FORECASTS] =
    {
        .name = _("Fickle Forecasts"),
        .description = COMPOUND_STRING("Forecast. Changes weather on entry and each turn. Weather Ball hits both foes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TECHNICOLOR] =
    {
        .name = _("Technicolor"),
        .description = COMPOUND_STRING("Changes types on entry and each turn. Normal attacks choose the best type against each foe."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FROSTFELT_HATRED] =
    {
        .name = _("Frostfelt Hatred"),
        .description = COMPOUND_STRING("Hits halve the PP of the foe's chosen move and halve its damage that turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TOTAL_ZEN] =
    {
        .name = _("Total Zen"),
        .description = COMPOUND_STRING("Unaware and Oblivious. Absorbs Psychic moves to raise Sp. Atk and Sp. Def."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BLAZING_RUSH] =
    {
        .name = _("Blazing Rush"),
        .description = COMPOUND_STRING("Gains Speed on entry, then burns foes slower than this Pokémon."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_RAINBOW_RIDER] =
    {
        .name = _("Rainbow Rider"),
        .description = COMPOUND_STRING("Sets Misty Terrain on entry. Its side takes less damage in Misty Terrain."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_CONDUCTION_ZONE] =
    {
        .name = _("Conduction Zone"),
        .description = COMPOUND_STRING("Sets Electric Terrain on entry. Its Electric moves paralyze in Electric Terrain."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_UNBROKEN_STONE] =
    {
        .name = _("Unbroken Stone"),
        .description = COMPOUND_STRING("No type weaknesses. Contact sets Stealth Rock. Rock attacks consume its own rocks for power."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ABYSSAL_EMBRACE] =
    {
        .name = _("Abyssal Embrace"),
        .description = COMPOUND_STRING("Traps the facing foe on entry and drains its HP each turn, faster at low HP."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SUCCULENT_TRAP] =
    {
        .name = _("Succulent Trap"),
        .description = COMPOUND_STRING("Drops foe evasion and poisons if already low. Low evasion delays attacks."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TRUE_POWER] =
    {
        .name = _("True Power"),
        .description = COMPOUND_STRING("Guts, Huge Power, and Inner Focus."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MENTAL_MASTER] =
    {
        .name = _("Mental Master"),
        .description = COMPOUND_STRING("Reveals foes' moves, items, and abilities on entry. Always hits. Blocks priority."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HYPNOTIC_PATTERN] =
    {
        .name = _("Hypnotic Pattern"),
        .description = COMPOUND_STRING("Puts foes to sleep for one action on entry. Deals double damage to sleeping foes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SPORE_CLOUD] =
    {
        .name = _("Spore Cloud"),
        .description = COMPOUND_STRING("Puts foes to sleep, paralyzes, or badly poisons them at random on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_VAMPIRISM] =
    {
        .name = _("Vampirism"),
        .description = COMPOUND_STRING("Drains HP, more at low HP. No recoil. Deals more damage to injured targets."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_LULLING_MELODIES] =
    {
        .name = _("Lulling Melodies"),
        .description = COMPOUND_STRING("Sound attacks may sleep foes and gain priority if none sleep. Double damage to sleepers."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_AURORAL_HERALD] =
    {
        .name = _("Auroral Herald"),
        .description = COMPOUND_STRING("Sets Aurora Veil in snow or hail. With Veil, its side hits harder and may frostbite."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_NINE_TAIL_LEGEND] =
    {
        .name = _("Nine-Tail Legend"),
        .description = COMPOUND_STRING("Seals each foe's first hit on this Pokémon. Allies crit more often."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MOON_ATTUNED] =
    {
        .name = _("Moon-Attuned"),
        .description = COMPOUND_STRING("Heals and cures this Pokémon and ally on entry. Boosts allied moon moves."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BATTLE_KING] =
    {
        .name = _("Battle King"),
        .description = COMPOUND_STRING("Technician and Sheer Force. Immune to critical hits."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_EARTHEN_MOTHER] =
    {
        .name = _("Earthen Mother"),
        .description = COMPOUND_STRING("Ground moves hit harder. Absorbs them to heal. Its ally takes less damage."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FROZEN_SHRAPNEL] =
    {
        .name = _("Frozen Shrapnel"),
        .description = COMPOUND_STRING("Contact scatters Frigid Spikes. Takes less damage from frostbitten foes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_DUST_TO_DUST] =
    {
        .name = _("Dust to Dust"),
        .description = COMPOUND_STRING("Rock and Ground moves start sand. Gains Rock STAB and Rock's sand bonuses."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PEAK_VOLTAGE] =
    {
        .name = _("Peak Voltage"),
        .description = COMPOUND_STRING("Electric moves set terrain. Taking an Electric hit raises all five main stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SERPENTS_RETORT] =
    {
        .name = _("Serpent's Retort"),
        .description = COMPOUND_STRING("Survives a hit to strike back with Poison damage and badly poison the attacker."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PIERCING_BEAK] =
    {
        .name = _("Piercing Beak"),
        .description = COMPOUND_STRING("Ignores half the foe's Defense. Higher crit rate. Hyper Cutter."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_INFINITE_STASH] =
    {
        .name = _("Infinite Stash"),
        .description = COMPOUND_STRING("Eats endless healing and stat berries. Uses resist berries against super-effective hits."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ROADRUNNIN] =
    {
        .name = _("Roadrunnin'"),
        .description = COMPOUND_STRING("Gains Speed on entry and after attacking. Hits harder with a Speed lead."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ADAPTIVE_BUILD] =
    {
        .name = _("Adaptive Build"),
        .description = COMPOUND_STRING("Thick Fat. Doubles Attack and Defense in snow, or Sp. Atk and Sp. Def in rain."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_I_CHOOSE_YOU] =
    {
        .name = _("I Choose You"),
        .description = COMPOUND_STRING("Gains a special effect based on this Pokémon's Poké Ball."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_AMPED_BLOOM] =
    {
        .name = _("Amped Bloom"),
        .description = COMPOUND_STRING("Grass moves call a known Electric move in sun. In rain, Electric calls Grass."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GREAT_MINDS] =
    {
        .name = _("Great Minds"),
        .description = COMPOUND_STRING("Single-hit attacks strike five times at one-quarter damage each."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GRAVITY_FALLS] =
    {
        .name = _("Gravity Falls"),
        .description = COMPOUND_STRING("Hits shorter foes harder. Gravity doubles this damage boost."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BONE_COLLECTOR] =
    {
        .name = _("Bone Collector"),
        .description = COMPOUND_STRING("Moves grow stronger for each fainted Pokémon on either team."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SHADOW_DANCER] =
    {
        .name = _("Shadow Dancer"),
        .description = COMPOUND_STRING("Simple and Dancer. Gives Dancer to its ally."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TRAINING_PUPIL] =
    {
        .name = _("Training Pupil"),
        .description = COMPOUND_STRING("Raises Attack and Defense on entry. Boosts punches and kicks."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PUNCHING_MASTER] =
    {
        .name = _("Punching Master"),
        .description = COMPOUND_STRING("Punches go first at equal priority. Stronger punches land an extra, weaker hit."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_KICKING_MASTER] =
    {
        .name = _("Kicking Master"),
        .description = COMPOUND_STRING("Kicks go first at equal priority. Stronger single-hit kicks add a weaker hit."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BALANCE_MASTER] =
    {
        .name = _("Balance Master"),
        .description = COMPOUND_STRING("Contact hits harder and bypasses Protect. Counters blocked contact with a move."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TONGUE_LASH] =
    {
        .name = _("Tongue Lash"),
        .description = COMPOUND_STRING("Uses Normal-type Lick when giving or taking contact. Paralyzed foes lose priority."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_NOXIOUS_CLOUD] =
    {
        .name = _("Noxious Cloud"),
        .description = COMPOUND_STRING("Unnerve and Levitate. Contact badly poisons or triggers toxic damage early."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_AIR_PURIFIER] =
    {
        .name = _("Air Purifier"),
        .description = COMPOUND_STRING("Levitate. On entry, cures allied poison, heals those cured, and boosts this Pokémon."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ROCKY_CARAPACE] =
    {
        .name = _("Rocky Carapace"),
        .description = COMPOUND_STRING("Clears its own hazards on entry. Immune to attacks that are more than 2x effective."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PURE_BLISS] =
    {
        .name = _("Pure Bliss"),
        .description = COMPOUND_STRING("While active, halves move damage for both sides."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TANGLEVINES] =
    {
        .name = _("Tanglevines"),
        .description = COMPOUND_STRING("Contact attackers lose Speed and are trapped and seeded."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_DOUBLE_TEAMING] =
    {
        .name = _("Double Teaming"),
        .description = COMPOUND_STRING("Adaptability and Scrappy. Boosts move power."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TIDAL_RULER] =
    {
        .name = _("Tidal Ruler"),
        .description = COMPOUND_STRING("Hydration. In rain, boosts all five main stats and Water moves always hit."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PIERCING_HORN] =
    {
        .name = _("Piercing Horn"),
        .description = COMPOUND_STRING("Horn moves deal double damage and always hit, but move late."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_UNKNOWN_ORIGIN] =
    {
        .name = _("Unknown Origin"),
        .description = COMPOUND_STRING("Sets Gravity on entry. Simple. Psychic moves can hit Dark types."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MIME_BOX] =
    {
        .name = _("Mime Box"),
        .description = COMPOUND_STRING("Sets both screens on entry. Hurts attackers whose contact its Protect blocks."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_YAOI_ON_ICE] =
    {
        .name = _("Yaoi on Ice"),
        .description = COMPOUND_STRING("Dancer. Sets snow on entry."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_DECAPITATOR] =
    {
        .name = _("Decapitator"),
        .description = COMPOUND_STRING("Sharpness and Inner Focus. Slicing moves finish off foes left below 10% HP."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SNOW_SIREN] =
    {
        .name = _("Snow Siren"),
        .description = COMPOUND_STRING("Snow Cloak. In snow, sound moves hit harder and always hit."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FULLY_CHARGED] =
    {
        .name = _("Fully Charged"),
        .description = COMPOUND_STRING("Takes neutral Electric hits and gains Speed. Double Electric damage. Crits paralyzed foes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SCORCHING_BLAST] =
    {
        .name = _("Scorching Blast"),
        .description = COMPOUND_STRING("Mega Launcher. Fire bypasses resistances and ability immunities, and always burns."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SPIKY_GRIP] =
    {
        .name = _("Spiky Grip"),
        .description = COMPOUND_STRING("Contact traps and damages the target each turn, locking out physical moves."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FURIOUS_CHARGE] =
    {
        .name = _("Furious Charge"),
        .description = COMPOUND_STRING("Intimidate and Reckless. Always taunted. Immune to status and Intimidate."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BLAZE_HERITAGE] =
    {
        .name = _("Blaze Heritage"),
        .description = COMPOUND_STRING("Defiant. Raises Attack and Speed on entry."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_AQUA_HERITAGE] =
    {
        .name = _("Aqua Heritage"),
        .description = COMPOUND_STRING("Clear Body. Raises Defense and Sp. Def on entry."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SACRIFICIAL_CARP] =
    {
        .name = _("Sacrificial Carp"),
        .description = COMPOUND_STRING("On fainting, raises all five main stats of its replacement."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MINDLESS_RAMPAGE] =
    {
        .name = _("Mindless Rampage"),
        .description = COMPOUND_STRING("Unaware and Intimidate.\nTaunted. Attacks hit both foes.\nDragon moves get STAB."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SEA_GUARDIAN] =
    {
        .name = _("Sea Guardian"),
        .description = COMPOUND_STRING("Friend Guard, Shell Armor, and Storm Drain."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TRUE_ADAPTATION] =
    {
        .name = _("True Adaptation"),
        .description = COMPOUND_STRING("Fully heals and sharply raises all five main stats after using Transform."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HIGH_VOLTAGE] =
    {
        .name = _("High Voltage"),
        .description = COMPOUND_STRING("Electric moves bypass immunities and inflict burn or paralysis."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_AQUATIC_FORM] =
    {
        .name = _("Aquatic Form"),
        .description = COMPOUND_STRING("In rain, immune to physical hits but takes double damage from special hits."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_INNER_FURNACE] =
    {
        .name = _("Inner Furnace"),
        .description = COMPOUND_STRING("Guts. Always burned with no chip damage. Absorbs Water moves to set Mist."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PHOTOSYNTHETIC] =
    {
        .name = _("Photosynthetic"),
        .description = COMPOUND_STRING("Chlorophyll. Heals each turn in sun. Grass moves start sun."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FROSTED_FUR] =
    {
        .name = _("Frosted Fur"),
        .description = COMPOUND_STRING("Ice moves start snow. Snow grants Fur Coat, Snow Cloak, and Ice Body."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PREDICTIVE_MIND] =
    {
        .name = _("Predictive Mind"),
        .description = COMPOUND_STRING("Dodges opposing priority moves and moves with less than 100% base accuracy."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_UMBRAL_THIRST] =
    {
        .name = _("Umbral Thirst"),
        .description = COMPOUND_STRING("Absorbs Fairy moves to attack using Defense and Sp. Def until switching."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_RAINBOW_SKIES] =
    {
        .name = _("Rainbow Skies"),
        .description = COMPOUND_STRING("Pixilate. Clears weather and terrain and creates a rainbow."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MULTIVOLVE] =
    {
        .name = _("Multivolve"),
        .description = COMPOUND_STRING("Becomes a random other Eeveelution on entry, gaining its moves and Apex Ability."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ENIGMA_CODE] =
    {
        .name = _("Enigma Code"),
        .description = COMPOUND_STRING("Sets brief Trick Room on entry. Gains Speed when Trick Room ends."),
        .aiRating = 8,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ANCIENT_HELIX] =
    {
        .name = _("Ancient Helix"),
        .description = COMPOUND_STRING("Powers up Normal moves and turns them Rock-type. Skips recharge turns."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HONED_HUNTER] =
    {
        .name = _("Honed Hunter"),
        .description = COMPOUND_STRING("Sharpness and Swift Swim. Uses Hone Claws on entry."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_AERIAL_TERROR] =
    {
        .name = _("Aerial Terror"),
        .description = COMPOUND_STRING("Unnerve and Intimidate. Takes less damage from grounded attackers."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HANGER_ATTACK] =
    {
        .name = _("Hanger Attack"),
        .description = COMPOUND_STRING("Heals each turn. Below half HP, gains priority and always lands critical hits."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ICEBORN] =
    {
        .name = _("Iceborn"),
        .description = COMPOUND_STRING("Sets snow on entry. Ice attacks inflict frostbite."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FRIGID_STARE] =
    {
        .name = _("Frigid Stare"),
        .description = COMPOUND_STRING("Frostbites foes on entry. Psychic attacks always crit frostbitten targets."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SHOCKBORN] =
    {
        .name = _("Shockborn"),
        .description = COMPOUND_STRING("Sets and uses Electric Terrain even while airborne. Electric attacks paralyze."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_RAPID_RUNNER] =
    {
        .name = _("Rapid Runner"),
        .description = COMPOUND_STRING("Ignores entry hazards. Kicks raise Attack and Speed."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FLAMEBORN] =
    {
        .name = _("Flameborn"),
        .description = COMPOUND_STRING("Sets sun on entry. Fire attacks burn."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BLACKENED_WINGS] =
    {
        .name = _("Blackened Wings"),
        .description = COMPOUND_STRING("Dark attacks burn. Flying attacks hit harder in weather or terrain, then clear both."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GENTLE_SOUL] =
    {
        .name = _("Gentle Soul"),
        .description = COMPOUND_STRING("Friend Guard and Serene Grace. This Pokémon and its ally heal each turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_OVERWHELM] =
    {
        .name = _("Overwhelm"),
        .description = COMPOUND_STRING("Attacks lower the target's Attack and Sp. Atk."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MUTUAL_ORIGIN] =
    {
        .name = _("Mutual Origin"),
        .description = COMPOUND_STRING("Shared moves gain priority and hit harder for each other battler that knows them."),
        .aiRating = 9,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BIG_MEATY_CLAWS] =
    {
        .name = _("Big Meaty Claws"),
        .description = COMPOUND_STRING("Hyper Cutter and Sharpness. Slicing moves make non-Ghost targets bleed."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HYPNOTIST] =
    {
        .name = _("Hypnotist"),
        .description = COMPOUND_STRING("Moves always hit. Status moves lower both defenses of their target."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_WEIGHTED_ASSAULT] =
    {
        .name = _("Weighted Assault"),
        .description = COMPOUND_STRING("Base Attack scales with this Pokémon's weight lead over the target."),
        .aiRating = 7,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_EVIL_TRICKSTER] =
    {
        .name = _("Evil Trickster"),
        .description = COMPOUND_STRING("Prankster and Levitate."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SHELL_BURST] =
    {
        .name = _("Shell Burst"),
        .description = COMPOUND_STRING("The first physical hit after each entry is blocked and triggers Shell Smash."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_CHEMICAL_ODDITY] =
    {
        .name = _("Chemical Oddity"),
        .description = COMPOUND_STRING("Randomly spreads six boosts across its five main stats on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SICKENING_STENCH] =
    {
        .name = _("Sickening Stench"),
        .description = COMPOUND_STRING("Lowers foes' Defense and Sp. Def on entry. Poisoned foes take sharper drops."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_VOLCANISM] =
    {
        .name = _("Volcanism"),
        .description = COMPOUND_STRING("Fire hits harder and is super effective on Rock. Foes' burns explode at turn end."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SOULSCORCHER] =
    {
        .name = _("Soulscorcher"),
        .description = COMPOUND_STRING("Double damage to statused foes, half otherwise. Ghost attacks can hit Normal."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FLORAL_HEALING] =
    {
        .name = _("Floral Healing"),
        .description = COMPOUND_STRING("Flower Veil and Leaf Guard. Doubles healing and shares some with its ally."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SCALY_SCRAPPER] =
    {
        .name = _("Scaly Scrapper"),
        .description = COMPOUND_STRING("Rough Skin. Bites trap and drain foes each turn. Heals when they faint."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GNASHING_TEETH] =
    {
        .name = _("Gnashing Teeth"),
        .description = COMPOUND_STRING("Strong Jaw. Bites lower Defense. Single-hit bites add a weaker second hit."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SPEEDY_SENTRY] =
    {
        .name = _("Speedy Sentry"),
        .description = COMPOUND_STRING("Inner Focus. Once per battle, blocks a super-effective hit, lowers offenses, and switches."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_DARKENED_SKIES] =
    {
        .name = _("Darkened Skies"),
        .description = COMPOUND_STRING("Mind's Eye and Insomnia. Lowers other Pokémon's accuracy except Ghost, Dark, and Flying."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PEOPLES_CHAMP] =
    {
        .name = _("People's Champ"),
        .description = COMPOUND_STRING("Raises all five main stats on entry and after each KO."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MALIGNED_THREADS] =
    {
        .name = _("Maligned Threads"),
        .description = COMPOUND_STRING("Web moves including Sticky Web and Silk Trap lower both defenses."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ABYSSAL_SHOCK] =
    {
        .name = _("Abyssal Shock"),
        .description = COMPOUND_STRING("Cuts foes' evasion. Ignores it if paralyzed. Paralyzed foes deal less damage to its side."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_LUCKY_LIL_EGG] =
    {
        .name = _("Lucky Lil' Egg"),
        .description = COMPOUND_STRING("This Pokémon's moves always trigger their added effects."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SERENE_SKIES] =
    {
        .name = _("Serene Skies"),
        .description = COMPOUND_STRING("Creates a rainbow on entry. Allied Flying moves gain priority under it."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GAZE_BEYOND] =
    {
        .name = _("Gaze Beyond"),
        .description = COMPOUND_STRING("Dodges imperfectly accurate moves. Future Sight always crits and hits at least neutrally."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FURCHARGED] =
    {
        .name = _("Furcharged"),
        .description = COMPOUND_STRING("Static. Always Charged for double Electric power. Raises Sp. Def on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HYPERBUOYANT] =
    {
        .name = _("Hyperbuoyant"),
        .description = COMPOUND_STRING("Absorbs Water moves to raise all five main stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ACTUALLY_A_TREE] =
    {
        .name = _("Actually a Tree"),
        .description = COMPOUND_STRING("Grass STAB. Normal moves become Grass. Absorbs Water moves to heal."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_WINDBORNE] =
    {
        .name = _("Windborne"),
        .description = COMPOUND_STRING("Tailwind doubles Attack and Sp. Atk. Setting it or entering under it raises evasion."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MONKEY_BUSINESS] =
    {
        .name = _("Monkey Business"),
        .description = COMPOUND_STRING("Defiant and Technician. Removes both foes' removable items on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SOL_STRENGTH] =
    {
        .name = _("Sol Strength"),
        .description = COMPOUND_STRING("In sun, doubles all five main stats and heals each turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_OMNIMOVEMENT] =
    {
        .name = _("Omnimovement"),
        .description = COMPOUND_STRING("Acts first at equal priority. Noncontact moves miss this Pokémon more often."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_NO_THOUGHTS] =
    {
        .name = _("No Thoughts"),
        .description = COMPOUND_STRING("Unaware and Oblivious. Immune to Psychic moves."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MUD_WALLOWING] =
    {
        .name = _("Mud Wallowing"),
        .description = COMPOUND_STRING("Absorbs Ground and Water moves to heal."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_DA_DONS_TAX] =
    {
        .name = _("Da Don's Tax"),
        .description = COMPOUND_STRING("Copies foes' snatchable moves before they act and keeps its own turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_UMBRAL_WITCH] =
    {
        .name = _("Umbral Witch"),
        .description = COMPOUND_STRING("Sharply raises Sp. Atk on entry. Resists Dark. Attacks cost HP."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_LEGACY_LEXICON] =
    {
        .name = _("Legacy Lexicon"),
        .description = COMPOUND_STRING("Levitate. Changes form on entry. Hidden Power is stronger and sets its type."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_VERY_PUNCHABLE] =
    {
        .name = _("Very Punchable"),
        .description = COMPOUND_STRING("Draws opposing single-target moves. Its own moves lose priority."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PSYSYNC] =
    {
        .name = _("Psysync"),
        .description = COMPOUND_STRING("Single-hit Psychic attacks strike twice at full power, including Future Sight."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HIGHLY_FLAMMABLE] =
    {
        .name = _("Highly Flammable"),
        .description = COMPOUND_STRING("Blocks incoming Fire, then faints in an explosion that damages all other battlers."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_RETURN_FIRE] =
    {
        .name = _("Return Fire"),
        .description = COMPOUND_STRING("Taking a direct hit sets a random hazard on the opposing side."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BEAR_NECESSITIES] =
    {
        .name = _("Bear Necessities"),
        .description = COMPOUND_STRING("Vital Spirit, Scrappy, and Guts."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_LUNAR_REVIVAL] =
    {
        .name = _("Lunar Revival"),
        .description = COMPOUND_STRING("Survives a KO once with a quarter HP, losing its pending move."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GIGA_DRILL_BREAK] =
    {
        .name = _("Giga Drill Break"),
        .description = COMPOUND_STRING("Contact always lands critical hits. Normal moves are super effective on Ghosts."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FANGS_FROM_ABOVE] =
    {
        .name = _("Fangs from Above"),
        .description = COMPOUND_STRING("Strong Jaw. Biting moves set Tailwind."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SCAREDY_MAW] =
    {
        .name = _("Scaredy-Maw"),
        .description = COMPOUND_STRING("Intimidate and Strong Jaw. Switches out if intimidated."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PRICKLY_DEFENSE] =
    {
        .name = _("Prickly Defense"),
        .description = COMPOUND_STRING("Contact attackers scatter Spikes and Toxic Spikes on their side."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BARBED_STRIKES] =
    {
        .name = _("Barbed Strikes"),
        .description = COMPOUND_STRING("Poison Point. Contact attacks add barbs that damage foes each turn until they switch."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FORTIFICATION] =
    {
        .name = _("Fortification"),
        .description = COMPOUND_STRING("Immune to incoming status moves and indirect damage."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HORN_LAUNCH] =
    {
        .name = _("Horn Launch"),
        .description = COMPOUND_STRING("Battle Armor. Contact moves lose priority and force targets to switch out."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ICY_ASSASSIN] =
    {
        .name = _("Icy Assassin"),
        .description = COMPOUND_STRING("Attacks always land stronger critical hits."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_HIGHLANDER] =
    {
        .name = _("Highlander"),
        .description = COMPOUND_STRING("Crits more for each fallen ally. Hits harder as the last Pokémon on its team."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MAGMA_18000F] =
    {
        .name = _("18,000F Magma"),
        .description = COMPOUND_STRING("Earth Eater. Burns other Pokémon on entry and burns new arrivals on either side."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ANCIENT_WOOL] =
    {
        .name = _("Ancient Wool"),
        .description = COMPOUND_STRING("Fur Coat, Thick Fat, and Battle Armor."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ALGAE_ADDICTION] =
    {
        .name = _("Algae Addiction"),
        .description = COMPOUND_STRING("Absorbs Grass moves to heal and gain Grass typing. Normal moves then become Grass."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ECOCOLLAPSE] =
    {
        .name = _("Ecocollapse"),
        .description = COMPOUND_STRING("Each turn, damages all active Pokémon of a randomly chosen type."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_CLEANING_STATION] =
    {
        .name = _("Cleaning Station"),
        .description = COMPOUND_STRING("On entry, heals its ally and clears its status, harmful effects, and stat drops."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_OCTOCANNON] =
    {
        .name = _("Octocannon"),
        .description = COMPOUND_STRING("Mega Launcher. After surviving a hit, may fire its chosen move again at higher power."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_NAUGHTY_OR_NICE] =
    {
        .name = _("Naughty or Nice"),
        .description = COMPOUND_STRING("On entry, heals its ally and damages foes by random amounts."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GRACEFUL_GLIDE] =
    {
        .name = _("Graceful Glide"),
        .description = COMPOUND_STRING("Sets brief Tailwind on entry. Flying moves always crit in Tailwind."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BLADED_WINGS] =
    {
        .name = _("Bladed Wings"),
        .description = COMPOUND_STRING("Sharpness. Flying moves count as slicing. Critical hits ignore resistances."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_EMBLAZENED] =
    {
        .name = _("Emblazened"),
        .description = COMPOUND_STRING("Always has Flash Fire. Burns from this Pokémon worsen each turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_UNSTOPPABLE_ROLL] =
    {
        .name = _("Unstoppable Roll"),
        .description = COMPOUND_STRING("Maxes Speed on entry and hits harder, but locks into its first move."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FOREST_WEIRDING] =
    {
        .name = _("Forest Weirding"),
        .description = COMPOUND_STRING("Sets Grassy Terrain and Trick Room until the end of the current turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_COPYRIGHT_FRAUD] =
    {
        .name = _("Copyright Fraud"),
        .description = COMPOUND_STRING("On entry, copies its ally's raw stats and max HP, or a foe's when alone."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_LON_LON_BRED] =
    {
        .name = _("Lon-Lon Bred"),
        .description = COMPOUND_STRING("On entry, heals its ally or, if alone, this Pokémon. Two heals per battle."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_THUNDER_RUNNER] =
    {
        .name = _("Thunder Runner"),
        .description = COMPOUND_STRING("Electric Terrain raises Speed and evasion. Contact can paralyze either way."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_ERUPTION_HERALD] =
    {
        .name = _("Eruption Herald"),
        .description = COMPOUND_STRING("Uses Eruption after each sound move."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_PURIFYING_NOMAD] =
    {
        .name = _("Purifying Nomad"),
        .description = COMPOUND_STRING("Cures its entire team's status on entry. Sets brief Tailwind when switching out."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_MOUNTAIN_TITAN] =
    {
        .name = _("Mountain Titan"),
        .description = COMPOUND_STRING("Sand Spit. Immune to Fighting moves."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_40_DAY_STORM] =
    {
        .name = _("40-Day Storm"),
        .description = COMPOUND_STRING("Flying moves set lasting rain. In rain, they hit twice as hard and bypass Protect."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_GOLDEN_RAINBOW] =
    {
        .name = _("Golden Rainbow"),
        .description = COMPOUND_STRING("On entry, fully revives a random fainted teammate once per battle."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_AFTERIMAGE_SLASH] =
    {
        .name = _("Afterimage Slash"),
        .description = COMPOUND_STRING("Single-hit slicing moves hit twice. The second hit is weaker unless the first crits."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_CLAWS_ABLAZE] =
    {
        .name = _("Claws Ablaze"),
        .description = COMPOUND_STRING("Flash Fire. Contact moves may burn and always crit burned targets."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_BOULDER_BREAKER] =
    {
        .name = _("Boulder Breaker"),
        .description = COMPOUND_STRING("Clears and ignores its Stealth Rock. Clearing rocks or taking a Rock hit doubles Attack."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_FEROCIOUS_FANGS] =
    {
        .name = _("Ferocious Fangs"),
        .description = COMPOUND_STRING("Intimidate and Strong Jaw. Bites flinch more and guarantee other added effects."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SLIPSTREAM] =
    {
        .name = _("Slipstream"),
        .description = COMPOUND_STRING("Priority moves set brief Tailwind. Tailwind boosts evasion."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_RAGEBAITER] =
    {
        .name = _("Ragebaiter"),
        .description = COMPOUND_STRING("All active Pokémon are taunted while this pokemon is on the field."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SILK_SPRAYER] =
    {
        .name = _("Silk Sprayer"),
        .description = COMPOUND_STRING("Taking a hit lowers both foes' Speed, Defense, and Sp. Def."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SILK_SHIELD] =
    {
        .name = _("Silk Shield"),
        .description = COMPOUND_STRING("Fur Coat, Thick Fat, and Battle Armor."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_NECTAR_HOARDER] =
    {
        .name = _("Nectar Hoarder"),
        .description = COMPOUND_STRING("Heals and raises a random main stat at the end of each turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_TOXIC_DUST] =
    {
        .name = _("Toxic Dust"),
        .description = COMPOUND_STRING("Poisons other battlers on entry. Takes less damage for each poisoned battler."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_AQUA_ARTISTE] =
    {
        .name = _("Aqua Artiste"),
        .description = COMPOUND_STRING("Dancer and Rain Dish. Uses Rain Dance at turn end if rain isn't active."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_CANOPYS_SHADOW] =
    {
        .name = _("Canopy's Shadow"),
        .description = COMPOUND_STRING("Grass ally: acts early and dodges more. Dark ally: always hits and ignores resistances."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_DIVE_BOMBER] =
    {
        .name = _("Dive Bomber"),
        .description = COMPOUND_STRING("Physical hits gain damage with its Speed advantage. At double Speed, they always crit."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_GULP_UP] =
    {
        .name = _("Gulp Up"),
        .description = COMPOUND_STRING("Swallows its ally to boost both defenses. At turn end, both switch or this Pokémon heals."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_PROTECTIVE_POWER] =
    {
        .name = _("Protective Power"),
        .description = COMPOUND_STRING("Doubles Sp. Atk when outnumbered. Last on its team: gains Speed on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_GALLANT_GUARDIAN] =
    {
        .name = _("Gallant Guardian"),
        .description = COMPOUND_STRING("Sharpness. Surviving a hit counters with a random known slicing attack."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SWIFT_SKITTER] =
    {
        .name = _("Swift Skitter"),
        .description = COMPOUND_STRING("Taller attackers are more likely to miss this Pokémon."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_BLOOM_BOXER] =
    {
        .name = _("Bloom Boxer"),
        .description = COMPOUND_STRING("Effect Spore always triggers on contact. Targeted moves gain priority vs. statused foes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SIESTA_STRENGTH] =
    {
        .name = _("Siesta Strength"),
        .description = COMPOUND_STRING("Uses Rest at the end of every turn if awake."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_HYPERENERGETIC] =
    {
        .name = _("Hyperenergetic"),
        .description = COMPOUND_STRING("Guts, Vital Spirit, Scrappy, and Speed Boost."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },


    [ABILITY_CONSTANT_MOLT] =
    {
        .name = _("Constant Molt"),
        .description = COMPOUND_STRING("Each damaging hit costs exactly one-quarter of its max HP."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SACRED_GUARD] =
    {
        .name = _("Sacred Guard"),
        .description = COMPOUND_STRING("Magic Guard and Wonder Guard."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_HYPERSONIC_WINGS] =
    {
        .name = _("Hypersonic Wings"),
        .description = COMPOUND_STRING("Immune to contact moves."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_REVERBERATION] =
    {
        .name = _("Reverberation"),
        .description = COMPOUND_STRING("Sound moves echo once at lower power. Repeat attacks have full-power echoes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SUMO_STRIKES] =
    {
        .name = _("Sumo Strikes"),
        .description = COMPOUND_STRING("Deals more and takes less damage. Its moves lose priority."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SNOT_ROCKS] =
    {
        .name = _("Snot Rocks"),
        .description = COMPOUND_STRING("Taking a hit sets Spikes or Stealth Rock and immediately hits both foes with it."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },


    [ABILITY_LAP_OF_LUXURY] =
    {
        .name = _("Lap of Luxury"),
        .description = COMPOUND_STRING("Fur Coat and Serene Grace. Normal moves are always super effective by type."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_GEM_GREMLIN] =
    {
        .name = _("Gem Gremlin"),
        .description = COMPOUND_STRING("Prankster. Absorbs Rock moves and its own Stealth Rock to raise all five main stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_TRAPJAW] =
    {
        .name = _("Trapjaw"),
        .description = COMPOUND_STRING("Takes one-third damage from contact and traps the attacker, draining HP each turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_ARMORED_TITAN] =
    {
        .name = _("Armored Titan"),
        .description = COMPOUND_STRING("Halves physical damage. Special moves use Attack instead of Sp. Atk."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_ASCENSION] =
    {
        .name = _("Ascension"),
        .description = COMPOUND_STRING("Meditate gains high priority and raises all five main stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_AMPED_UP] =
    {
        .name = _("Amped Up"),
        .description = COMPOUND_STRING("Doubles Speed in Electric Terrain. Also doubles Sp. Atk if it is raining."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_TRUE_ANODE] =
    {
        .name = _("True Anode"),
        .description = COMPOUND_STRING("Doubles Sp. Atk. Raises Speed alongside Minus or True Cathode."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_TRUE_CATHODE] =
    {
        .name = _("True Cathode"),
        .description = COMPOUND_STRING("Doubles Sp. Atk. Raises Speed alongside Plus or True Anode."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },
    [ABILITY_SHINING_SIGNAL] =
    {
        .name = _("Shining Signal"),
        .description = COMPOUND_STRING("Each turn, both allies gain Sp. Atk and another stat. Doubled with Illumise."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_STIM_SCENT] =
    {
        .name = _("Stim Scent"),
        .description = COMPOUND_STRING("Each turn, both allies gain Speed and another stat. Doubled with Volbeat."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_THORNS_EMBRACE] =
    {
        .name = _("Thorn's Embrace"),
        .description = COMPOUND_STRING("Infatuates foes of any gender on entry. Grass moves trap and badly poison foes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_TOXIC_GLUTTON] =
    {
        .name = _("Toxic Glutton"),
        .description = COMPOUND_STRING("Priority Stockpile. Spit Up turns Poison, badly poisons, and keeps the defense boosts."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_RAPID_N_RASH] =
    {
        .name = _("Rapid n' Rash"),
        .description = COMPOUND_STRING("Reckless. Recoil and crash moves gain priority."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_LORD_OF_THE_SEA] =
    {
        .name = _("Lord of the Sea"),
        .description = COMPOUND_STRING("Traps foes in Whirlpool on entry. Hits Whirlpool-trapped targets harder."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_BLAZING_CALDERA] =
    {
        .name = _("Blazing Caldera"),
        .description = COMPOUND_STRING("Earth Eater. Sets a sea of fire on the opposing side once per battle on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_FAN_THE_FLAMES] =
    {
        .name = _("Fan the Flames"),
        .description = COMPOUND_STRING("Lowers foes' accuracy on entry. Fire moves raise all five main stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_PEARL_POWER] =
    {
        .name = _("Pearl Power"),
        .description = COMPOUND_STRING("Doubles two random main stats on entry, then picks a different pair each turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_DIZZYING_DANCE] =
    {
        .name = _("Dizzying Dance"),
        .description = COMPOUND_STRING("Confuses all on entry. Its lasting confusion doubles stats, accuracy, and evasion."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SAND_TRAP] =
    {
        .name = _("Sand Trap"),
        .description = COMPOUND_STRING("Strong Jaw. Traps foes in Sand Tomb on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SONIC_SANDRIDER] =
    {
        .name = _("Sonic Sandrider"),
        .description = COMPOUND_STRING("Levitate. Ignores sand damage. Ground moves set sand, gain STAB, and hit airborne foes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SANDSTALKER] =
    {
        .name = _("Sandstalker"),
        .description = COMPOUND_STRING("In sand, heals each turn and acts first at equal priority. Ignores sand damage."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_LIVING_CLOUD] =
    {
        .name = _("Living Cloud"),
        .description = COMPOUND_STRING("Creates a rainbow on entry. Flying moves set Tailwind."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_RIP_AND_TEAR] =
    {
        .name = _("Rip and Tear"),
        .description = COMPOUND_STRING("Sharpness. Slicing moves bypass Protect and raise Speed after use."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_NEUROTOXIC] =
    {
        .name = _("Neurotoxic"),
        .description = COMPOUND_STRING("Poisoned foes have half Sp. Atk and take double poison damage."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },


    [ABILITY_LUNAR_MAGIC] =
    {
        .name = _("Lunar Magic"),
        .description = COMPOUND_STRING("Sets Gravity on entry. Doubles Water damage and halves Fire damage for all."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SOLAR_PULL] =
    {
        .name = _("Solar Pull"),
        .description = COMPOUND_STRING("Sets Gravity on entry. Doubles Fire damage and halves Water damage for all."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_PONDSHAKER] =
    {
        .name = _("Pondshaker"),
        .description = COMPOUND_STRING("Sets Water Sport and Mud Sport on entry. Heals each turn while either lasts."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_CLAW_BASHER] =
    {
        .name = _("Claw Basher"),
        .description = COMPOUND_STRING("Huge Power. Attacks lower its Attack and raise its Speed."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_ANCIENT_EFFIGY] =
    {
        .name = _("Ancient Effigy"),
        .description = COMPOUND_STRING("Absorbs Dark and Ghost moves to damage all foes."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_IMMOBILE_FEEDER] =
    {
        .name = _("Immobile Feeder"),
        .description = COMPOUND_STRING("Can't be forced out, redirected, or flinched. Draining moves hit and heal more."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_PRIMAL_PREDATOR] =
    {
        .name = _("Primal Predator"),
        .description = COMPOUND_STRING("Sharpness, Battle Armor, and Swift Swim."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_DREAMS_OF_BEAUTY] =
    {
        .name = _("Dreams of Beauty"),
        .description = COMPOUND_STRING("While asleep, raises all five main stats each turn and dodges more often."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_OTHERWORDLY] =
    {
        .name = _("Otherwordly"),
        .description = COMPOUND_STRING("Competitive. Infatuates foes on entry, then always hits them for more damage."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_HIGHLY_ADAPTIVE] =
    {
        .name = _("Highly Adaptive"),
        .description = COMPOUND_STRING("Protean. Before taking a hit, changes to a type that best resists it."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_MASTER_PUPPETRY] =
    {
        .name = _("Master Puppetry"),
        .description = COMPOUND_STRING("Draws attacks on entry. Once per battle, can pay HP to turn a foe's move on its ally."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SOUL_STRIKES] =
    {
        .name = _("Soul Strikes"),
        .description = COMPOUND_STRING("Always lands critical hits and bypasses Protect, but deals less damage."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_TALLY_ME_BANANA] =
    {
        .name = _("Tally Me Banana"),
        .description = COMPOUND_STRING("Grows bananas each turn. On switching out, uses them to heal benched allies."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_BELLS_OF_DEATH] =
    {
        .name = _("Bells of Death"),
        .description = COMPOUND_STRING("Uses Perish Song on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_CALAMITY_HERALD] =
    {
        .name = _("Calamity Herald"),
        .description = COMPOUND_STRING("Calls a meteor on entry. Two turns later, it knocks out every active Pokémon."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SHIVERING_MESS] =
    {
        .name = _("Shivering Mess"),
        .description = COMPOUND_STRING("Frostbites all active Pokémon on entry, even this Pokémon and Ice types."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_FRIGID_FACE] =
    {
        .name = _("Frigid Face"),
        .description = COMPOUND_STRING("Contact frostbites either way. Fully heals when a frostbitten Pokémon faints."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_RUBBER_BLUBBER] =
    {
        .name = _("Rubber Blubber"),
        .description = COMPOUND_STRING("Thick Fat. Halves physical damage and reflects part of it back."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_PEARL_TRAP] =
    {
        .name = _("Pearl Trap"),
        .description = COMPOUND_STRING("Draws opposing single-target moves and damages attackers on contact."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_ABYSSAL_JAWS] =
    {
        .name = _("Abyssal Jaws"),
        .description = COMPOUND_STRING("Strong Jaw. Dives before targeted attacks to hit harder. Released bites bypass Protect."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_BEAUTY_BELOW] =
    {
        .name = _("Beauty Below"),
        .description = COMPOUND_STRING("Moves infatuate foes of any gender. New infatuations sharply raise two random stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_TRUE_ANCIENT] =
    {
        .name = _("True Ancient"),
        .description = COMPOUND_STRING("Attacks involving this Pokémon use the old type split. Immune to Fairy moves."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_MATCHMAKER] =
    {
        .name = _("Matchmaker"),
        .description = COMPOUND_STRING("Infatuates the facing foe on entry and steals its stat stages each turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_DREAMS_OF_FLIGHT] =
    {
        .name = _("Dreams of Flight"),
        .description = COMPOUND_STRING("Aerilate. Takes half damage from Ground moves."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SKY_SOVEREIGN] =
    {
        .name = _("Sky Sovereign"),
        .description = COMPOUND_STRING("Hits Flying foes harder and crits grounded foes more. KOs raise Speed or both offenses."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_ANCIENT_RUBBLE] =
    {
        .name = _("Ancient Rubble"),
        .description = COMPOUND_STRING("Sets Stealth Rock and a layer of Spikes on entry."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_PERMAFROST] =
    {
        .name = _("Permafrost"),
        .description = COMPOUND_STRING("Sharply lowers all non-Ice Pokémon's Speed on entry, including its ally."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_RIGID_FRAME] =
    {
        .name = _("Rigid Frame"),
        .description = COMPOUND_STRING("Only super-effective hits hurt this Pokémon, for double damage."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_JETSTREAM_RIDER] =
    {
        .name = _("Jetstream Rider"),
        .description = COMPOUND_STRING("Sets brief Tailwind on entry. Using Tailwind extends it while active."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_TORRENTIAL_TIDE] =
    {
        .name = _("Torrential Tide"),
        .description = COMPOUND_STRING("Sets lasting heavy rain on entry. It blocks Fire attacks even after switching out."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_DESSICATION] =
    {
        .name = _("Dessication"),
        .description = COMPOUND_STRING("Sets lasting extreme sun on entry. It blocks Water attacks even after switching out."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_SKY_ADJUDICATOR] =
    {
        .name = _("Sky Adjudicator"),
        .description = COMPOUND_STRING("Clears and blocks weather and terrain. Gains priority against abilities that use them."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_WISH_GRANTED] =
    {
        .name = _("Wish Granted"),
        .description = COMPOUND_STRING("Wish, Healing Wish, and Doom Desire gain priority. Wish and Doom Desire are stronger."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_COSMIC_ENIGMA] =
    {
        .name = _("Cosmic Enigma"),
        .description = COMPOUND_STRING("Changes Deoxys form each turn. Becomes Cosmic with Void Horror on its third turn."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_VOID_HORROR] =
    {
        .name = _("Void Horror"),
        .description = COMPOUND_STRING("Lowers each foe's Sp. Def at turn end and heals for each successful drop."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_WINTERS_CARESS] =
    {
        .name = _("Winter's Caress"),
        .description = COMPOUND_STRING("Sets snow on entry. If snow is already active, uses Blizzard instead."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_GENTLE_GIANT] =
    {
        .name = _("Gentle Giant"),
        .description = COMPOUND_STRING("Takes in a shorter, lighter ally. This Pokémon gains three stages in all main stats."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_BLAZING_TRICKSTER] =
    {
        .name = _("Blazing Trickster"),
        .description = COMPOUND_STRING("Scrappy. Priority and status moves also burn their targets."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

    [ABILITY_ICY_EMPEROR] =
    {
        .name = _("Icy Emperor"),
        .description = COMPOUND_STRING("Ice STAB. Foe hits on its ally raise this Pokémon's Attack, Sp. Atk, and Speed."),
        .aiRating = 10,
        .cantBeCopied = TRUE,
        .cantBeSwapped = TRUE,
        .cantBeTraced = TRUE,
        .cantBeSuppressed = TRUE,
        .cantBeOverwritten = TRUE,
    },

};
