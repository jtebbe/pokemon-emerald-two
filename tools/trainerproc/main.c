/* trainerprpc
 * Parses teams in the competitive format (as used by Showdown) and
 * converts them into the internal team format. */

/* To add a new member to 'TrainerMon':
 * 1. Add the same member to 'Pokemon'.
 * 2. Parse that member in 'parse_trainer', probably in the 'parse_attribute' loop.
 * 3. Format that member in 'fprint_trainers'. */
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../../src/data/frontiertrainers_data.h"

#define MAX_TRAINER_AI_FLAGS 64
#define MAX_TRAINER_ITEMS 4
#define PARTY_SIZE 255
#define MAX_MON_MOVES 4
#define MAX_MON_TAGS 32

struct String
{
    const unsigned char *string;
    int string_n;
};

struct Stats
{
    int hp, attack, defense, special_attack, special_defense, speed;
};

enum Gender
{
    GENDER_ANY,
    GENDER_MALE,
    GENDER_FEMALE,
};

enum BattleType
{
    BATTLE_TYPE_SINGLE,
    BATTLE_TYPE_DOUBLE,
};

// TODO: Support Hidden Power.
struct Pokemon
{
    struct String nickname;
    struct String species;
    enum Gender gender;
    struct String item;
    int header_line;

    struct Stats evs;
    int evs_line;

    struct Stats ivs;
    int ivs_line;

    struct String ability;
    int ability_line;

    int level;
    int level_line;

    struct String ball;
    int ball_line;

    int friendship;
    int friendship_line;

    struct String nature;
    int nature_line;

    bool shiny;
    int shiny_line;

    bool dynamax;
    int dynamax_line;

    struct String tera_type;
    struct String tera_choices[3];
    int tera_choices_n;
    int tera_type_line;

    struct String moves[MAX_MON_MOVES];
    int moves_n;
    int move1_line;

    struct String tags[MAX_MON_TAGS];
    int tags_n;
    int tags_line;

    struct String draft_tags[MAX_MON_TAGS];
    bool draft_tag_remove[MAX_MON_TAGS];
    int draft_tags_n;
    int draft_tags_line;
    int points;
    int points_line;
};

// One complete set of lines per visitor. Results are from the trainer's point of view.
static const char *const dialogueKeys[] = { "Greeting", "Victory", "Defeat", "Offer", "Accept", "Decline" };
enum { DIALOGUE_COUNT = sizeof(dialogueKeys) / sizeof(*dialogueKeys) };

struct Trainer
{
    struct String id;
    int id_line;

    struct String ai_flags[MAX_TRAINER_AI_FLAGS];
    int ai_flags_n;
    int ai_flags_line;

    struct String items[MAX_TRAINER_ITEMS];
    int items_n;
    int items_line;

    struct String class;
    int class_line;

    struct String encounter_music;
    int encounter_music_line;

    enum Gender gender;
    int gender_line;

    struct String pic;
    int pic_line;

    struct String name;
    int name_line;

    enum BattleType battle_type;
    int battle_type_line;

    struct Pokemon pokemon[PARTY_SIZE];
    int pokemon_n;

    struct String mugshot;
    int mugshot_line;

    enum FrontierTeamPreference preferences[FRONTIER_TRAINER_MAX_PREFERENCES];
    int preferences_n;
    int preferences_line;
    struct String specialty;
    int specialty_line;
    struct String dialogue[DIALOGUE_COUNT];
    int dialogue_line[DIALOGUE_COUNT];
    const char *starting_weather;
    bool temporary_weather;
    struct String starting_status;
    int starting_status_line;

    struct String difficulty;
    int difficulty_line;

    int party_size;
    int party_size_line;

    struct String pool_rules;
    int pool_rules_line;

    struct String pool_pick_functions;
    int pool_pick_functions_line;

    struct String pool_prune;
    int pool_prune_line;

    struct String copy_pool;
    int copy_pool_line;

    struct String macro;
    int macro_line;

    struct String back_pic;
    int back_pic_line;
};

static bool is_empty_string(struct String s)
{
    return s.string_n == 0;
}

static bool is_literal_string(struct String s1, const char *s2)
{
    for (int i = 0;; i++)
    {
        if (i == s1.string_n && s2[i] == '\0')
            return true;
        else if (i == s1.string_n || s2[i] == '\0')
            return false;
        else if (s1.string[i] != s2[i])
            return false;
    }
}

static bool __attribute__((unused)) starts_with(struct String s, const char *prefix)
{
    int n = strlen(prefix);
    return strncmp((const char *)s.string, prefix, n) == 0;
}

static bool ends_with(struct String s, const char *suffix)
{
    int n = strlen(suffix);
    if (n > s.string_n)
    {
        return false;
    }
    else
    {
        for (int i = 0; i < n; i++)
        {
            if (s.string[s.string_n - i - 1] != suffix[n - i - 1])
                return false;
        }
        return true;
    }
}

static struct String literal_string(const char *s)
{
    return (struct String) {
        .string = (const unsigned char *)s,
        .string_n = strlen(s),
    };
}

struct Source
{
    const char *path;
    const unsigned char *buffer;
    int buffer_n;
};

struct SourceLocation
{
    int line;
    int column;
};

struct Token
{
    const struct Source *source;
    struct SourceLocation location;
    int begin;
    int end;
};

static bool is_empty_token(const struct Token *t)
{
    return t->begin == t->end;
}

// TODO: Make case-insensitive?
static bool is_literal_token(const struct Token *t, const char *s)
{
    int i = t->begin;
    for (;;)
    {
        if (*s == '\0' && i == t->end)
            return true;
        else if (*s == '\0' || i == t->end)
            return false;
        else if (*s != t->source->buffer[i])
            return false;
        i++;
        s++;
    }
}

struct Parser
{
    struct Source *source;
    struct SourceLocation location;
    int offset;
    struct SourceLocation error_location;
    const char *error;
    bool fatal_error;
};

struct Parsed
{
    const struct Source *source;

    struct Trainer *trainers;
    int trainers_n;

    struct Stats default_ivs;
    int default_ivs_line;
    bool default_ivs_off;

    int default_level;
    int default_level_line;
    bool default_level_off;
    bool frontier_mons;
    bool frontier_brains;
    bool frontier_trainers;
};

static bool set_parse_error(struct Parser *p, struct SourceLocation location, const char *error)
{
    p->error = error;
    p->error_location = location;
    return false;
}

__attribute__((warn_unused_result))
static bool peek_char(struct Parser *p, unsigned char *c)
{
    assert(p && c);
    if (p->offset == p->source->buffer_n)
        return false;
    *c = p->source->buffer[p->offset];
    return true;
}

__attribute__((warn_unused_result))
static bool pop_char(struct Parser *p, unsigned char *c)
{
    assert(p && c);
    if (p->offset == p->source->buffer_n)
        return false;
    *c = p->source->buffer[p->offset++];
    if (*c == '\n')
    {
        p->location.line++;
        p->location.column = 1;
    }
    else
    {
        p->location.column++;
    }
    return true;
}

static void skip_whitespace(struct Parser *p)
{
    assert(p);
    unsigned char c;
    for (;;)
    {
        if (!peek_char(p, &c))
            break;
        if (c != ' ' && c != '\t')
            break;
        if (!pop_char(p, &c))
            assert(false);
    }
}

static void skip_line(struct Parser *p)
{
    assert(p);
    unsigned char c;
    for (;;)
    {
        if (!pop_char(p, &c))
            break;
        if (c == '\n')
            break;
    }
}

__attribute__((warn_unused_result))
static bool match_eof(struct Parser *p)
{
    return p->offset == p->source->buffer_n;
}

__attribute__((warn_unused_result))
static bool match_exact(struct Parser *p, const char *s)
{
    assert(p && s);
    struct Parser p_ = *p;
    unsigned char c;

    for (; *s != '\0'; s++)
    {
        if (!pop_char(&p_, &c))
            return false;
        if (*s != c)
            return false;
    }

    *p = p_;
    return true;
}

static void match_until_eol(struct Parser *p, struct Token *t)
{
    assert(p && t);
    unsigned char c;

    skip_whitespace(p);

    t->source = p->source;
    t->location = p->location;
    t->begin = p->offset;
    t->end = p->offset;

    for (;;)
    {
        if (!peek_char(p, &c))
            break;
        if (c == '\n')
            break;
        if (!pop_char(p, &c))
            assert(false);
        if (c != ' ' && c != '\t')
            t->end = p->offset;
    }
}

__attribute__((warn_unused_result))
static bool match_eol(struct Parser *p)
{
    struct Parser p_ = *p;
    unsigned char c;

    skip_whitespace(&p_);
    for (;;)
    {
        if (!pop_char(&p_, &c))
            return false;

        if (c == '\n')
            break;
        else
            return false;
    }

    *p = p_;
    return true;
}

__attribute__((warn_unused_result))
static bool match_int(struct Parser *p, int *i)
{
    assert(p && i);
    struct Parser p_ = *p;
    unsigned char c;

    *i = 0;
    for (;;)
    {
        if (!peek_char(&p_, &c))
            break;
        if (!('0' <= c && c <= '9'))
            break;
        *i = *i * 10 + (c - '0');
        if (!pop_char(&p_, &c))
            assert(false);
    }

    if (p->offset == p_.offset)
        return false;

    *p = p_;
    return true;
}

__attribute__((warn_unused_result))
static bool match_empty_line(struct Parser *p)
{
    struct Parser p_ = *p;
    if (match_exact(&p_, "# ")) {
        int line;
        if (match_int(&p_, &line)) {
            struct Token t;
            match_until_eol(&p_, &t);
            p_.location.line = line - 1;
            *p = p_;
        }
    }

    return match_eol(p);
}

__attribute__((warn_unused_result))
static bool match_identifier(struct Parser *p, struct Token *t)
{
    assert(p && t);
    struct Parser p_ = *p;
    unsigned char c;

    t->source = p->source;
    t->location = p->location;
    t->begin = p->offset;

    for (;;)
    {
        if (!peek_char(&p_, &c))
            break;

        if (('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z') || ('0' <= c && c <= '9') || c == '_'|| c == '\'')
            ;
        else
            break;

        if (!pop_char(&p_, &c))
            assert(false);
    }

    t->end = p_.offset;
    if (t->begin == t->end)
        return false;

    *p = p_;
    return true;
}

