#ifndef EA_THEME_H
#define EA_THEME_H

#include <QColor>

// EACalculator 5.1 视觉规范：冷纸底色 · 墨蓝文字 · 紫青主色 · 氦黄日光强调色 · 细线直角
namespace Theme {

inline QColor paper()       { return QColor(0xF1, 0xF4, 0xF8); } // 冷纸
inline QColor surface()     { return QColor(0xFF, 0xFF, 0xFF); }
inline QColor ink()         { return QColor(0x15, 0x23, 0x3A); } // 墨蓝
inline QColor inkSoft()     { return QColor(0x51, 0x61, 0x7A); }
inline QColor inkFaint()    { return QColor(0x8B, 0x99, 0xAC); }
inline QColor line()        { return QColor(0xDC, 0xE2, 0xEA); }
inline QColor lineStrong()  { return QColor(0xC3, 0xCE, 0xDA); }
inline QColor accent()      { return QColor(0x1E, 0x62, 0x74); } // 紫青（深）
inline QColor accentSoft()  { return QColor(0xE4, 0xEF, 0xF2); }
inline QColor sun()         { return QColor(0xD9, 0x9A, 0x1E); } // 氦黄（深，用于线条）
inline QColor sunBright()   { return QColor(0xF2, 0xC2, 0x30); } // 氦黄
inline QColor sunSoft()     { return QColor(0xFB, 0xF1, 0xD6); }
inline QColor danger()      { return QColor(0xC2, 0x48, 0x3E); }
inline QColor success()     { return QColor(0x2F, 0x7D, 0x63); }

} // namespace Theme

#endif // EA_THEME_H
