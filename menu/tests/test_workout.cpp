#include "workout/fitness.hpp"

#include "check.hpp"
#include "game.hpp"

#include <algorithm>
#include <cstring>

using namespace ol;

/* --- The characters -------------------------------------------------------------------------- */

namespace {

constexpr uint32_t luciaAttributes = 0x2fe5af54;
constexpr uint32_t luciaOwner = 0xd058819f;
constexpr uint32_t luciaStats = 0xb3634b85;
constexpr uint32_t jasonOwner = 0x072b3ff4;
constexpr uint32_t jasonStats = 0x25350e5c;

constexpr uint32_t now = 1'000'000; /* seconds */
constexpr int32_t pointsForLevel = 30;
constexpr int32_t hoursForLevel = 100;
constexpr uint32_t window = hoursForLevel * 360; /* a tenth of it */

struct Pair {
    uint32_t first;
    uint32_t second;
};

/* The game's list of pairs, with as much room as there. */
struct Pairs {
    static constexpr uint32_t capacity = 225;

    struct Memory {
        uint32_t unknown1[2];
        uint32_t capacity;
        uint32_t unknown2[7];
        Pair pairs[Pairs::capacity];
    };

    uint64_t unknown;
    Memory *memory;
    uint32_t count;
};

/* Level, points, and what counts up to the next level. */
struct Training {
    int32_t level;
    int32_t points;
    int32_t sessions;
};

struct FitnessData {
    uint64_t unknown1;
    uint32_t owner;
    uint32_t unknown2[4];
    Training strength;
    Training cardio;
    int32_t focus[2];
    uint32_t unknown3[7];
    Pairs *logs[3];
    Pairs *timers;
};

struct CharacterObject {
    uint32_t unknown1[3];
    uint32_t owner;
    uint32_t unknown2;
    uint32_t stats;
    uint32_t unknown3[14];
    FitnessData *data;
    uint64_t unknown4;
    uint32_t time;
    uint32_t unknown5[7];
    uint8_t isTired;
    uint8_t isHungry;
    uint8_t unknown6[14];
};

static_assert(offsetof(FitnessData, strength) == 8 + 0x14, "characters must match the game");
static_assert(offsetof(FitnessData, timers) == 8 + 0x68, "characters must match the game");
static_assert(offsetof(CharacterObject, data) == 0x50, "characters must match the game");
static_assert(offsetof(CharacterObject, isTired) == 0x80, "characters must match the game");

/* The part of the game's memory that has the characters somewhere. */
struct MemoryPart {
    const void *start;
    uint64_t unknown[6];
    uint64_t size;
};

constexpr int32_t logs = 3;

alignas(16) uint8_t gameMemory[0x20000];
const MemoryPart memoryPart = {.start = gameMemory, .unknown = {}, .size = sizeof gameMemory};

struct Someone {
    FitnessData data;
    Pairs lists[logs + 1]; /* the last one has the timers */
    Pairs::Memory memory[logs + 1];
};

Someone people[characterCount];

int32_t attributes[64]; /* of Lucia */
int32_t profileState;
float profile;
int32_t statsSet;
int32_t levelsChanged;

Someone &of(Character who) {
    return people[static_cast<int32_t>(who)];
}

FitnessData &lucia() {
    return of(Character::Lucia).data;
}

CharacterObject &objectOf(Character who) {
    constexpr size_t luciaPlace = 0x500;
    constexpr size_t jasonPlace = 0x1f000;
    return *reinterpret_cast<CharacterObject *>(&gameMemory[who == Character::Lucia ? luciaPlace : jasonPlace]);
}

void make(Character who, uint32_t owner, uint32_t stats) {
    constexpr uint32_t timers[] = {9, 8, 3, 0};
    Someone &someone = of(who);
    someone = {};
    someone.data.owner = owner;
    for (int32_t i = 0; i <= logs; i++) {
        someone.memory[i].capacity = Pairs::capacity;
        someone.lists[i].memory = &someone.memory[i];
    }
    for (int32_t i = 0; i < logs; i++) {
        someone.data.logs[i] = &someone.lists[i];
    }
    Pairs &timerList = someone.lists[logs];
    for (const uint32_t timer : timers) {
        timerList.memory->pairs[timerList.count++] = {.first = now + 5, .second = timer};
    }
    someone.data.timers = &timerList;

    CharacterObject &object = objectOf(who);
    object = {};
    object.owner = owner;
    object.stats = stats;
    object.data = &someone.data;
    object.time = now;
}

/* Of Lucia, or 0 when it is not running. */
uint32_t timer(uint32_t kind) {
    const Pairs &timers = *lucia().timers;
    for (uint32_t i = 0; i < timers.count; i++) {
        if (timers.memory->pairs[i].second == kind) {
            return timers.memory->pairs[i].first;
        }
    }
    return 0;
}

void putNatives() {
    test::put(
        menu::natives::characterAttribute, +[](NativeContext *context) {
            context->result[0].i = context->args[0].u == luciaAttributes ? attributes[context->args[1].i] : 0;
        });
    test::put(
        menu::natives::characterSetAttribute, +[](NativeContext *context) {
            if (context->args[0].u == luciaAttributes) {
                attributes[context->args[1].i] = static_cast<int32_t>(context->args[2].i);
            }
        });
    test::put(menu::natives::statSet, +[](NativeContext * /*context*/) { statsSet++; });
    test::put(menu::natives::profileTier, +[](NativeContext *context) { context->result[0].i = 4; });
    test::put(menu::natives::profileState, +[](NativeContext *context) { context->result[0].i = profileState; });
    test::put(
        menu::natives::profileSetState,
        +[](NativeContext *context) { profileState = static_cast<int32_t>(context->args[1].i); });
    test::put(menu::natives::profileSet, +[](NativeContext *context) { profile = context->args[1].f; });
    test::put(
        menu::natives::fitnessLevel, +[](NativeContext *context) {
            static const int32_t rules[] = {0, 0, pointsForLevel, hoursForLevel};
            const bool isLevel = context->args[2].i < SkillState::mostLevel;
            std::memcpy(context->args[3].p, &isLevel, sizeof isLevel);
            context->result[0].u = reinterpret_cast<uintptr_t>(rules);
        });
    test::put(menu::natives::fitnessLevelChanged, +[](NativeContext * /*context*/) { levelsChanged++; });
}

void openLucia() {
    test::start();
    std::ranges::fill(gameMemory, uint8_t{0});
    make(Character::Lucia, luciaOwner, luciaStats);
    make(Character::Jason, jasonOwner, jasonStats);
    std::ranges::fill(attributes, 0);
    profileState = 0;
    statsSet = 0;
    levelsChanged = 0;
    test::put(menu::addresses::fitnessMemory, &memoryPart);
    putNatives();
    test::openMenu();
    test::frames(60);
}

} // namespace

TEST(toppingUpStopsTheDecayAndLeavesLevelsAlone) {
    openLucia();
    lucia().strength.level = 2;
    CHECK_EQUAL(timer(0), now + 5); /* cardio about to run out, and the switch is off */
    CHECK_EQUAL(timer(1), 0U);
    CHECK(test::choose("No workout"));
    test::frames(60);
    CHECK_EQUAL(timer(1), now + (window * 10));
    CHECK_EQUAL(timer(0), now + (window * 10));
    CHECK_EQUAL(of(Character::Jason).data.timers->memory->pairs[3].first, now + (window * 10));
    CHECK_EQUAL(lucia().strength.level, 2);
    CHECK_EQUAL(levelsChanged, 0);
}