__attribute__((warn_unused_result))
static bool match_human_identifier(struct Parser *p, struct Token *t)
{
    assert(p && t);
    struct Parser p_ = *p, q = *p;
    unsigned char c;

    t->source = p->source;
    t->location = p->location;
    t->begin = p->offset;
    t->end = p->offset;

    for (;;)
    {
        if (!peek_char(&p_, &c))
            break;

        if (('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z') || c == '_' || c == '-' || c == ' ' || c == '\'')
            ;
        else if (p_.offset > t->begin && ('0' <= c && c <= '9'))
            ;
        else
            break;

        if (!pop_char(&p_, &c))
            assert(false);

        if (c != ' ')
            q = p_;
    }

    t->end = q.offset;
    if (t->begin == t->end)
        return false;

    *p = q;
    return true;
}

// Like 'match_human_identifier' but parses ':', for 'Type: Null', among
// other exceptions.
__attribute__((warn_unused_result))
static bool match_species_identifier(struct Parser *p, struct Token *t)
{
    assert(p && t);
    struct Parser p_ = *p, q = *p;
    unsigned char c;

    t->source = p->source;
    t->location = p->location;
    t->begin = p->offset;
    t->end = p->offset;

    for (;;)
    {
        if (!peek_char(&p_, &c))
            break;

        if (('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z') || ('0' <= c && c <= '9') || c == '_' || c == '-' || c == ' ' || c == ':' || c == '.' || c == '\'' || c >= 0x80)
            ;
        else
            break;

        if (!pop_char(&p_, &c))
            assert(false);

        if (c != ' ')
            q = p_;
    }

    t->end = q.offset;
    if (t->begin == t->end)
        return false;

    *p = q;
    return true;
}

// Like 'match_human_identifier' but parses '10,000,000 Volt Thunderbolt'
// among other exceptions.
__attribute__((warn_unused_result))
static bool match_move_identifier(struct Parser *p, struct Token *t)
{
    assert(p && t);
    struct Parser p_ = *p, q = *p;
    unsigned char c;

    t->source = p->source;
    t->location = p->location;
    t->begin = p->offset;
    t->end = p->offset;

    for (;;)
    {
        if (!peek_char(&p_, &c))
            break;

        if (('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z') || ('0' <= c && c <= '9') || c == '_' || c == '-' || c == ' ' || c == ',' || c == '\'')
            ;
        else
            break;

        if (!pop_char(&p_, &c))
            assert(false);

        if (c != ' ')
            q = p_;
    }

    t->end = q.offset;
    if (t->begin == t->end)
        return false;

    *p = q;
    return true;
}

static bool show_parse_error(struct Parser *p)
{
    // Print error message.
    int n = fprintf(stderr, "%s:%d: ", p->source->path, p->error_location.line);
    fprintf(stderr, "error: %s\n", p->error);

    struct Parser p_ = {
        .source = p->source,
        .location = { .line = 1, .column = 1 },
        .offset = 0,
    };

    for (;;) {
        if (p->error_location.line == p_.location.line)
            break;
        if (!match_empty_line(&p_))
            skip_line(&p_);
        if (match_eof(&p_))
            assert(false);
    }

    int begin = p_.offset;
    int end;
    for (end = begin; end < p->source->buffer_n; end++)
    {
        if (p->source->buffer[end] == '\n')
            break;
    }

    // Print the source line.
    fprintf(stderr, "%s:%d: %.*s\n", p->source->path, p->error_location.line, end - begin, &p->source->buffer[begin]);

    // Print caret pointing at the column.
    fprintf(stderr, "%*s", n, "");
    for (int column = 1; column < p->error_location.column && begin + column < end; column++)
    {
        unsigned char c = p->source->buffer[begin + column];
        fputc(c == '\t' ? c : ' ', stderr);
    }
    fprintf(stderr, "^\n");

    p->error = NULL;
    p->fatal_error = true;

    return false;
}

static bool set_show_parse_error(struct Parser *p, struct SourceLocation location, const char *error)
{
    set_parse_error(p, location, error);
    return show_parse_error(p);
}

__attribute__((warn_unused_result))
static bool parse_section(struct Parser *p, struct Token *section, bool frontier)
{
    assert(p && section);
    struct Parser p_ = *p;

    if (!match_exact(&p_, "==="))
        return false;

    skip_whitespace(&p_);
    if (!(frontier ? match_human_identifier(&p_, section) : match_identifier(&p_, section)))
        return set_parse_error(p, p_.location, "expected identifier");

    skip_whitespace(&p_);
    if (!match_exact(&p_, "==="))
        return set_parse_error(p, p_.location, "expected '==='");

    skip_whitespace(&p_);
    if (!match_eol(&p_))
        return set_parse_error(p, p_.location, "unexpected character in section");

    *p = p_;
    return true;
}

__attribute__((warn_unused_result))
static bool parse_pokemon_header(struct Parser *p, struct Token *nickname, struct Token *species, struct Token *gender, struct Token *item)
{
    assert(p && nickname && species && gender && item);
    struct Parser p_ = *p;
    struct Token first = {}, second = {}, third = {};

    if (!match_species_identifier(&p_, &first))
        return false;

    skip_whitespace(&p_);
    if (match_exact(&p_, "("))
    {
        if (!match_species_identifier(&p_, &second))
            return set_parse_error(p, p_.location, "expected species or gender");
        if (!match_exact(&p_, ")"))
            return set_parse_error(p, p_.location, "expected ')'");

        skip_whitespace(&p_);
        if (match_exact(&p_, "("))
        {
            if (!match_human_identifier(&p_, &third))
                return set_parse_error(p, p_.location, "expected gender");
            if (!match_exact(&p_, ")"))
                return set_parse_error(p, p_.location, "expected ')'");

            *nickname = first;
            *species = second;
            *gender = third;
        }
        else
        {
            if (second.begin + 1 == second.end) // Single letter.
            {
                *nickname = (struct Token) {};
                *species = first;
                *gender = second;
            }
            else
            {
                *nickname = first;
                *species = second;
                *gender = (struct Token) {};
            }
        }
    }
    else
    {
        *nickname = (struct Token) {};
        *species = first;
        *gender = (struct Token) {};
    }

    skip_whitespace(&p_);
    if (match_exact(&p_, "@"))
    {
        skip_whitespace(&p_);
        if (!match_human_identifier(&p_, item))
            return set_parse_error(p, p_.location, "expected item");
    }
    else
    {
        *item = (struct Token) {};
    }

    skip_whitespace(&p_);
    if (!match_eol(&p_))
        return set_parse_error(p, p_.location, "unexpected character in Pokemon header");

    *p = p_;
    return true;
}

__attribute__((warn_unused_result))
static bool parse_pokemon_nature(struct Parser *p, struct Token *nature)
{
    assert(p && nature);
    struct Parser p_ = *p;

    if (!match_identifier(&p_, nature))
        return false;

    skip_whitespace(&p_);
    if (!match_exact(&p_, "Nature"))
        return false;

    skip_whitespace(&p_);
    if (!match_eol(&p_))
        return set_parse_error(p, p_.location, "unexpected character in nature");

    *p = p_;
    return true;
}

__attribute__((warn_unused_result))
static bool parse_attribute(struct Parser *p, struct Token *key, struct Token *value)
{
    assert(p && key && value);

    if (parse_pokemon_nature(p, value))
    {
        static const struct Source nature_source = { .path=NULL, .buffer=(unsigned char *)"Nature", .buffer_n=6 };
        key->source = &nature_source;
        key->location = p->location;
        key->begin = 0;
        key->end = nature_source.buffer_n;
        return true;
    }

    struct Parser p_ = *p;

    if (!match_human_identifier(&p_, key))
        return false;

    skip_whitespace(&p_);
    if (match_exact(&p_, ":"))
    {
        skip_whitespace(&p_);
        match_until_eol(&p_, value);
        if (!match_eol(&p_))
            return set_parse_error(p, p_.location, "unexpected character in attribute");
    }
    else
    {
        return set_parse_error(p, p_.location, "expected ':' or 'Nature'");
    }

    *p = p_;
    return true;
}

__attribute__((warn_unused_result))
static bool parse_pokemon_move(struct Parser *p, struct Token *move)
{
    assert(p && move);
    struct Parser p_ = *p;

    if (!match_exact(&p_, "-"))
        return false;
    skip_whitespace(&p_);
    if (!match_move_identifier(&p_, move))
        return set_parse_error(p, p_.location, "expected move");
    skip_whitespace(&p_);
    if (!match_eol(&p_))
        return set_parse_error(p, p_.location, "unexpected character in move");

    *p = p_;
    return true;
}

static struct String token_string(const struct Token *t)
{
    if (t->source)
    {
        return (struct String) {
            .string = &t->source->buffer[t->begin],
            .string_n = t->end - t->begin,
        };
    }
    else
    {
        return (struct String) {
            .string = NULL,
            .string_n = 0,
        };
    }
}

static bool token_gender(struct Parser *p, const struct Token *t, enum Gender *g)
{
    if (is_literal_token(t, "M") || is_literal_token(t, "Male"))
    {
        *g = GENDER_MALE;
        return true;
    }
    else if (is_literal_token(t, "F") || is_literal_token(t, "Female"))
    {
        *g = GENDER_FEMALE;
        return true;
    }
    else
    {
        return set_parse_error(p, t->location, "invalid gender");
    }
}

static bool token_battle_type(struct Parser *p, const struct Token *t, enum BattleType *g)
{
    if (is_literal_token(t, "Single") || is_literal_token(t, "Singles"))
    {
        *g = BATTLE_TYPE_SINGLE;
        return true;
    }
    else if (is_literal_token(t, "Double") || is_literal_token(t, "Doubles"))
    {
        *g = BATTLE_TYPE_DOUBLE;
        return true;
    }
    else
    {
        return set_parse_error(p, t->location, "invalid battle type");
    }
}

