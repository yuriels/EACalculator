#ifndef EA_CAL_H
#define EA_CAL_H

// ============================================================================
//  EACalculator 5.1 —— 太阳高度角 / 方位角计算内核（纯标准 C++，不依赖 Qt）
//
//  坐标约定：
//    · 经度：东经为正、西经为负，范围 [-180, 180]；时间基准为北京时间（东八区，
//      标准经线 120°E）。
//    · 纬度：北纬为正、南纬为负，范围 (-90, 90)（极点方位角无定义，输入校验拒绝）。
//    · 高度角 alpha：地平线为 0°，天顶为 +90°，夜间为负值。
//    · 方位角 gamma：以正北为 0°，顺时针计量，取值 [0, 360)。
//
//  相对 5.0 的修正：
//    1. 输入统一校验，非法日期/时间/坐标不再进入计算（避免未初始化变量与 NaN）；
//    2. 移除“北京时间 12:00 即正午”的错误特判，统一使用时角公式；
//    3. 真太阳时可选计入均时差（Equation of Time），更符合天文定义；
//    4. 方位角改用无奇异点的 atan2 形式，天顶附近不再出现 0/0；
//    5. 日出/日落由真太阳时换算回北京时间，并对极昼/极夜与 acos 越界做处理；
//    6. 三角函数自变量全部做 [-1, 1] 截断，杜绝数值越界导致的 NaN。
// ============================================================================

#include <string>

namespace solarcalc {

constexpr double kPi = 3.14159265358979323846;
constexpr double kStandardMeridian = 120.0;   // 北京时间标准经线（东经 120°）
constexpr int kMinYear = 1900;
constexpr int kMaxYear = 2100;

struct Input {
    double longitude = 116.40;  // 经度（°，东正西负）
    double latitude = 39.90;    // 纬度（°，北正南负）
    int year = 2024;
    int month = 6;
    int day = 21;
    int hour = 12;
    int minute = 0;
    int second = 0;
    bool useEquationOfTime = true;  // 是否计入均时差修正
};

struct Result {
    bool valid = false;
    std::string error;          // 校验失败原因（UTF-8 中文）

    int dayOfYear = 0;          // 日期序数 n（1 ~ 365/366）
    bool leapYear = false;
    double declination = 0.0;   // 太阳赤纬角 δ（°）
    double equationOfTime = 0.0;// 均时差（min），未启用时为 0

    double trueSolarTime = 0.0; // 真太阳时（h，[0, 24)）
    double hourAngle = 0.0;     // 时角 ω（°，正午为 0，下午为正）
    double altitude = 0.0;      // 太阳高度角 α（°）
    double azimuth = 0.0;       // 太阳方位角 γ（°，正北 0°，顺时针）

    bool polarDay = false;      // 极昼
    bool polarNight = false;    // 极夜
    bool hasSunrise = false;
    bool hasSunset = false;
    double sunrise = 0.0;       // 日出时间（北京时间，h，[0, 24)）
    double sunset = 0.0;        // 日落时间（北京时间，h，[0, 24)）
    double dayLength = 0.0;     // 昼长（h）
};

// ---- 日期工具 --------------------------------------------------------------
bool isLeapYear(int year);
int daysInMonth(int year, int month);
int dayOfYear(int year, int month, int day);

// ---- 校验与计算 ------------------------------------------------------------
// 校验失败时返回 false，并在 error（非空时）写入中文原因。
bool validateInput(const Input& in, std::string* error = nullptr);

// 计算太阳位置；若输入非法，返回 valid == false 且 error 非空。
Result calculate(const Input& in);

// ---- 格式化辅助 ------------------------------------------------------------
// 将小时数（可带小数）四舍五入到分钟并格式化为 "HH:MM"。
std::string formatClock(double hours);

// 将方位角映射为八方位中文名：北 / 东北 / 东 / 东南 / 南 / 西南 / 西 / 西北。
const char* azimuthDirection(double azimuth);

} // namespace solarcalc

#endif // EA_CAL_H
