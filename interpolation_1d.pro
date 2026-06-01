QT += widgets

TEMPLATE = app

TARGET = a.out

CONFIG += console

CONFIG(debug, debug|release) {
  QMAKE_CXXFLAGS += -O0
}

CONFIG(release, debug|release) {
  QMAKE_CXXFLAGS += -O3
}

QMAKE_CXXFLAGS += -mfpmath=sse -fstack-protector-all -g -W -Wall -Wextra -Wunused -Wcast-align -Werror -pedantic -pedantic-errors -Wfloat-equal -Wpointer-arith -Wformat-security -Wmissing-format-attribute -Wformat=1 -Wwrite-strings -Wcast-align -Wno-long-long -Woverloaded-virtual -Wnon-virtual-dtor -Wcast-qual -Wno-suggest-attribute=format -std=c++17

MOC_DIR     = build/moc
OBJECTS_DIR = build/obj
UI_DIR      = build/ui


COMMON_H = src/common/common.h \
           src/common/enum_iterator.h \
           src/common/geometry.h \
           src/common/m_time.h \
           src/common/tools.h
COMMON_S = src/common/geometry.cpp \
           src/common/m_time.cpp \

KERNEL_H = src/kernel/approximation.h \
           src/kernel/function_selector.h \
           src/kernel/functions.h
KERNEL_S = src/kernel/approximation.cpp \
           src/kernel/function_selector.cpp \
           src/kernel/functions.cpp

GUI_H = src/gui/info_widget.h \
        src/gui/main_window.h \
        src/gui/plot_widget.h \
        src/gui/ui_settings.h
GUI_S = src/gui/info_widget.cpp \
        src/gui/main_window.cpp \
        src/gui/plot_widget.cpp \
        src/gui/ui_settings.cpp

HEADERS += $$COMMON_H $$GUI_H $$KERNEL_H \
           src/controller.h \
           src/states.h \
           src/logging.h

SOURCES += $$COMMON_S $$GUI_S $$KERNEL_S \
           src/controller.cpp \
           src/logging.cpp \
           src/main.cpp

message($$CONFIG)
message($$QMAKE_CXXFLAGS)