static bool token_stats(struct Parser *p, const struct Token *t, struct Stats *stats, bool require_all)
{
    struct Source source = {
        .path = p->source->path,
        .buffer = p->source->buffer,
        .buffer_n = t->end,
    };
    struct Parser p_ = {
        .source = &source,
        .location = t->location,
        .offset = t->begin,
    };
    bool has_hp = false, has_atk = false, has_def = false, has_spa = false, has_spd = false, has_spe = false;
    for (;;)
    {
        int value;
        skip_whitespace(&p_);
        if (!match_int(&p_, &value))
            return set_parse_error(p, p_.location, "expected integer");

        struct Token stat;
        skip_whitespace(&p_);
        struct SourceLocation stat_location = p_.location;
        if (!match_identifier(&p_, &stat))
            return set_parse_error(p, p_.location, "expected 'HP', 'Atk', 'Def', 'SpA', 'SpD', or 'Spe'");
        if (is_literal_token(&stat, "HP"))
        {
            stats->hp = value;
            has_hp = true;
        }
        else if (is_literal_token(&stat, "Atk"))
        {
            stats->attack = value;
            has_atk = true;
        }
        else if (is_literal_token(&stat, "Def"))
        {
            stats->defense = value;
            has_def = true;
        }
        else if (is_literal_token(&stat, "SpA"))
        {
            stats->special_attack = value;
            has_spa = true;
        }
        else if (is_literal_token(&stat, "SpD"))
        {
            stats->special_defense = value;
            has_spd = true;
        }
        else if (is_literal_token(&stat, "Spe"))
        {
            stats->speed = value;
            has_spe = true;
        }
        else
        {
            return set_parse_error(p, stat_location, "expected 'HP', 'Atk', 'Def', 'SpA', 'SpD', or 'Spe'");
        }

        skip_whitespace(&p_);
        if (match_eof(&p_))
            break;
        else if (!match_exact(&p_, "/"))
            return set_parse_error(p, p_.location, "expected '/' or newline");
    }
    if (require_all && !(has_hp && has_atk && has_def && has_spa && has_spd && has_spe))
        return set_parse_error(p, p_.location, "expected all of 'HP', 'Atk', 'Def', 'SpA', 'SpD', and 'Spe'");
    return true;
}

// '/'-separated strings.
static bool token_human_identifiers(struct Parser *p, const struct Token *t, struct String *ids, int *ids_n, int max_ids_n)
{
    struct Source source = {
        .path = p->source->path,
        .buffer = p->source->buffer,
        .buffer_n = t->end,
    };
    struct Parser p_ = {
        .source = &source,
        .location = t->location,
        .offset = t->begin,
    };
    int n = 0;
    while (n < max_ids_n)
    {
        skip_whitespace(&p_);
        struct Token id;
        if (!match_human_identifier(&p_, &id))
            return set_parse_error(p, p_.location, "expected identifier");
        ids[n++] = token_string(&id);
        skip_whitespace(&p_);
        if (match_eof(&p_))
            break;
        if (n == max_ids_n)
            return set_parse_error(p, p_.location, "too many identifiers");
        else if (!match_exact(&p_, "/"))
            return set_parse_error(p, p_.location, "expected '/' or newline");
    }
    *ids_n = n;
    return true;
}

static bool parse_frontier_draft_tags(struct Parser *p, const struct Token *value, struct Pokemon *pokemon)
{
    struct Source source = *p->source;
    source.buffer_n = value->end;
    struct Parser list = {
        .source = &source,
        .location = value->location,
        .offset = value->begin,
    };
    for (int i = 0; i < MAX_MON_TAGS; i++)
    {
        struct Token token;
        skip_whitespace(&list);
        pokemon->draft_tag_remove[i] = match_exact(&list, "!");
        skip_whitespace(&list);
        if (!match_human_identifier(&list, &token))
            return set_parse_error(p, list.location, "expected a Draft House role");
        pokemon->draft_tags[i] = token_string(&token);
        pokemon->draft_tags_n = i + 1;
        skip_whitespace(&list);
        if (match_eof(&list))
            return true;
        if (!match_exact(&list, "/"))
            return set_parse_error(p, list.location, "expected '/' between Draft House roles");
    }
    return set_parse_error(p, list.location, "too many Draft House roles");
}

static bool token_int(struct Parser *p, const struct Token *t, int *i)
{
    char *end;
    long l = strtol((const char *)&t->source->buffer[t->begin], &end, 10);
    if ((unsigned char *)end != &t->source->buffer[t->end])
        return set_parse_error(p, t->location, "invalid integer");
    if (!(INT_MIN <= l && l <= INT_MAX))
        return set_parse_error(p, t->location, "integer too large");
    *i = l;
    return true;
}

static bool token_bool(struct Parser *p, const struct Token *t, bool *b)
{
    if (is_literal_token(t, "Yes"))
    {
        *b = true;
        return true;
    }
    else if (is_literal_token(t, "No"))
    {
        *b = false;
        return true;
    }
    else
    {
        return set_parse_error(p, t->location, "invalid boolean");
    }
}

static bool parse_pragma(struct Parser *p, struct Parsed *parsed)
{
    assert(p && parsed);
    struct Parser p_ = *p;

    if (!match_exact(&p_, "#pragma"))
        return false;

    // TODO: Require _a_ space between #pragma and trainerproc.
    struct Token id;
    skip_whitespace(&p_);
    if (!match_identifier(&p_, &id))
        return set_show_parse_error(p, p_.location, "expected 'trainerproc'");
    if (!is_literal_token(&id, "trainerproc"))
        return set_show_parse_error(p, id.location, "expected 'trainerproc'");

    skip_whitespace(&p_);
    if (!match_identifier(&p_, &id))
    {
        return set_show_parse_error(p, p_.location, "expected identifier");
    }
    else if (is_literal_token(&id, "ivs"))
    {
        if (parsed->default_ivs_line)
            return set_show_parse_error(p, p_.location, "duplicate #pragma trainerproc ivs");
        parsed->default_ivs_line = p_.location.line;
        skip_whitespace(&p_);
        struct Token t;
        match_until_eol(&p_, &t);
        if (is_literal_token(&t, "explicit"))
            parsed->default_ivs_off = true;
        else if (!token_stats(p, &t, &parsed->default_ivs, true))
            return show_parse_error(p);
    }
    else if (is_literal_token(&id, "level"))
    {
        if (parsed->default_level_line)
            return set_show_parse_error(p, p_.location, "duplicate #pragma trainerproc level");
        parsed->default_level_line = p_.location.line;
        skip_whitespace(&p_);
        struct Token t;
        match_until_eol(&p_, &t);
        if (is_literal_token(&t, "explicit"))
            parsed->default_level_off = true;
        else if (!token_int(p, &t, &parsed->default_level))
            return show_parse_error(p);
    }
    else
    {
        return set_show_parse_error(p, id.location, "unknown pragma");
    }

    if (!match_eol(&p_))
        return set_show_parse_error(p, p_.location, "expected newline");

    *p = p_;
    return true;
}

// Species that are selected based on the explicit gender.
// e.g. 'Nidoran (M)' becomes 'Nidoran-M'.
static const struct {
    const char *species;
    const char *male_species;
    const char *female_species;
} gendered_species[] = {
    { "Basculegion", "Basculegion-M", "Basculegion-F" },
    { "Indeedee", "Indeedee-M", "Indeedee-F" },
    { "Oinkologne", "Oinkologne-M", "Oinkologne-F" },
    { "Meowstic", "Meowstic-M", "Meowstic-F" },
    { "Nidoran", "Nidoran-M", "Nidoran-F" },
    { NULL, NULL, NULL }
};

// Items that are selected based on the explicit form.
// e.g. 'Arceus-Fire' becomes 'Arceus @ Flame Plate'.
static const struct {
    const char *form;
    const char *species;
    const char *item;
} itemed_species[] = {
    { "Arceus-Bug", "Arceus", "Insect Plate" },
    { "Arceus-Dark", "Arceus", "Dread Plate" },
    { "Arceus-Dragon", "Arceus", "Draco Plate" },
    { "Arceus-Electric", "Arceus", "Zap Plate" },
    { "Arceus-Fairy", "Arceus", "Pixie Plate" },
    { "Arceus-Fighting", "Arceus", "Fist Plate" },
    { "Arceus-Fire", "Arceus", "Flame Plate" },
    { "Arceus-Flying", "Arceus", "Sky Plate" },
    { "Arceus-Ghost", "Arceus", "Spooky Plate" },
    { "Arceus-Grass", "Arceus", "Meadow Plate" },
    { "Arceus-Ground", "Arceus", "Earth Plate" },
    { "Arceus-Ice", "Arceus", "Icicle Plate" },
    { "Arceus-Poison", "Arceus", "Toxic Plate" },
    { "Arceus-Psychic", "Arceus", "Mind Plate" },
    { "Arceus-Rock", "Arceus", "Stone Plate" },
    { "Arceus-Steel", "Arceus", "Iron Plate" },
    { "Arceus-Water", "Arceus", "Splash Plate" },
    { "Genesect-Burn", "Genesect", "Burn Drive" },
    { "Genesect-Chill", "Genesect", "Chill Drive" },
    { "Genesect-Douse", "Genesect", "Douse Drive" },
    { "Genesect-Shock", "Genesect", "Shock Drive" },
    { "Ogerpon-Cornerstone", "Ogerpon", "Cornerstone Mask" },
    { "Ogerpon-Hearthflame", "Ogerpon", "Hearthflame Mask" },
    { "Ogerpon-Wellspring", "Ogerpon", "Wellspring Mask" },
    { "Silvally-Bug", "Silvally", "Bug Memory" },
    { "Silvally-Dark", "Silvally", "Dark Memory" },
    { "Silvally-Dragon", "Silvally", "Dragon Memory" },
    { "Silvally-Electric", "Silvally", "Electric Memory" },
    { "Silvally-Fairy", "Silvally", "Fairy Memory" },
    { "Silvally-Fighting", "Silvally", "Fighting Memory" },
    { "Silvally-Fire", "Silvally", "Fire Memory" },
    { "Silvally-Flying", "Silvally", "Flying Memory" },
    { "Silvally-Ghost", "Silvally", "Ghost Memory" },
    { "Silvally-Grass", "Silvally", "Grass Memory" },
    { "Silvally-Ground", "Silvally", "Ground Memory" },
    { "Silvally-Ice", "Silvally", "Ice Memory" },
    { "Silvally-Poison", "Silvally", "Poison Memory" },
    { "Silvally-Psychic", "Silvally", "Psychic Memory" },
    { "Silvally-Rock", "Silvally", "Rock Memory" },
    { "Silvally-Steel", "Silvally", "Steel Memory" },
    { "Silvally-Water", "Silvally", "Water Memory" },
    { NULL, NULL, NULL }
};

