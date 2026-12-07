#pragma once
#include <QColor>
#include <QIcon>
#include <QString>

namespace agenda::theme {

inline const QColor kCanvas{"#F7F3EC"};
inline const QColor kSurface{"#FFFDF9"};
inline const QColor kSubtle{"#EFEAE0"};
inline const QColor kBorderLight{"#E6DFD3"};
inline const QColor kBorderStrong{"#D5CBB8"};
inline const QColor kTextPrimary{"#2E2A25"};
inline const QColor kTextSecondary{"#6B645B"};
inline const QColor kTextMuted{"#9A9185"};
inline const QColor kAccent{"#B86B35"};
inline const QColor kAccentHover{"#A05A29"};
inline const QColor kAccentSoft{"#F9EFE6"};
inline const QColor kAccentBorder{"#E8C9AE"};
inline const QColor kCompleted{"#3D6B52"};
inline const QColor kCompletedSoft{"#EBF3EE"};
inline const QColor kPending{"#8C6A4A"};
inline const QColor kPendingSoft{"#F6EFE6"};
inline const QColor kSkipped{"#7A7269"};
inline const QColor kSkippedSoft{"#EFECE6"};
inline const QColor kDanger{"#B44335"};
inline const QColor kDangerSoft{"#FBECE9"};

QIcon appIcon();
QString appStyleSheet();

} // namespace agenda::theme
