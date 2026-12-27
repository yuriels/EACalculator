#include "cal.h"

#include <cmath>
#include <cstdio>

namespace solarcalc {

namespace {

inline double deg2rad(double d) { return d * kPi / 180.0; }
inline double rad2deg(double r) { return r * 180.0 / kPi; }

inline double clampValue(double v, double lo, double hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// 将小时数归一化到 [0, 24)
inline double wrapHours(double h) {
    double r = std::fmod(h, 24.0);
    if (r < 0.0) r += 24.0;
    return r;
}

// 将角度归一化到 [0, 360)
inline double normalizeDegrees(double deg) {
    double r = std::fmod(deg, 360.0);
    if (r < 0.0) r += 360.0;
    // 防止 -1e-15 之类的结果变成 360
    if (r >= 360.0) r = 0.0;
    return r;
}

inline bool isFiniteNumber(double v) { return std::isfinite(v) != 0; }

} // namespace

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) {
    static const int kDays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12) return 0;
    if (month == 2 && isLeapYear(year)) return 29;
    return kDays[month - 1];
}

int dayOfYear(int year, int month, int day) {
    if (month < 1 || month > 12) return 0;
    static const int kPrefixCommon[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    static const int kPrefixLeap[12]   = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };
    const int* prefix = isLeapYear(year) ? kPrefixLeap : kPrefixCommon;
    return prefix[month - 1] + day;
}

bool validateInput(const Input& in, std::string* error) {
    auto fail = [error](const char* msg) {
        if (error) *error = msg;
        return false;
    };

    if (!isFiniteNumber(in.longitude) || !isFiniteNumber(in.latitude))
        return fail("经纬度必须为有效数字");
    if (in.longitude < -180.0 || in.longitude > 180.0)
        return fail("经度需在 -180° 至 180° 之间（含端点，东经为正，西经为负）");
    if (in.latitude <= -90.0 || in.latitude >= 90.0)
        return fail("纬度需在 -90° 至 90° 之间，且不能位于极点（极点方位角无定义）");
    if (in.year < kMinYear || in.year > kMaxYear)
        return fail("年份需在 1900 至 2100 之间");
    if (in.month < 1 || in.month > 12)
        return fail("月份需在 1 至 12 之间");
    const int dim = daysInMonth(in.year, in.month);
    if (in.day < 1 || in.day > dim)
        return fail("日期无效：该月没有这一天");
    if (in.hour < 0 || in.hour > 23)
        return fail("小时需在 0 至 23 之间");
    if (in.minute < 0 || in.minute > 59)
        return fail("分钟需在 0 至 59 之间");
    if (in.second < 0 || in.second > 59)
        return fail("秒需在 0 至 59 之间");

    if (error) error->clear();
    return true;
}

