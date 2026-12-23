#include <jni.h>
#include <android/log.h>

#define LOG_TAG "ModMenu"

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "libmodmenu.so carregada com sucesso!");
    return JNI_VERSION_1_6;
}