static int find_named_constant(struct String value, const char *prefix, const char *const *names, unsigned names_n)
{
    int prefix_n = strlen(prefix);
    int start = 0;
    if (value.string_n >= prefix_n && strncmp((const char *)value.string, prefix, prefix_n) == 0)
        start = prefix_n;

    for (unsigned i = 0; i < names_n; i++)
    {
        int pos = 0, j;
        for (j = start; j < value.string_n; j++)
        {
            unsigned char c = value.string[j];
            if (c == '\'')
                continue;
            if (c >= 'a' && c <= 'z')
                c += 'A' - 'a';
            else if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
                c = '_';
            if (c != names[i][pos])
                break;
            pos++;
        }
        if (j == value.string_n && names[i][pos] == '\0')
            return i;
    }
    return -1;
}

static const char *const sFrontierTeamPreferenceNames[FRONTIER_TEAM_COUNT] = {
    [FRONTIER_TEAM_NONE] = "NONE",
#define FRONTIER_TEAM_NAME(name) [FRONTIER_TEAM_##name] = #name,
    FOREACH_FRONTIER_TEAM_PREFERENCE(FRONTIER_TEAM_NAME)
#undef FRONTIER_TEAM_NAME
};

static bool is_frontier_trainer_attribute(const struct Token *key)
{
    static const char *const attributes[] = {
        "Name", "Pic", "Class", "Gender", "Music", "Starting Weather", "Items", "Battle Type", "AI", "Mugshot", "Starting Status", "Preference", "Specialty",
    };
    for (unsigned i = 0; i < sizeof(attributes) / sizeof(*attributes); i++)
        if (is_literal_token(key, attributes[i]))
            return true;
    return false;
}

static bool parse_frontier_preferences(struct Parser *p, const struct Token *value, struct Trainer *trainer)
{
    struct String names[FRONTIER_TRAINER_MAX_PREFERENCES];
    if (!token_human_identifiers(p, value, names, &trainer->preferences_n, FRONTIER_TRAINER_MAX_PREFERENCES))
        return false;

    for (int i = 0; i < trainer->preferences_n; i++)
    {
        int preference = find_named_constant(names[i], "FRONTIER_TEAM_", sFrontierTeamPreferenceNames, FRONTIER_TEAM_COUNT);
        if (preference <= FRONTIER_TEAM_NONE)
            return set_parse_error(p, value->location, "unknown Frontier team preference");
        for (int j = 0; j < i; j++)
            if (trainer->preferences[j] == (enum FrontierTeamPreference)preference)
                return set_parse_error(p, value->location, "duplicate Frontier team preference");
        trainer->preferences[i] = preference;
    }
    return true;
}

