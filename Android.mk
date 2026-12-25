LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE     := bmxpipe
LOCAL_SRC_FILES  := main.cpp mod/logger.cpp
LOCAL_C_INCLUDES := $(LOCAL_PATH)
LOCAL_CPPFLAGS   := -O2 -std=c++17
LOCAL_LDLIBS     := -llog
include $(BUILD_SHARED_LIBRARY)
