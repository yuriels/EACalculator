// EACalculator 5.1 计算内核回归测试（不依赖 Qt）
// 构建：g++ -std=c++17 -O2 -I core tests/test_core.cpp core/cal.cpp -o test_core.exe

#include "cal.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

using namespace solarcalc;

static int g_passed = 0;
static int g_failed = 0;

static void check(bool cond, const std::string& name) {
    if (cond) {
        ++g_passed;
        std::printf("  [PASS] %s\n", name.c_str());
    } else {
        ++g_failed;
        std::printf("  [FAIL] %s\n", name.c_str());
    }
}

static bool near(double a, double b, double eps) {
    return std::fabs(a - b) <= eps;
}

static Input makeInput(double lon, double lat, int y, int m, int d, int hh, int mm, bool eot) {
    Input in;
    in.longitude = lon;
    in.latitude = lat;
    in.year = y; in.month = m; in.day = d;
    in.hour = hh; in.minute = mm; in.second = 0;
    in.useEquationOfTime = eot;
    return in;
}

int main() {
    std::printf("== 1. 输入校验 ==\n");
    {
        std::string err;
        check(validateInput(makeInput(120, 30, 2024, 2, 29, 12, 0, true), &err), "闰年 2024-02-29 合法");
        check(!validateInput(makeInput(120, 30, 2023, 2, 29, 12, 0, true), &err) && !err.empty(), "平年 2023-02-29 被拒绝");
        check(!validateInput(makeInput(120, 30, 2024, 4, 31, 12, 0, true), &err), "4 月 31 日被拒绝");
        check(!validateInput(makeInput(181, 30, 2024, 6, 1, 12, 0, true), &err), "经度 181 被拒绝");
        check(validateInput(makeInput(-180, 30, 2024, 6, 1, 12, 0, true), &err), "经度 -180 合法");
        check(validateInput(makeInput(180, 30, 2024, 6, 1, 12, 0, true), &err), "经度 180 合法");
        check(!validateInput(makeInput(-180.01, 30, 2024, 6, 1, 12, 0, true), &err), "经度 -180.01 被拒绝");
        check(!validateInput(makeInput(0, 90, 2024, 6, 1, 12, 0, true), &err), "北极点（纬度 90）被拒绝");
        check(!validateInput(makeInput(0, -90, 2024, 6, 1, 12, 0, true), &err), "南极点（纬度 -90）被拒绝");
        check(!validateInput(makeInput(0, 30, 2024, 6, 1, 24, 0, true), &err), "小时 24 被拒绝");
        check(!validateInput(makeInput(0, 30, 2024, 6, 1, 12, 60, true), &err), "分钟 60 被拒绝");
        check(!validateInput(makeInput(std::numeric_limits<double>::quiet_NaN(), 30, 2024, 6, 1, 12, 0, true), &err), "NaN 经度被拒绝");
        check(!validateInput(makeInput(0, std::numeric_limits<double>::infinity(), 2024, 6, 1, 12, 0, true), &err), "无穷纬度被拒绝");

        // 非法输入直接计算必须返回 invalid，且不得出现未初始化结果
        Result r = calculate(makeInput(0, 30, 2024, 13, 40, 25, 75, true));
        check(!r.valid && !r.error.empty(), "非法输入 calculate() 返回 invalid 且带错误信息");
        check(r.dayOfYear == 0 && r.altitude == 0.0 && r.azimuth == 0.0, "非法输入不产生脏数据");
    }

    std::printf("== 2. 日期序数 ==\n");
    {
        check(dayOfYear(2024, 3, 1) == 61, "闰年 2024-03-01 -> n = 61");
        check(dayOfYear(2023, 3, 1) == 60, "平年 2023-03-01 -> n = 60");
        check(dayOfYear(2024, 12, 31) == 366, "闰年 2024-12-31 -> n = 366");
        check(dayOfYear(2023, 12, 31) == 365, "平年 2023-12-31 -> n = 365");
        check(isLeapYear(2000) && !isLeapYear(1900) && isLeapYear(2024) && !isLeapYear(2025), "闰年判定");
    }

    std::printf("== 3. 对称性与基准点（关闭均时差）==\n");
    {
        // 春分日教材模型 delta = 0；纬度 30°N，经度 120°E（正午即真太阳时 12:00）
        Result noon = calculate(makeInput(120, 30, 2024, 3, 21, 12, 0, false));
        check(noon.valid, "基准输入合法");
        check(near(noon.altitude, 60.0, 1e-9), "春分正午 30°N 高度角 = 60°");
        check(near(noon.azimuth, 180.0, 1e-9), "正午方位角 = 180°（正南）");
        check(near(noon.dayLength, 12.0, 1e-9), "春分昼长 = 12 h");
        check(formatClock(noon.sunrise) == "06:00" && formatClock(noon.sunset) == "18:00", "春分日出 06:00 / 日落 18:00");
        check(near(noon.hourAngle, 0.0, 1e-9), "正午时角 = 0°");
        check(near(noon.trueSolarTime, 12.0, 1e-9), "正午真太阳时 = 12:00");

        Result rise = calculate(makeInput(120, 30, 2024, 3, 21, 6, 0, false));
        check(near(rise.altitude, 0.0, 1e-9), "春分日出时刻高度角 = 0°");
        check(near(rise.azimuth, 90.0, 1e-9), "春分日出方位角 = 90°（正东）");

        Result set = calculate(makeInput(120, 30, 2024, 3, 21, 18, 0, false));
        check(near(set.azimuth, 270.0, 1e-9), "春分日落方位角 = 270°（正西）");

        // 上午/下午高度角对称、方位角关于正南对称
        Result am = calculate(makeInput(120, 30, 2024, 3, 21, 9, 0, false));
        Result pm = calculate(makeInput(120, 30, 2024, 3, 21, 15, 0, false));
        check(near(am.altitude, pm.altitude, 1e-9), "09:00 与 15:00 高度角对称");
        check(near(am.azimuth + pm.azimuth, 360.0, 1e-9), "09:00 与 15:00 方位角关于正南对称");
        check(am.azimuth > 90.0 && am.azimuth < 180.0, "上午太阳位于东南（90°~180°）");
        check(pm.azimuth > 180.0 && pm.azimuth < 270.0, "下午太阳位于西南（180°~270°）");

        // 夜间高度角为负，方位角仍在 [0, 360)
        Result night = calculate(makeInput(120, 30, 2024, 3, 21, 0, 0, false));
        check(night.altitude < -30.0 && night.azimuth >= 0.0 && night.azimuth < 360.0, "午夜高度角为负、方位角有效");
    }

    std::printf("== 4. 均时差修正 ==\n");
    {
        // 2024-03-21（闰年 n = 81）：B = 0°，EoT = -7.53 min
        Result r = calculate(makeInput(120, 30, 2024, 3, 21, 12, 0, true));
        check(r.valid && near(r.equationOfTime, -7.53, 1e-9), "2024-03-21 均时差 = -7.53 min");
        check(near(r.trueSolarTime, 12.0 - 7.53 / 60.0, 1e-9), "真太阳时 = 北京时间 + 均时差");
        check(r.altitude < 60.0 && r.altitude > 59.5, "计入均时差后正午高度角略小于 60°");
        check(formatClock(r.sunrise) == "06:08" && formatClock(r.sunset) == "18:08", "日出/日落按北京时间显示为 06:08 / 18:08");
        check(near(r.dayLength, 12.0, 1e-9), "昼长不受时差平移影响");

        Result off = calculate(makeInput(120, 30, 2024, 3, 21, 12, 0, false));
        check(off.equationOfTime == 0.0 && near(off.trueSolarTime, 12.0, 1e-12), "关闭均时差后时差为 0");

        // 均时差最大值约 ±16.5 min
        double maxAbs = 0.0;
        for (int d = 1; d <= 366; ++d) {
            Input in = makeInput(120, 30, 2024, 1, 1, 12, 0, true);
            // 逐月推进（2024 闰年）
            static const int mdays[12] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            int rem = d, m = 1;
            while (m <= 12 && rem > mdays[m - 1]) { rem -= mdays[m - 1]; ++m; }
            if (m > 12) break;
            in.month = m; in.day = rem;
            Result t = calculate(in);
            if (std::fabs(t.equationOfTime) > maxAbs) maxAbs = std::fabs(t.equationOfTime);
        }
        check(maxAbs > 16.0 && maxAbs < 16.6, "全年均时差绝对值峰值约为 16.5 min");
    }

    std::printf("== 5. 经度修正与北京时间 ==\n");
    {
        // 喀什（75.99°E）北京时间 12:00 并非正午：真太阳时约 09:04
        Result k = calculate(makeInput(75.99, 39.47, 2024, 3, 21, 12, 0, false));
        check(k.valid && near(k.trueSolarTime, 12.0 + (75.99 - 120.0) / 15.0, 1e-9), "喀什真太阳时 = 12:00 - 2.934 h");
        check(k.altitude > 30.0 && k.altitude < 38.0, "喀什北京时间 12:00 高度角约 33.7°（不再被误判为正午 50.5°）");
        check(k.azimuth > 130.0 && k.azimuth < 160.0, "喀什北京时间 12:00 太阳位于东南");

        Result noonK = calculate(makeInput(75.99, 39.47, 2024, 3, 21, 12, 56, false));
        // 12:56 北京时间 - 2.934 h ≈ 真太阳时 10:00
        check(near(noonK.trueSolarTime, 10.0, 1e-3), "喀什 12:56 北京时间 ≈ 真太阳时 10:00");
        // 喀什 12:00 的真太阳时约 09:04，与 120°E 基准站 09:04 的太阳位置一致
        Result baseline = calculate(makeInput(120, 39.47, 2024, 3, 21, 9, 4, false));
        check(near(baseline.altitude, k.altitude, 0.05) && near(baseline.azimuth, k.azimuth, 0.05), "喀什 12:00 与 120°E 基准站 09:04 结果一致（同一真太阳时）");
    }

    std::printf("== 6. 极昼 / 极夜 ==\n");
    {
        Result pd = calculate(makeInput(20, 80, 2024, 6, 22, 0, 0, true));
        check(pd.valid && pd.polarDay && !pd.polarNight, "北纬 80° 夏至为极昼");
        check(pd.dayLength == 24.0 && !pd.hasSunrise && !pd.hasSunset, "极昼昼长 24 h、无日出日落");
        check(pd.altitude > 13.0, "北纬 80° 夏至午夜太阳仍在地平线以上");

        Result pn = calculate(makeInput(20, 80, 2024, 12, 22, 12, 0, true));
        check(pn.valid && pn.polarNight && !pn.polarDay, "北纬 80° 冬至为极夜");
        check(pn.dayLength == 0.0 && !pn.hasSunrise && !pn.hasSunset, "极夜昼长 0 h、无日出日落");
        check(pn.altitude < -10.0, "北纬 80° 冬至正午太阳仍在地平线以下");

        Result mid = calculate(makeInput(20, 60, 2024, 6, 22, 12, 0, true));
        check(mid.valid && !mid.polarDay && !mid.polarNight && mid.hasSunrise, "北纬 60° 夏至为正常昼夜");
        check(near(mid.dayLength, 2.0 * std::acos(-std::tan(60 * kPi / 180) * std::tan(23.5 * kPi / 180)) * 180 / kPi / 15.0, 1e-9), "北纬 60° 夏至昼长公式一致");
        check(mid.dayLength > 18.0 && mid.dayLength < 19.0, "北纬 60° 夏至昼长约 18.5 h");

        Result south = calculate(makeInput(20, -80, 2024, 6, 22, 0, 0, true));
        check(south.valid && south.polarNight, "南纬 80° 夏至（北半球）为极夜");
    }

    std::printf("== 7. 典型城市参考值 ==\n");
    {
        // 北京 2024-06-21 12:00（北京时间，计入均时差）
        Result bj = calculate(makeInput(116.40, 39.90, 2024, 6, 21, 12, 0, true));
        check(bj.valid, "北京输入合法");
        check(near(bj.altitude, 73.19, 0.15), "北京夏至 12:00 高度角约 73.2°");
        check(near(bj.azimuth, 170.05, 0.25), "北京夏至 12:00 方位角约 170.1°（南偏东）");
        check(formatClock(bj.sunrise) == "04:51", "北京夏至日出 04:51（北京时间，几何日出）");
        check(formatClock(bj.sunset) == "19:41", "北京夏至日落 19:41（北京时间，几何日落）");
        check(near(bj.dayLength, 14.835, 0.01), "北京夏至昼长约 14.84 h");
        check(std::string(azimuthDirection(bj.azimuth)) == "南", "北京夏至 12:00 方位描述为“南”");
        check(std::string(azimuthDirection(130.44)) == "东南", "喀什 12:00 方位描述为“东南”");

        // 北纬 39.9° 夏至正午理论高度角 = 90 - 39.9 + 23.5 = 73.6°，真太阳时正午时刻应接近该值
        // 北京真太阳时正午对应北京时间 ≈ 12:14:40
        Result bjNoon = calculate(makeInput(116.40, 39.90, 2024, 6, 21, 12, 17, true));
        check(near(bjNoon.altitude, 73.6, 0.1), "北京真太阳时正午高度角约 73.6°");
    }

    std::printf("== 8. 数值鲁棒性遍历 ==\n");
    {
        bool allOk = true;
        const double lats[] = { -89.9, -66.5, -45.0, -23.44, -0.01, 0.0, 23.44, 45.0, 66.5, 89.9 };
        const double lons[] = { -180.0, -120.0, 0.0, 75.99, 120.0, 135.0, 180.0 };
        const int months[] = { 1, 3, 6, 9, 12 };
        for (double lat : lats) {
            for (double lon : lons) {
                for (int mi = 0; mi < 5; ++mi) {
                    for (int day : { 1, 15, 21, 22, 23, 28 }) {
                        for (int hh = 0; hh < 24; hh += 3) {
                            for (int eot = 0; eot < 2; ++eot) {
                                Input in = makeInput(lon, lat, 2024, months[mi], day, hh, 30, eot != 0);
                                if (months[mi] == 1 && day > 31) continue;
                                Result r = calculate(in);
                                if (!r.valid || !std::isfinite(r.altitude) || !std::isfinite(r.azimuth) ||
                                    r.altitude < -90.0 || r.altitude > 90.0 || r.azimuth < 0.0 || r.azimuth >= 360.0 ||
                                    !std::isfinite(r.dayLength) || r.dayLength < 0.0 || r.dayLength > 24.0001 ||
                                    !std::isfinite(r.trueSolarTime) || r.trueSolarTime < 0.0 || r.trueSolarTime >= 24.0) {
                                    allOk = false;
                                }
                                if (r.hasSunrise && !r.hasSunset) allOk = false;
                                if ((r.polarDay || r.polarNight) && (r.hasSunrise || r.hasSunset)) allOk = false;
                            }
                        }
                    }
                }
            }
        }
        check(allOk, "全纬度/经度/日期/时刻遍历：结果均有限且在合法值域内");
    }

    std::printf("== 9. 格式化辅助 ==\n");
    {
        check(formatClock(6.0) == "06:00", "formatClock(6.0) = 06:00");
        check(formatClock(6.999) == "07:00", "formatClock(6.999) 四舍五入为 07:00");
        check(formatClock(23.999) == "00:00", "formatClock(23.999) 跨日归零");
        check(formatClock(-0.5) == "23:30", "formatClock(-0.5) 负值取模为 23:30");
        check(formatClock(12.5) == "12:30", "formatClock(12.5) = 12:30");
        check(std::string(azimuthDirection(0)) == "北", "方位 0° = 北");
        check(std::string(azimuthDirection(22.4)) == "北", "方位 22.4° = 北");
        check(std::string(azimuthDirection(22.5)) == "东北", "方位 22.5° = 东北");
        check(std::string(azimuthDirection(90)) == "东", "方位 90° = 东");
        check(std::string(azimuthDirection(135)) == "东南", "方位 135° = 东南");
        check(std::string(azimuthDirection(180)) == "南", "方位 180° = 南");
        check(std::string(azimuthDirection(225)) == "西南", "方位 225° = 西南");
        check(std::string(azimuthDirection(270)) == "西", "方位 270° = 西");
        check(std::string(azimuthDirection(315)) == "西北", "方位 315° = 西北");
        check(std::string(azimuthDirection(359.9)) == "北", "方位 359.9° = 北");
    }

    std::printf("\n结果：通过 %d 项，失败 %d 项\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