static bool parse_trainer(struct Parser *p, const struct Parsed *parsed, struct Trainer *trainer)
{
    bool any_error = false;
    *trainer = (struct Trainer) {};

    while (match_empty_line(p)) {}
    struct Token id;
    struct Token nickname, species, gender, item;
    if (!parse_section(p, &id, parsed->frontier_mons))
    {
        if (!p->error)
            set_parse_error(p, p->location, "expected '==='");
        show_parse_error(p);
        return false;
    }
    trainer->id = token_string(&id);
    trainer->id_line = id.location.line;

    // Parse trainer attributes.
    struct Token key, value;
    while (parse_attribute(p, &key, &value))
    {
        if (parsed->frontier_brains && !is_literal_token(&key, "Preference"))
        {
            any_error = !set_show_parse_error(p, key.location, "only Preference is supported on a Frontier Brain section");
            continue;
        }
        if (parsed->frontier_trainers)
        {
            int slot = 0;
            while (slot < DIALOGUE_COUNT && !is_literal_token(&key, dialogueKeys[slot]))
                slot++;
            if (slot < DIALOGUE_COUNT)
            {
                struct String text = token_string(&value);
                if (trainer->dialogue_line[slot])
                    any_error = !set_show_parse_error(p, key.location, "duplicate Frontier dialogue");
                trainer->dialogue_line[slot] = value.location.line;
                trainer->dialogue[slot] = text;
                // Only literal text and one explicit line break are supported.
                int breaks = 0;
                for (int i = 0; i < text.string_n; i++)
                {
                    unsigned char c = text.string[i];
                    if (c == '\\' && i > 0 && i + 2 < text.string_n && text.string[i+1] == 'n' && ++breaks == 1)
                    {
                        i++;
                        continue;
                    }
                    if (c < ' ' || strchr("\\\"{}$", c))
                    {
                        any_error = !set_show_parse_error(p, value.location, "invalid Frontier dialogue");
                        break;
                    }
                }
                if (!text.string_n)
                    any_error = !set_show_parse_error(p, value.location, "empty Frontier dialogue");
                continue;
            }
        }
        if (parsed->frontier_trainers && !is_frontier_trainer_attribute(&key))
        {
            any_error = !set_show_parse_error(p, key.location, "unsupported Frontier trainer attribute");
            continue;
        }
        if (is_literal_token(&key, "AI"))
        {
            if (trainer->ai_flags_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'AI'");
            trainer->ai_flags_line = value.location.line;
            if (!token_human_identifiers(p, &value, trainer->ai_flags, &trainer->ai_flags_n, MAX_TRAINER_AI_FLAGS))
                any_error = !show_parse_error(p);
        }
        else if (is_literal_token(&key, "Items"))
        {
            if (trainer->items_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Items'");
            trainer->items_line = value.location.line;
            if (!token_human_identifiers(p, &value, trainer->items, &trainer->items_n, MAX_TRAINER_ITEMS))
                any_error = !show_parse_error(p);
        }
        else if (is_literal_token(&key, "Class"))
        {
            if (trainer->class_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Class'");
            trainer->class_line = value.location.line;
            trainer->class = token_string(&value);
        }
        else if (is_literal_token(&key, "Music"))
        {
            if (trainer->encounter_music_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Music'");
            trainer->encounter_music_line = value.location.line;
            trainer->encounter_music = token_string(&value);
        }
        else if (is_literal_token(&key, "Gender"))
        {
            if (trainer->gender_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Gender'");
            trainer->gender_line = value.location.line;
            if (!token_gender(p, &value, &trainer->gender))
                any_error = !show_parse_error(p);
        }
        else if (is_literal_token(&key, "Pic"))
        {
            if (trainer->pic_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Pic'");
            trainer->pic_line = value.location.line;
            trainer->pic = token_string(&value);
        }
        else if (is_literal_token(&key, "Name"))
        {
            if (trainer->name_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Name'");
            trainer->name_line = value.location.line;
            trainer->name = token_string(&value);
        }
        else if (is_literal_token(&key, "Double Battle"))
        {
            if (trainer->battle_type_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Double Battle' or 'Battle Type'");
            trainer->battle_type_line = value.location.line;
            bool is_double_battle;
            if (!token_bool(p, &value, &is_double_battle))
                any_error = !show_parse_error(p);
            trainer->battle_type = is_double_battle ? BATTLE_TYPE_DOUBLE : BATTLE_TYPE_SINGLE;
        }
        else if (is_literal_token(&key, "Battle Type"))
        {
            if (trainer->battle_type_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Double Battle' or 'Battle Type'");
            trainer->battle_type_line = value.location.line;
            if (!token_battle_type(p, &value, &trainer->battle_type))
                any_error = !show_parse_error(p);
        }
        else if (is_literal_token(&key, "Mugshot"))
        {
            if (trainer->mugshot_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Mugshot'");
            trainer->mugshot_line = value.location.line;
            trainer->mugshot = token_string(&value);
        }
        else if (is_literal_token(&key, "Starting Weather")
              || (is_literal_token(&key, "Starting Status") && value.end - value.begin > 8
                  && !memcmp(value.source->buffer + value.begin, "Weather ", 8)))
        {
            // Accept the sibling branch's "Starting Status: Weather Rain" spelling too.
            if (is_literal_token(&key, "Starting Status"))
                value.begin += 8;
            if (value.end - value.begin > 10 && !memcmp(value.source->buffer + value.end - 10, " Temporary", 10))
            {
                trainer->temporary_weather = true;
                value.end -= 10;
            }
            if (trainer->starting_weather)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Starting Weather'");
            else if (is_literal_token(&value, "Sun"))
                trainer->starting_weather = "WEATHER_DROUGHT";
            else if (is_literal_token(&value, "Rain"))
                trainer->starting_weather = "WEATHER_RAIN";
            else if (is_literal_token(&value, "Sandstorm") || is_literal_token(&value, "Sand"))
                trainer->starting_weather = "WEATHER_SANDSTORM";
            else if (is_literal_token(&value, "Snow"))
                trainer->starting_weather = "WEATHER_TRAINER_SNOW";
            else if (is_literal_token(&value, "Hail"))
                trainer->starting_weather = "WEATHER_TRAINER_HAIL";
            else if (is_literal_token(&value, "Fog"))
                trainer->starting_weather = "WEATHER_FOG_HORIZONTAL";
            else
                any_error = !set_show_parse_error(p, value.location, "expected Sun, Rain, Sandstorm, Snow, Hail or Fog");
        }
        else if (is_literal_token(&key, "Starting Status"))
        {
            if (trainer->starting_status_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Starting Status'");
            trainer->starting_status_line = value.location.line;
            trainer->starting_status = token_string(&value);
        }
        else if (parsed->frontier_trainers && is_literal_token(&key, "Specialty"))
        {
            if (trainer->specialty_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Specialty'");
            trainer->specialty_line = value.location.line;
            trainer->specialty = token_string(&value);
        }
        else if ((parsed->frontier_trainers || parsed->frontier_brains) && is_literal_token(&key, "Preference"))
        {
            if (trainer->preferences_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Preference'");
            trainer->preferences_line = value.location.line;
            if (!parse_frontier_preferences(p, &value, trainer))
                any_error = !show_parse_error(p);
        }
        else if (is_literal_token(&key, "Difficulty"))
        {
            if (trainer->difficulty_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Difficulty'");
            trainer->difficulty_line = value.location.line;
            trainer->difficulty = token_string(&value);
        }
        else if (is_literal_token(&key, "Party Size"))
        {
            if (trainer->party_size_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Party Size'");
            trainer->party_size_line = value.location.line;
            if (!token_int(p, &value, &trainer->party_size))
                any_error = !show_parse_error(p);
        }
        else if (is_literal_token(&key, "Pool Rules"))
        {
            if (trainer->pool_rules_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Pool Rules'");
            trainer->pool_rules_line = value.location.line;
            trainer->pool_rules = token_string(&value);
        }
        else if (is_literal_token(&key, "Pool Pick Functions"))
        {
            if (trainer->pool_pick_functions_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Pool Pick Function'");
            trainer->pool_pick_functions_line = value.location.line;
            trainer->pool_pick_functions = token_string(&value);
        }
        else if (is_literal_token(&key, "Pool Prune"))
        {
            if (trainer->pool_prune_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Pool Prune'");
            trainer->pool_prune_line = value.location.line;
            trainer->pool_prune = token_string(&value);
        }
        else if (is_literal_token(&key, "Copy Pool"))
        {
            if (trainer->copy_pool_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Copy Pool'");
            trainer->copy_pool_line = value.location.line;
            trainer->copy_pool = token_string(&value);
        }
        else if (is_literal_token(&key, "Macro"))
        {
            if (trainer->macro_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Macro'");
            trainer->macro_line = value.location.line;
            trainer->macro = token_string(&value);
        }
        else if (is_literal_token(&key, "Back Pic"))
        {
            if (trainer->back_pic_line)
                any_error = !set_show_parse_error(p, key.location, "duplicate 'Back Pic'");
            trainer->back_pic_line = value.location.line;
            trainer->back_pic = token_string(&value);
        }
        else
        {
            any_error = !set_show_parse_error(p, key.location, "expected one of 'Name', 'Class', 'Pic', 'Gender', 'Music', 'Items', 'Battle Type', 'Difficulty', 'Party Size', 'Pool Rules', 'Pool Pick Functions', 'Pool Prune' or 'AI'");
        }
    }
    if (!parsed->frontier_mons && !trainer->pic_line && !trainer->macro_line)
        any_error = !set_show_parse_error(p, p->location, "expected 'Pic' before Pokemon");
    if (!parsed->frontier_mons && !trainer->name_line && !trainer->macro_line)
        any_error = !set_show_parse_error(p, p->location, "expected 'Name' before Pokemon");
    if (parsed->frontier_trainers)
    {
        for (int i = 1; i < DIALOGUE_COUNT; i++)
            if (!!trainer->dialogue_line[i] != !!trainer->dialogue_line[0])
                return set_show_parse_error(p, id.location, "incomplete Frontier dialogue");
    }
    if (parsed->frontier_trainers || (parsed->frontier_brains && trainer->preferences_line))
    {
        while (match_empty_line(p)) {}
        struct Parser next = *p;
        struct Token next_id;
        if (!match_eof(&next) && !parse_section(&next, &next_id, parsed->frontier_brains))
            return set_show_parse_error(p, p->location, "Frontier trainers cannot contain Pokemon");
        return !any_error;
    }
    if (!match_empty_line(p))
    {
        set_show_parse_error(p, p->location, "expected empty line");

        // Continue if the line is the start of a new Pokemon.
        struct Parser p_ = *p;
        if (!parse_pokemon_header(&p_, &nickname, &species, &gender, &item))
            return false;
    }

    for (int i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *pokemon = &trainer->pokemon[i];

        // Parse first line.
        while (match_empty_line(p)) {}
        if (!parse_pokemon_header(p, &nickname, &species, &gender, &item))
        {
            if (i > 0 || ends_with(trainer->id, "_NONE") || !is_empty_string(trainer->copy_pool))
                break;
            if (!p->error)
                set_parse_error(p, p->location, "expected nickname or species");
            show_parse_error(p);

            // TODO: Continue if a Pokemon starts before the next section.
            // This is difficult to do, because 'Type: Null' is the name
            // of a species, and so 'X: Y' is being parsed as a Pokemon
            // header.
            return false;
        }
        trainer->pokemon_n++;

        if (!is_empty_string(trainer->copy_pool))
        {
            set_show_parse_error(p, p->location, "trainer is set to copy mons from other trainer, but defines their own party");
        }


        pokemon->nickname = token_string(&nickname);
        pokemon->species = token_string(&species);
        if (is_empty_token(&gender))
            pokemon->gender = GENDER_ANY;
        else if (!token_gender(p, &gender, &pokemon->gender))
            any_error = !show_parse_error(p);
        pokemon->item = token_string(&item);
        pokemon->header_line = species.location.line;

        for (int i = 0; gendered_species[i].species; i++)
        {
            if (is_literal_string(pokemon->species, gendered_species[i].species))
            {
                switch (pokemon->gender)
                {
                case GENDER_ANY:
                    break;
                case GENDER_MALE:
                    pokemon->species = literal_string(gendered_species[i].male_species);
                    break;
                case GENDER_FEMALE:
                    pokemon->species = literal_string(gendered_species[i].female_species);
                    break;
                }
                pokemon->gender = GENDER_ANY;
                break;
            }
        }

        for (int i = 0; itemed_species[i].species; i++)
        {
            if (is_literal_string(pokemon->species, itemed_species[i].form)
             && is_empty_string(pokemon->item))
            {
                pokemon->species = literal_string(itemed_species[i].species);
                pokemon->item = literal_string(itemed_species[i].item);
            }
        }

        // Parse Pokemon attributes.
        while (parse_attribute(p, &key, &value))
        {
            if (is_literal_token(&key, "EVs"))
            {
                if (pokemon->evs_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'EVs'");
                pokemon->evs_line = value.location.line;
                if (!token_stats(p, &value, &pokemon->evs, false))
                    any_error = !show_parse_error(p);
            }
            else if (is_literal_token(&key, "IVs"))
            {
                if (pokemon->ivs_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'IVs'");
                pokemon->ivs_line = value.location.line;
                pokemon->ivs = parsed->default_ivs;
                if (!token_stats(p, &value, &pokemon->ivs, parsed->default_ivs_off))
                    any_error = !show_parse_error(p);
            }
            else if (is_literal_token(&key, "Ability"))
            {
                if (pokemon->ability_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Ability'");
                pokemon->ability_line = value.location.line;
                pokemon->ability = token_string(&value);
            }
            else if (is_literal_token(&key, "Level"))
            {
                if (pokemon->level_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Level'");
                pokemon->level_line = value.location.line;
                if (!token_int(p, &value, &pokemon->level))
                    any_error = !show_parse_error(p);
            }
            else if (is_literal_token(&key, "Ball"))
            {
                if (pokemon->ball_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Ball'");
                pokemon->ball_line = value.location.line;
                pokemon->ball = token_string(&value);
            }
            else if (is_literal_token(&key, "Happiness"))
            {
                if (pokemon->friendship_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Happiness'");
                pokemon->friendship_line = value.location.line;
                if (!token_int(p, &value, &pokemon->friendship))
                    any_error = !show_parse_error(p);
            }
            else if (is_literal_token(&key, "Nature"))
            {
                if (pokemon->nature_line)
                    any_error = !set_show_parse_error(p, value.location, "duplicate 'Nature'");
                pokemon->nature_line = value.location.line;
                pokemon->nature = token_string(&value);
            }
            else if (is_literal_token(&key, "Shiny"))
            {
                if (pokemon->shiny_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Shiny'");
                pokemon->shiny_line = value.location.line;
                if (!token_bool(p, &value, &pokemon->shiny))
                    any_error = !show_parse_error(p);
            }
            else if (is_literal_token(&key, "Dynamax"))
            {
                if (pokemon->dynamax_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Dynamax'");
                pokemon->dynamax_line = value.location.line;
                if (!token_bool(p, &value, &pokemon->dynamax))
                    any_error = !show_parse_error(p);
            }
            else if (is_literal_token(&key, "Tera Types"))
            {
                if (!parsed->frontier_mons || pokemon->tera_type_line)
                    any_error = !set_show_parse_error(p, key.location, "expected one Tera Types list per Frontier set");
                pokemon->tera_type_line = value.location.line;
                if (!token_human_identifiers(p, &value, pokemon->tera_choices, &pokemon->tera_choices_n, 3))
                    any_error = !show_parse_error(p);
                else if (pokemon->tera_choices_n != 3)
                    any_error = !set_show_parse_error(p, key.location, "expected three Tera types");
                else
                {
                    for (int i = 0; i < 3; i++)
                    {
                        struct String a = pokemon->tera_choices[i];
                        struct String b = pokemon->tera_choices[(i + 1) % 3];
                        if (a.string_n == b.string_n && !memcmp(a.string, b.string, a.string_n))
                            any_error = !set_show_parse_error(p, key.location, "Tera types must be distinct");
                    }
                    pokemon->tera_type = pokemon->tera_choices[0];
                }
            }
            else if (is_literal_token(&key, "Tera Type"))
            {
                if (pokemon->tera_type_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Tera Type'");
                pokemon->tera_type_line = value.location.line;
                pokemon->tera_type = token_string(&value);
            }
            else if (is_literal_token(&key, "Tags"))
            {
                if (pokemon->tags_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Tags'");
                pokemon->tags_line = value.location.line;
                if (!token_human_identifiers(p, &value, pokemon->tags, &pokemon->tags_n, MAX_MON_TAGS))
                    any_error = !show_parse_error(p);
            }
            else if (is_literal_token(&key, "Points"))
            {
                if (!parsed->frontier_mons || pokemon->points_line)
                    any_error = !set_show_parse_error(p, key.location, "expected one Points value per Frontier set");
                pokemon->points_line = value.location.line;
                if (!token_int(p, &value, &pokemon->points))
                    any_error = !show_parse_error(p);
                else if (pokemon->points < 1 || pokemon->points > 48)
                    any_error = !set_show_parse_error(p, value.location, "Points must be between 1 and 48");
            }
            else if (is_literal_token(&key, "Draft Tags"))
            {
                if (!parsed->frontier_mons)
                    any_error = !set_show_parse_error(p, key.location, "'Draft Tags' requires a Frontier set");
                if (pokemon->draft_tags_line)
                    any_error = !set_show_parse_error(p, key.location, "duplicate 'Draft Tags'");
                pokemon->draft_tags_line = value.location.line;
                if (!parse_frontier_draft_tags(p, &value, pokemon))
                    any_error = !show_parse_error(p);
            }
            else
            {
                any_error = !set_show_parse_error(p, key.location, "expected one of 'EVs', 'IVs', 'Ability', 'Level', 'Ball', 'Happiness', 'Nature', 'Shiny', 'Dynamax', or 'Tera Type'");
            }
        }

        if (parsed->frontier_mons && !parsed->frontier_brains && !pokemon->points_line)
            any_error = !set_show_parse_error(p, id.location, "missing Frontier Points");
        if (!pokemon->level_line && !parsed->frontier_mons)
        {
            if (!parsed->default_level_off)
            {
                pokemon->level = parsed->default_level;
                pokemon->level_line = p->location.line;
            }
            else
            {
                any_error = !set_show_parse_error(p, p->location, "expected 'Level' before moves");
            }
        }
        if (!pokemon->ivs_line)
        {
            if (!parsed->default_ivs_off && !parsed->frontier_mons)
            {
                pokemon->ivs = parsed->default_ivs;
                pokemon->ivs_line = p->location.line;
            }
            else
            {
                any_error = !set_show_parse_error(p, p->location, "expected 'IVs' before moves");
            }
        }

        // Parse moves.
        for (int j = 0; j < MAX_MON_MOVES; j++)
        {
            struct Token move;
            if (!parse_pokemon_move(p, &move))
            {
                struct Parser p_ = *p;
                if (match_eof(&p_) || match_empty_line(&p_))
                    break;
            }
            else
            {
                if (pokemon->moves_n == 0)
                    pokemon->move1_line = move.location.line;
                pokemon->moves[pokemon->moves_n] = token_string(&move);
                pokemon->moves_n++;
            }
        }

        if (match_eof(p))
            break;
        if (!match_empty_line(p))
        {
            set_show_parse_error(p, p->location, "expected empty line");

            // Continue if the line is the start of a new Pokemon.
            struct Parser p_ = *p;
            if (!parse_pokemon_header(&p_, &nickname, &species, &gender, &item))
                return false;
        }
    }

    if (trainer->party_size_line && trainer->party_size > trainer->pokemon_n && is_empty_string(trainer->copy_pool))
    {
        set_show_parse_error(p, p->location, "partySize larger than supplied pool");
    }

    return !any_error;
}

static void parse(struct Parser *p, struct Parsed *parsed)
{
    parsed->source = p->source;
    int trainers_c = 256;
    parsed->trainers = malloc(sizeof(*parsed->trainers) * trainers_c);
    parsed->trainers_n = 0;
    assert(parsed->trainers);
    for (;;)
    {
        while (match_empty_line(p)) {}
        if (!parse_pragma(p, parsed))
            break;
    }
    for (;;)
    {
        if (parsed->trainers_n == trainers_c)
        {
            trainers_c *= 2;
            struct Trainer *trainers_ = realloc(parsed->trainers, sizeof(*parsed->trainers) * trainers_c);
            assert(trainers_);
            parsed->trainers = trainers_;
        }
        struct Trainer *trainer = &parsed->trainers[parsed->trainers_n];
        while (match_empty_line(p)) {}
        if (match_eof(p))
            break;
        if (!parse_trainer(p, parsed, trainer))
        {
            struct Token t;
            // Skip to the next trainer.
            for (;;)
            {
                struct Parser p_ = *p;
                if (match_eof(&p_) || parse_section(&p_, &t, parsed->frontier_mons))
                    break;
                skip_line(p);
            }
        }
        else
        {
            parsed->trainers_n++;
        }
    }
}

static void fprint_string(FILE *f, struct String s)
{
    fprintf(f, "%.*s", s.string_n, s.string);
}

static void fprint_bool(FILE *f, bool b)
{
    fprintf(f, b ? "TRUE" : "FALSE");
}

static void fprint_stats(FILE *f, const char *macro, struct Stats stats)
{
    fprintf(f, "%s(%d, %d, %d, %d, %d, %d)", macro, stats.hp, stats.attack, stats.defense, stats.speed, stats.special_attack, stats.special_defense);
}

static bool is_constant(struct String s, const char *prefix)
{
    for (int i = 0;; i++)
    {
        if (i == s.string_n)
            return false;
        else if (prefix[i] == '\0')
            return s.string[i] == '_';
        else if (prefix[i] != s.string[i])
            return false;
    }
}

static void fprint_constant(FILE *f, const char *prefix, struct String s)
{
    if (!is_constant(s, prefix)) fprintf(f, "%s_", prefix);
    if (s.string_n > 0)
    {
        for (int i = 0; i < s.string_n; i++)
        {
            unsigned char c = s.string[i];
            if (('A' <= c && c <= 'Z') || ('0' <= c && c <= '9'))
                fputc(c, f);
            else if ('a' <= c && c <= 'z')
                fputc(c - 'a' + 'A', f);
            else if (c == '\'')
                ;
            else
                fputc('_', f);
        }
    }
    else
    {
        fprintf(f, "NONE");
    }
}

// This is a really stupid helper for 'fprint_species'.
static bool is_utf8_character(struct String s, int *i, const unsigned char *utf8)
{
    for (int j = *i;; j++, utf8++)
    {
        if (*utf8 == '\0')
        {
            *i = j - 1; // '- 1' because of the '++' in 'fprint_species'.
            return true;
        }
        else if (j == s.string_n || s.string[j] != *utf8)
        {
            return false;
        }
    }
}

static void fprint_species(FILE *f, const char *prefix, struct String s)
{
    if (!is_constant(s, prefix)) fprintf(f, "%s_", prefix);

    if (s.string_n == 0)
    {
        fprintf(f, "NONE");
    }
    else
    {
        bool underscore = false;
        static const unsigned char *male = (unsigned char *)u8"\u2642";
        static const unsigned char *female = (unsigned char *)u8"\u2640";
        static const unsigned char *e_diacritic = (unsigned char *)u8"\u00e9";
        static const unsigned char *right_single_quotation_mark = (unsigned char *)u8"\u2019";
        for (int i = 0; i < s.string_n; i++)
        {
            unsigned char c = s.string[i];
            if (('A' <= c && c <= 'Z') || ('0' <= c && c <= '9'))
            {
                if (underscore)
                    fputc('_', f);
                underscore = false;
                fputc(c, f);
            }
            else if ('a' <= c && c <= 'z')
            {
                if (underscore)
                    fputc('_', f);
                underscore = false;
                fputc(c - 'a' + 'A', f);
            }
            else if (c == '\'' || c == '%' || is_utf8_character(s, &i, right_single_quotation_mark))
            {
                // Do nothing.
            }
            else if (is_utf8_character(s, &i, male))
            {
                underscore = false;
                fprintf(f, "_M");
            }
            else if (is_utf8_character(s, &i, female))
            {
                underscore = false;
                fprintf(f, "_F");
            }
            else if (is_utf8_character(s, &i, e_diacritic))
            {
                if (underscore)
                    fputc('_', f);
                underscore = false;
                fputc('E', f);
            }
            else
            {
                underscore = true;
            }
        }
    }
}

static void fprint_pokemon(FILE *f, const struct Pokemon *pokemon, bool frontierMon)
{
    if (!is_empty_string(pokemon->nickname))
    {
        fprintf(f, "#line %d\n", pokemon->header_line);
        fprintf(f, "            .nickname = COMPOUND_STRING(\"");
        fprint_string(f, pokemon->nickname);
        fprintf(f, "\"),\n");
    }

    fprintf(f, "#line %d\n", pokemon->header_line);
    fprintf(f, "            .species = ");
    fprint_species(f, "SPECIES", pokemon->species);
    fprintf(f, ",\n");

    switch (pokemon->gender)
    {
        case GENDER_ANY:
            if (!frontierMon)
                fprintf(f, "            .gender = TRAINER_MON_RANDOM_GENDER,\n");
            break;
        case GENDER_MALE:
            fprintf(f, "#line %d\n", pokemon->header_line);
            fprintf(f, "            .gender = TRAINER_MON_MALE,\n");
            break;
        case GENDER_FEMALE:
            fprintf(f, "#line %d\n", pokemon->header_line);
            fprintf(f, "            .gender = TRAINER_MON_FEMALE,\n");
            break;
    }

    if (!is_empty_string(pokemon->item))
    {
        fprintf(f, "#line %d\n", pokemon->header_line);
        fprintf(f, "            .heldItem = ");
        fprint_constant(f, "ITEM", pokemon->item);
        fprintf(f, ",\n");
    }

    if (pokemon->evs_line)
    {
        fprintf(f, "#line %d\n", pokemon->evs_line);
        fprintf(f, "            .ev = ");
        fprint_stats(f, "TRAINER_PARTY_EVS", pokemon->evs);
        fprintf(f, ",\n");
    }

    if (pokemon->ivs_line)
    {
        fprintf(f, "#line %d\n", pokemon->ivs_line);
        if (frontierMon)
            fprintf(f, "            .hasFixedIv = TRUE,\n");
        fprintf(f, "            .iv = ");
        fprint_stats(f, "TRAINER_PARTY_IVS", pokemon->ivs);
        fprintf(f, ",\n");
    }

    if (pokemon->ability_line)
    {
        fprintf(f, "#line %d\n", pokemon->ability_line);
        fprintf(f, "            .ability = ");
        fprint_constant(f, "ABILITY", pokemon->ability);
        fprintf(f, ",\n");
    }

    if (pokemon->level_line)
    {
        fprintf(f, "#line %d\n", pokemon->level_line);
        fprintf(f, "            .lvl = %d,\n", pokemon->level);
    }

    if (pokemon->ball_line)
    {
        fprintf(f, "#line %d\n", pokemon->ball_line);
        fprintf(f, "            .ball = ");
        fprint_constant(f, "ITEM", pokemon->ball);
        fprintf(f, ",\n");
    }

    if (pokemon->friendship_line)
    {
        fprintf(f, "#line %d\n", pokemon->friendship_line);
        fprintf(f, "            .friendship = %d,\n", pokemon->friendship);
    }

    if (pokemon->nature_line)
    {
        fprintf(f, "#line %d\n", pokemon->nature_line);
        fprintf(f, "            .nature = ");
        fprint_constant(f, "NATURE", pokemon->nature);
        fprintf(f, ",\n");
    }
    else
    {
        fprintf(f, "            .nature = NATURE_HARDY,\n");
    }

    if (pokemon->shiny_line)
    {
        fprintf(f, "#line %d\n", pokemon->shiny_line);
        fprintf(f, "            .isShiny = ");
        fprint_bool(f, pokemon->shiny);
        fprintf(f, ",\n");
    }


    if (pokemon->dynamax)
    {
        fprintf(f, "            .shouldUseDynamax = TRUE,\n");
    }
    else if (pokemon->tera_type_line)
    {
        fprintf(f, "#line %d\n", pokemon->tera_type_line);
        fprintf(f, "            .teraType = ");
        fprint_constant(f, "TYPE", pokemon->tera_type);
        if (pokemon->tera_choices_n == 3)
        {
            fprintf(f, ", .teraDefense = ");
            fprint_constant(f, "TYPE", pokemon->tera_choices[1]);
            fprintf(f, ", .teraFlex = ");
            fprint_constant(f, "TYPE", pokemon->tera_choices[2]);
        }
        fprintf(f, ",\n");
    }

    if (pokemon->tags_line)
    {
        fprintf(f, "#line %d\n", pokemon->tags_line);
        fprintf(f, "            .tags = ");
        for (int i = 0; i < pokemon->tags_n; i++)
        {
            if (i > 0)
                fprintf(f, " | ");
            fprint_constant(f, "MON_POOL_TAG", pokemon->tags[i]);
        }
        fprintf(f, ",\n");
    }

    if (frontierMon && pokemon->points_line)
        fprintf(f, "        .draftPoints = %d,\n", pokemon->points);
    if (pokemon->draft_tags_line)
    {
        fprintf(f, "#line %d\n", pokemon->draft_tags_line);
        for (int remove = 0; remove <= 1; remove++)
        {
            fprintf(f, "            .draftRoles%s = 0", remove ? "Remove" : "Add");
            for (int i = 0; i < pokemon->draft_tags_n; i++)
            {
                if (pokemon->draft_tag_remove[i] == (remove != 0))
                {
                    fprintf(f, " | ");
                    fprint_constant(f, "DRAFT_ROLE", pokemon->draft_tags[i]);
                }
            }
            fprintf(f, ",\n");
        }
    }

    if (pokemon->moves_n > 0)
    {
        fprintf(f, "            .moves = {\n");
        fprintf(f, "#line %d\n", pokemon->move1_line);
        for (int k = 0; k < pokemon->moves_n; k++)
        {
            fprintf(f, "                ");
            fprint_constant(f, "MOVE", pokemon->moves[k]);
            fprintf(f, ",\n");
        }
        fprintf(f, "            },\n");
    }

}

static void fprint_frontier_mons(FILE *f, const struct Parsed *parsed)
{
    fprintf(f, "/* Generated by trainerproc from %s. */\n", parsed->source->path);
    fprintf(f, "const struct TrainerMon gCustomBattleFrontierMons[NUM_CUSTOM_FRONTIER_MONS] =\n{\n");
    for (int i = 0; i < parsed->trainers_n; i++)
    {
        const struct Trainer *entry = &parsed->trainers[i];
        fprintf(f, "    [");
        fprint_constant(f, "CUSTOM_FRONTIER_MON", entry->id);
        fprintf(f, "] =\n    {\n");
        fprint_pokemon(f, &entry->pokemon[0], true);
        fprintf(f, "    },\n");
    }
    fprintf(f, "};\n");
}

static void fprint_frontier_brains(FILE *f, const struct Parsed *parsed)
{
    fprintf(f, "/* Generated by trainerproc from %s. */\n", parsed->source->path);
    for (int i = 0; i < parsed->trainers_n; i++)
    {
        const struct Trainer *entry = &parsed->trainers[i];
        fprintf(f, "#line %d \"%s\"\n", entry->id_line, parsed->source->path);
        if (entry->preferences_n)
        {
            fprintf(f, "static const enum FrontierTeamPreference ");
            fprint_constant(f, "sBrain", entry->id);
            fprintf(f, "[FRONTIER_TRAINER_MAX_PREFERENCES] = {\n");
            for (int j = 0; j < entry->preferences_n; j++)
                fprintf(f, "    FRONTIER_TEAM_%s,\n", sFrontierTeamPreferenceNames[entry->preferences[j]]);
        }
        else
        {
            fprintf(f, "static const struct TrainerMon ");
            fprint_constant(f, "sBrain", entry->id);
            fprintf(f, "[] = {\n");
            for (int j = 0; j < entry->pokemon_n; j++)
            {
                fprintf(f, "    {\n");
                fprint_pokemon(f, &entry->pokemon[j], true);
                fprintf(f, "    },\n");
            }
        }
        fprintf(f, "};\n\n");
    }
}

static void fprint_trainer_attributes(FILE *f, const struct Trainer *trainer)
{
    if (!is_empty_string(trainer->name))
    {
        fprintf(f, "#line %d\n", trainer->name_line);
        fprintf(f, "        .trainerName = _(\"");
        fprint_string(f, trainer->name);
        fprintf(f, "\"),\n");
    }

    if (!is_empty_string(trainer->class))
    {
        fprintf(f, "#line %d\n", trainer->class_line);
        fprintf(f, "        .trainerClass = ");
        fprint_constant(f, "TRAINER_CLASS", trainer->class);
        fprintf(f, ",\n");
    }

    if (!is_empty_string(trainer->pic))
    {
        fprintf(f, "#line %d\n", trainer->pic_line);
        fprintf(f, "        .trainerPic = ");
        fprint_constant(f, "TRAINER_PIC", trainer->pic);
        fprintf(f, ",\n");
    }

    fprintf(f, "        .encounterMusic_gender =\n");
    if (trainer->gender == GENDER_FEMALE)
    {
        fprintf(f, "#line %d\n", trainer->gender_line);
        fprintf(f, "F_TRAINER_FEMALE | \n");
    }
    if (!is_empty_string(trainer->encounter_music))
    {
        fprintf(f, "#line %d\n", trainer->encounter_music_line);
        fprintf(f, "            ");
        fprint_constant(f, "TRAINER_ENCOUNTER_MUSIC", trainer->encounter_music);
    }
    else
    {
        fprintf(f, "0");
    }
    fprintf(f, ",\n");

    if (trainer->items_n > 0)
    {
        fprintf(f, "#line %d\n", trainer->items_line);
        fprintf(f, "        .items = { ");
        for (int i = 0; i < trainer->items_n; i++)
        {
            if (i > 0)
                fprintf(f, ", ");
            fprint_constant(f, "ITEM", trainer->items[i]);
        }
        fprintf(f, " },\n");
    }

    if (trainer->battle_type_line)
    {
        fprintf(f, "#line %d\n", trainer->battle_type_line);
        fprintf(f, "        .battleType = ");
        if (trainer->battle_type == BATTLE_TYPE_DOUBLE)
            fprintf(f, "TRAINER_BATTLE_TYPE_DOUBLES,\n");
        else
            fprintf(f, "TRAINER_BATTLE_TYPE_SINGLES,\n");
    }

    if (trainer->ai_flags_n > 0)
    {
        fprintf(f, "#line %d\n", trainer->ai_flags_line);
        fprintf(f, "        .aiFlags = ");
        for (int i = 0; i < trainer->ai_flags_n; i++)
        {
            if (i > 0)
                fprintf(f, " | ");
            fprint_constant(f, "AI_FLAG", trainer->ai_flags[i]);
        }
        fprintf(f, ",\n");
    }

    if (!is_empty_string(trainer->mugshot))
    {
        fprintf(f, "#line %d\n", trainer->mugshot_line);
        fprintf(f, "        .mugshotColor = ");
        fprint_constant(f, "MUGSHOT_COLOR", trainer->mugshot);
        fprintf(f, ",\n");
    }

    if (trainer->starting_weather)
        fprintf(f, "        .startingWeather = %s%s,\n", trainer->starting_weather,
                trainer->temporary_weather ? " | WEATHER_TRAINER_TEMPORARY" : "");
    if (!is_empty_string(trainer->starting_status))
    {
        fprintf(f, "#line %d\n", trainer->starting_status_line);
        fprintf(f, "        .startingStatus = ");
        fprint_constant(f, "STARTING_STATUS", trainer->starting_status);
        fprintf(f, ",\n");
    }
}

static void fprint_frontiertrainers(FILE *f, const struct Parsed *parsed)
{
    fprintf(f, "// DO NOT MODIFY! Generated from %s by trainerproc.\n", parsed->source->path);
    fprintf(f, "#ifndef GUARD_GENERATED_FRONTIERTRAINERS_H\n#define GUARD_GENERATED_FRONTIERTRAINERS_H\n\n");
    fprintf(f, "#include \"global.h\"\n#include \"data.h\"\n#include \"battle_transition.h\"\n#include \"constants/battle_ai.h\"\n");
    fprintf(f, "#include \"frontiertrainers_data.h\"\n\n");
    fprintf(f, "enum FrontierTrainerId\n{\n");
    for (int i = 0; i < parsed->trainers_n; i++)
    {
        fprintf(f, "    ");
        fprint_constant(f, "FRONTIER_TRAINER", parsed->trainers[i].id);
        fprintf(f, ",\n");
    }
    fprintf(f, "    FRONTIER_TRAINER_COUNT\n};\n\n");
    fprintf(f, "struct FrontierTrainer\n{\n");
    fprintf(f, "    struct Trainer trainer;\n");
    fprintf(f, "    u32 specialty;\n");
    fprintf(f, "    const struct FrontierDialogue *dialogue;\n");
    fprintf(f, "    enum FrontierTeamPreference preferences[FRONTIER_TRAINER_MAX_PREFERENCES];\n");
    fprintf(f, "};\n\n");
    fprintf(f, "static const struct FrontierTrainer gFrontierTrainers[FRONTIER_TRAINER_COUNT] =\n{\n");
    fprintf(f, "#line 1 \"%s\"\n", parsed->source->path);
    for (int i = 0; i < parsed->trainers_n; i++)
    {
        const struct Trainer *trainer = &parsed->trainers[i];
        fprintf(f, "#line %d\n", trainer->id_line);
        fprintf(f, "    [");
        fprint_constant(f, "FRONTIER_TRAINER", trainer->id);
        fprintf(f, "] =\n    {\n        .trainer =\n        {\n");
        fprint_trainer_attributes(f, trainer);
        fprintf(f, "        },\n");
        if (trainer->dialogue_line[0])
        {
            fprintf(f, "        .dialogue = &(const struct FrontierDialogue){\n");
            for (int j = 0; j < DIALOGUE_COUNT; j++)
            {
                fprintf(f, "#line %d\n            .%c%s = COMPOUND_STRING(\"", trainer->dialogue_line[j],
                        dialogueKeys[j][0] - 'A' + 'a', dialogueKeys[j] + 1);
                fprint_string(f, trainer->dialogue[j]);
                fprintf(f, "\"),\n");
            }
            fprintf(f, "        },\n");
        }
        if (trainer->specialty_line)
        {
            fprintf(f, "#line %d\n        .specialty = 1u << ", trainer->specialty_line);
            fprint_constant(f, "TYPE", trainer->specialty);
            fprintf(f, ",\n");
        }
        if (trainer->preferences_n > 0)
        {
            fprintf(f, "#line %d\n", trainer->preferences_line);
            fprintf(f, "        .preferences = { ");
            for (int j = 0; j < trainer->preferences_n; j++)
            {
                if (j > 0)
                    fprintf(f, ", ");
                fprintf(f, "FRONTIER_TEAM_%s", sFrontierTeamPreferenceNames[trainer->preferences[j]]);
            }
            fprintf(f, " },\n");
        }
        fprintf(f, "    },\n");
    }
    fprintf(f, "};\n\n#endif // GUARD_GENERATED_FRONTIERTRAINERS_H\n");
}

static void fprint_trainers(const char *output_path, FILE *f, struct Parsed *parsed)
{
    fprintf(f, "//\n");
    fprintf(f, "// DO NOT MODIFY THIS FILE! It is auto-generated from %s\n", parsed->source->path);
    fprintf(f, "//\n");
    fprintf(f, "// If you want to modify this file see expansion PR #7154\n");
    fprintf(f, "//\n");
    fprintf(f, "\n");

    fprintf(f, "#line 1 \"%s\"\n", parsed->source->path);
    fprintf(f, "\n");

    for (int i = 0; i < parsed->trainers_n; i++)
    {
        struct Trainer *trainer = &parsed->trainers[i];
        fprintf(f, "#line %d\n", trainer->id_line);
        if (is_empty_string(trainer->difficulty))
            trainer->difficulty = literal_string("Normal");
        else
            fprintf(f, "#line %d\n", trainer->difficulty_line);
        fprint_constant(f, "    [DIFFICULTY",trainer->difficulty);
        fprintf(f, "]");

        fprintf(f, "[");
        fprint_string(f, trainer->id);
        fprintf(f, "] =\n");
        fprintf(f, "    {\n");

        fprint_trainer_attributes(f, trainer);

        if (!is_empty_string(trainer->pool_rules))
        {
            fprintf(f, "#line %d\n", trainer->pool_rules_line);
            fprintf(f, "        .poolRuleIndex = ");
            fprint_constant(f, "POOL_RULESET", trainer->pool_rules);
            fprintf(f, ",\n");
        }

        if (!is_empty_string(trainer->pool_pick_functions))
        {
            fprintf(f, "#line %d\n", trainer->pool_pick_functions_line);
            fprintf(f, "        .poolPickIndex = ");
            fprint_constant(f, "POOL_PICK", trainer->pool_pick_functions);
            fprintf(f, ",\n");
        }

        if (!is_empty_string(trainer->pool_prune))
        {
            fprintf(f, "#line %d\n", trainer->pool_prune_line);
            fprintf(f, "        .poolPruneIndex = ");
            fprint_constant(f, "POOL_PRUNE", trainer->pool_prune);
            fprintf(f, ",\n");
        }

        if (!is_empty_string(trainer->copy_pool))
        {
            fprintf(f, "#line %d\n", trainer->copy_pool_line);
            fprintf(f, "        .overrideTrainer = ");
            fprint_string(f, trainer->copy_pool);
            fprintf(f, ",\n");
        }
        if (!is_empty_string(trainer->back_pic))
        {
            fprintf(f, "#line %d\n", trainer->back_pic_line);
            fprintf(f, "        .trainerBackPic = ");
            fprint_constant(f, "TRAINER_BACK_PIC", trainer->back_pic);
            fprintf(f, ",\n");
        }
        else // defaults to front pic in absence of defined back pic
        {
            fprintf(f, "#line %d\n", trainer->back_pic_line);
            fprintf(f, "        .trainerBackPic = ");
            fprint_constant(f, "TRAINER_PIC", trainer->pic);
            fprintf(f, ",\n");
        }
        
        if (trainer->macro_line)
        {
            fprintf(f, "#line %d\n", trainer->macro_line);
            fprintf(f, "        ");
            fprint_string(f, trainer->macro);
            fprintf(f, "\n");
        }

        if (trainer->party_size_line)
        {
            fprintf(f, "#line %d\n", trainer->party_size_line);
            fprintf(f, "        .partySize = %d,\n", trainer->party_size);
            if (is_empty_string(trainer->copy_pool))
            {
                fprintf(f, "        .poolSize = %d,\n", trainer->pokemon_n);
                fprintf(f, "        .party = (const struct TrainerMon[])\n");
                fprintf(f, "        {\n");
            }
        }
        else if (is_empty_string(trainer->copy_pool))
        {
            fprintf(f, "        .partySize = %d,\n", trainer->pokemon_n);
            fprintf(f, "        .party = (const struct TrainerMon[])\n");
            fprintf(f, "        {\n");
        }

        for (int j = 0; j < trainer->pokemon_n && is_empty_string(trainer->copy_pool); j++)
        {
            struct Pokemon *pokemon = &trainer->pokemon[j];
            fprintf(f, "            {\n");

            fprint_pokemon(f, pokemon, false);
            fprintf(f, "            },\n");
        }
        if (is_empty_string(trainer->copy_pool))
            fprintf(f, "        },\n");
        fprintf(f, "    },\n");
    }
}

static void usage(FILE *file, char *argv0)
{
    fprintf(file, "Usage: %s [-f | -t | -b] -o <output> <source>\n", argv0);
}

int main(int argc, char *argv[])
{
    int status = 1;
    FILE *source_file = NULL;
    FILE *output_file = NULL;
    unsigned char *source_buffer = NULL;
    struct Parsed parsed = {
        .default_ivs = { 31, 31, 31, 31, 31, 31 },
        .default_level = 100,
    };

    const char *source_path = NULL;
    const char *output_path = NULL;
    const char *real_source_path = NULL;

    int opt;
    while ((opt = getopt(argc, argv, "fbti:o:")) != -1)
    {
        switch (opt)
        {
        case 't':
            parsed.frontier_trainers = true;
            break;
        case 'f':
            parsed.frontier_mons = true;
            break;
        case 'b':
            parsed.frontier_brains = true;
            break;
        case 'i':
            real_source_path = optarg;
            break;
        case 'o':
            output_path = optarg;
            break;
        default:
            fprintf(stderr, "unknown option '%c'\n", opt);
            usage(stderr, argv[0]);
            goto exit;
        }
    }

    if (!output_path || parsed.frontier_mons + parsed.frontier_trainers + parsed.frontier_brains > 1)
    {
        usage(stderr, argv[0]);
        goto exit;
    }

    // Brain teams share the facility set syntax and fixed IV handling.
    if (parsed.frontier_brains)
        parsed.frontier_mons = true;
    if (optind != argc - 1)
    {
        usage(stderr, argv[0]);
        goto exit;
    }
    source_path = argv[optind++];

    int source_buffer_n;
    if (strcmp(source_path, "-") == 0)
    {
        source_file = stdin;
        source_path = "<stdin>";

        int source_buffer_c = 4096;
        source_buffer_n = 0;
        for (;;)
        {
            if (!(source_buffer = realloc(source_buffer, source_buffer_c)))
            {
                fprintf(stderr, "could not allocate %d bytes\n", source_buffer_c);
                goto exit;
            }

            source_buffer_n += fread(&source_buffer[source_buffer_n], 1, source_buffer_c - source_buffer_n, source_file);
            if (source_buffer_n < source_buffer_c)
                break;

            source_buffer_c += source_buffer_n / 2; // 1.5x growth rate.
        }
    }
    else
    {
        source_file = fopen(source_path, "r");
        if (source_file == NULL)
        {
            fprintf(stderr, "could not open '%s' for reading\n", source_path);
            goto exit;
        }

        fseek(source_file, 0, SEEK_END);
        long source_buffer_n_ = ftell(source_file);
        if (source_buffer_n_ > INT_MAX)
        {
            fprintf(stderr, "could not read '%s': too big\n", source_path);
            goto exit;
        }

        source_buffer_n = source_buffer_n_;

        if (!(source_buffer = malloc(source_buffer_n)))
        {
            fprintf(stderr, "could not allocate %d bytes\n", source_buffer_n);
            goto exit;
        }
        rewind(source_file);
        if (fread(source_buffer, 1, source_buffer_n, source_file) < source_buffer_n)
        {
            fprintf(stderr, "could not read '%s'\n", source_path);
            goto exit;
        }
    }

    struct Source source = {
        .path = real_source_path ? real_source_path : source_path,
        .buffer = source_buffer,
        .buffer_n = source_buffer_n,
    };
    struct Parser parser = {
        .source = &source,
        .location = { .line = 1, .column = 1 },
        .offset = 0,
    };
    parse(&parser, &parsed);
    if (parser.fatal_error)
    {
        goto exit;
    }

    if (parsed.frontier_trainers && parsed.trainers_n == 0)
    {
        fprintf(stderr, "%s: Frontier trainer list is empty\n", source.path);
        goto exit;
    }
    if (parsed.frontier_mons)
    {
        if (parsed.trainers_n == 0)
        {
            fprintf(stderr, "%s: Frontier roster is empty\n", source.path);
            goto exit;
        }
        for (int i = 0; i < parsed.trainers_n; i++)
        {
            const struct Trainer *entry = &parsed.trainers[i];
            if (parsed.frontier_brains)
            {
                for (int j = 0; j < entry->pokemon_n; j++)
                {
                    const struct Pokemon *mon = &entry->pokemon[j];
                    if (!mon->evs_line || !mon->ability_line || !mon->nature_line || !mon->tera_type_line || mon->moves_n != MAX_MON_MOVES)
                    {
                        fprintf(stderr, "%s:%d: Brain sets require EVs, ability, nature, Tera type and four moves\n", source.path, mon->header_line);
                        goto exit;
                    }
                }
            }
            else if (entry->pokemon_n != 1)
            {
                fprintf(stderr, "%s:%d: Frontier entries require exactly one set\n", source.path, entry->id_line);
                goto exit;
            }
        }
    }

    if (strcmp(output_path, "-") == 0)
    {
        output_file = stdout;
        output_path = "<stdout>";
    }
    else
    {
        output_file = fopen(output_path, "w");
        if (output_file == NULL)
        {
            fprintf(stderr, "could not open '%s' for writing\n", output_path);
            goto exit;
        }
    }
    if (parsed.frontier_brains)
        fprint_frontier_brains(output_file, &parsed);
    else if (parsed.frontier_mons)
        fprint_frontier_mons(output_file, &parsed);
    else if (parsed.frontier_trainers)
        fprint_frontiertrainers(output_file, &parsed);
    else
        fprint_trainers(output_path, output_file, &parsed);

    status = 0;

exit:
    if (output_file) fclose(output_file);
    if (parsed.trainers) free(parsed.trainers);
    if (source_buffer) free(source_buffer);
    if (source_file) fclose(source_file);
    return status;
}
