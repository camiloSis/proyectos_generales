#include "systems/MissionClock.h"

#include "raylib.h"

namespace {

constexpr long long kDay = 86400;
constexpr double kYearDays = 365.25;

const char* plural(long long count, const char* one, const char* many) {
    return TextFormat("%lli %s", count, count == 1 ? one : many);
}

}  // namespace

std::string MissionClock::describe(double seconds) {
    const long long total = static_cast<long long>(std::max(seconds, 0.0));
    const long long hours = total % kDay / 3600, minutes = total % 3600 / 60;
    if (total < 3600) return TextFormat("%lli min %02lli s", minutes, total % 60);
    if (total < kDay) return TextFormat("%lli h %02lli min", hours, minutes);
    const double days = static_cast<double>(total) / static_cast<double>(kDay);
    if (days < kYearDays) return std::string(plural(total / kDay, "día", "días")) + TextFormat(" %lli h", hours);
    const long long years = static_cast<long long>(days / kYearDays);
    const long long rest = static_cast<long long>(days - static_cast<double>(years) * kYearDays);
    return std::string(plural(years, "año", "años")) + " " + plural(rest, "día", "días");
}