Result calculate(const Input& in) {
    Result out;
    if (!validateInput(in, &out.error)) {
        out.valid = false;
        return out;
    }

    // 1. 日期序数 n 与太阳赤纬角 δ（Cooper 公式，保留教材中的特殊日期修正）
    const int n = dayOfYear(in.year, in.month, in.day);
    double declination = 23.45 * std::sin(deg2rad(360.0 * (284 + n) / 365.0));
    if ((in.month == 3 && in.day == 21) || (in.month == 9 && in.day == 23))
        declination = 0.0;
    else if (in.month == 6 && in.day == 22)
        declination = 23.5;
    else if (in.month == 12 && in.day == 22)
        declination = -23.5;

    // 2. 均时差（min）：B = 360°(n - 81) / 364
    double equationOfTime = 0.0;
    if (in.useEquationOfTime) {
        const double B = deg2rad(360.0 * (n - 81) / 364.0);
        equationOfTime = 9.87 * std::sin(2.0 * B) - 7.53 * std::cos(B) - 1.5 * std::sin(B);
    }

    // 3. 时差修正（h）与真太阳时
    //    真太阳时 = 北京时间 + (当地经度 - 120°) / 15 + 均时差 / 60
    const double correctionHours =
        (in.longitude - kStandardMeridian) / 15.0 + equationOfTime / 60.0;
    const double clockHours = in.hour + in.minute / 60.0 + in.second / 3600.0;
    const double trueSolarRaw = clockHours + correctionHours;

    // 4. 时角 ω（°）
    const double omega = 15.0 * (trueSolarRaw - 12.0);

    // 5. 太阳高度角 α（°）
    const double phi = deg2rad(in.latitude);
    const double delta = deg2rad(declination);
    const double omegaRad = deg2rad(omega);
    const double sinAlpha = clampValue(
        std::sin(phi) * std::sin(delta) +
        std::cos(phi) * std::cos(delta) * std::cos(omegaRad),
        -1.0, 1.0);
    const double alpha = std::asin(sinAlpha);

    // 6. 太阳方位角 γ（°）：正北 0°，顺时针。
    //    分子分母同乘 cos(α)cos(φ) 后，避免 cos(α) = 0 时的 0/0 奇异点。
    const double y = -std::cos(delta) * std::sin(omegaRad) * std::cos(phi);
    const double x = std::sin(delta) * std::cos(phi) -
                     std::cos(delta) * std::sin(phi) * std::cos(omegaRad);
    double gamma = normalizeDegrees(rad2deg(std::atan2(y, x)));

    // 7. 日出、日落时角与北京时间
    double sunrise = 0.0, sunset = 0.0, dayLength = 0.0;
    bool polarDay = false, polarNight = false, hasSunrise = false, hasSunset = false;

    const double cosOmegaS = -std::tan(phi) * std::tan(delta);
    if (cosOmegaS <= -1.0) {
        // 太阳全天在地平线以上
        polarDay = true;
        dayLength = 24.0;
    } else if (cosOmegaS >= 1.0) {
        // 太阳全天在地平线以下
        polarNight = true;
        dayLength = 0.0;
    } else {
        const double omegaS = rad2deg(std::acos(cosOmegaS)); // 日出/日落时角（°）
        dayLength = 2.0 * omegaS / 15.0;
        const double sunriseTrue = 12.0 - omegaS / 15.0;     // 真太阳时（h）
        const double sunsetTrue = 12.0 + omegaS / 15.0;
        sunrise = wrapHours(sunriseTrue - correctionHours);  // 换算为北京时间
        sunset = wrapHours(sunsetTrue - correctionHours);
        hasSunrise = true;
        hasSunset = true;
    }

    out.valid = true;
    out.error.clear();
    out.dayOfYear = n;
    out.leapYear = isLeapYear(in.year);
    out.declination = declination;
    out.equationOfTime = equationOfTime;
    out.trueSolarTime = wrapHours(trueSolarRaw);
    out.hourAngle = omega;
    out.altitude = rad2deg(alpha);
    out.azimuth = gamma;
    out.polarDay = polarDay;
    out.polarNight = polarNight;
    out.hasSunrise = hasSunrise;
    out.hasSunset = hasSunset;
    out.sunrise = sunrise;
    out.sunset = sunset;
    out.dayLength = dayLength;
    return out;
}

std::string formatClock(double hours) {
    if (!isFiniteNumber(hours)) return "--:--";
    long total = std::lround(hours * 60.0);
    total %= 1440;
    if (total < 0) total += 1440;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02ld:%02ld", total / 60, total % 60);
    return std::string(buf);
}

const char* azimuthDirection(double azimuth) {
    if (!isFiniteNumber(azimuth)) return "—";
    const double az = normalizeDegrees(azimuth);
    static const char* kNames[8] = { "北", "东北", "东", "东南", "南", "西南", "西", "西北" };
    // 以正北为 0°，每 45° 一个方位；+22.5° 偏移后取整
    const int idx = static_cast<int>(std::floor((az + 22.5) / 45.0)) % 8;
    return kNames[idx];
}

} // namespace solarcalc
