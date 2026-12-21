#include "World.hpp"
#include <iomanip>
#include <iostream>

// Run the simulation from the command line and print the resulting need readings.
int main() {
    World world;
    // Choose sleep at night and idle during daylight for each update attempt.
    for (int i = 0; i < 100; ++i) {
        world.selectActivity(DayCycle::isNight(world.snapshot().minuteOfDay) ? Activity::Sleep
                                                                             : Activity::Idle);
        world.tick();
    }
    const auto state = world.snapshot();
    std::cout << state.ticks << " ticks; " << state.ticks * DayCycle::minutesPerTick
              << " simulated minutes\n"
              << std::fixed << std::setprecision(2);
    for (const auto& need : state.needs)
        std::cout << need.name << ": " << need.value << '\n';
}
