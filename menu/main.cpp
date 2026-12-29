#include "workout/fitness.hpp"

using namespace ol;

namespace {

bool noWorkout;


void tease() {
    static bool wasOpen;
    static bool wasOn;
    static bool pending;
    static uint32_t framesLeft;
    const bool open = isMenuOpen();
    if (open && noWorkout && !wasOn) {
        pending = true; /* switched on just now */
    }
    wasOn = noWorkout;
    if (wasOpen && !open && pending) {
        pending = false;
        framesLeft = noWorkout ? 15 : 0;
    }
    wasOpen = open;
    if (framesLeft > 0) {
        framesLeft--;
        constexpr TextBox box = {.y = 880.0F, .width = 3840.0F, .height = 500.0F, .align = Align::Center};
        const TextSpan spans[] = {{.text = "FATTY ;P", .size = 300, .color = 0x00FF00}};
        showOverlayText(box, spans);
    }
}


/* Only tops up the time left to train, so the game never takes strength or cardio away.
 * Levels and progress are never written, and training still counts. */
void frame() {
	    tease();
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
    Toggle("No Workout", noWorkout)
        .icon(icons::weights)
        .needs(needs<fitnessNeeds>)
        .about("Jason and Lucia never lose strength or cardio."),
};

constexpr Page mainPage = {.title = "www.flinch.faith", .items = items};

const Feature *const features[] = {&workoutFeature};

} // namespace

const MenuDefinition ol::menuDefinition = {.firstPage = mainPage, .features = features};
