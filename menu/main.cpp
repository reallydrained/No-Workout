#include "workout/fitness.hpp"

using namespace ol;

namespace {

bool noWorkout;

/* Only tops up the time left to train, so the game never takes strength or cardio away.
 * Levels and progress are never written, and training still counts. */
void frame() {
    constexpr uint32_t refreshFrames = 30;
    config.search = false; /* one row needs no search */
    if (!noWorkout) {
        return;
    }
    Fitness::search();
    if (frameNumber() % refreshFrames != 0) {
        return;
    }
    for (const Character who : allCharacters) {
        if (const Fitness fitness = Fitness::of(who)) {
            fitness.setWindow(Skill::Strength, 100);
            fitness.setWindow(Skill::Cardio, 100);
        }
    }
}

constexpr Setting settings[] = {{"no_workout", noWorkout, false}};
const Feature workoutFeature = {.settings = settings, .frame = frame};

constexpr Item items[] = {
    Toggle("No workout", noWorkout)
        .icon(icons::weights)
        .needs(needs<fitnessNeeds>)
        .about("Jason and Lucia never lose strength or cardio."),
};

constexpr Page mainPage = {.title = "www.flinch.faith", .items = items};

const Feature *const features[] = {&workoutFeature};

} // namespace

const MenuDefinition ol::menuDefinition = {.firstPage = mainPage, .features = features};
