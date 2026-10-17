#pragma once

#if defined(ICON_GETTER_LIB_LIBRARY)
#define ICON_GETTER_LIB_EXPORT Q_DECL_EXPORT
#else
#define ICON_GETTER_LIB_EXPORT Q_DECL_IMPORT
#endif



#include <QPixmap>


namespace IconGetterLib
{
QPixmap ICON_GETTER_LIB_EXPORT getIcon(QString path, bool shouldAnalyseLink = true, bool shouldAnalyseSteamUrl = true, int svgSize = 256);
}