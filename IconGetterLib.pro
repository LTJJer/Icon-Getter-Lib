# to-do:




# 项目配置
TARGET = "Icon Getter Lib"

TEMPLATE = lib



CONFIG += c++23



QT = core gui



# 源文件
HEADERS += \
    $$files(*.h) \
    $$files(*.hpp)

SOURCES += \
    $$files(*.c) \
    $$files(*.cpp)

FORMS += \
    $$files(*.ui)

RESOURCES += \
    $$files(*.qrc)

OTHER_FILES += \
    LICENSE \
    \ # README.md \
    # index.html



# 库信息
VERSION                  = 1.0.0
QMAKE_TARGET_COMPANY     = "LT_JJ"
QMAKE_TARGET_DESCRIPTION = $${TARGET}
QMAKE_TARGET_COPYRIGHT   = "Copyright (C) 2026 LT_JJ. Licensed under MIT."



# 环境配置
LIBS += -lole32 -luuid -lgdi32

DEFINES += \
    ICON_GETTER_LIB_LIBRARY \
    APP_VERSION=\\\"$${VERSION}\\\"

CONFIG(debug, debug|release) {
    BUILD_TYPE = "Debug"
} else {
    BUILD_TYPE = "Release"
}

DESTDIR = $${PWD}/bin/$${BUILD_TYPE}
