#include <jni.h>
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <android/log.h>
#include <sys/ptrace.h>
#include <unistd.h>

#define LOG_TAG "RUNTIME_GUARD"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static bool isProcessTraced() {
    long ret = ptrace(PTRACE_TRACEME, 0, nullptr, nullptr);
    if (ret == -1) {
        LOGE("[C1] Processus sous surveillance detecte (ptrace refuse)");
        return true;
    }
    LOGI("[C1] Aucune trace active detectee");
    return false;
}

static bool hasSuspiciousMapping() {
    FILE* fp = fopen("/proc/self/maps", "r");
    if (!fp) {
        LOGW("[C2] Lecture de /proc/self/maps impossible");
        return false;
    }

    const char* signatures[] = {
            "frida", "libfrida", "gdbserver", "dbgserver",
            "xposed", "libgdb", "magisk", "substrate", "cydia"
    };
    const int sigCount = 9;

    char buf[512];
    while (fgets(buf, sizeof(buf), fp)) {
        for (int i = 0; i < sigCount; i++) {
            if (strstr(buf, signatures[i])) {
                LOGE("[C2] Signature suspecte : %s -> %s", signatures[i], buf);
                fclose(fp);
                return true;
            }
        }
    }

    fclose(fp);
    LOGI("[C2] Aucune signature suspecte dans /proc/self/maps");
    return false;
}

extern "C"
JNIEXPORT jboolean JNICALL
Java_com_example_nativeguard_NativeGuard_checkRuntimeIntegrity(
        JNIEnv* env,
        jobject /* this */) {

    bool traced  = isProcessTraced();
    bool suspect = hasSuspiciousMapping();

    if (traced || suspect) {
        LOGE("[GUARD] Environnement compromis (traced=%d maps=%d)", traced, suspect);
        return JNI_TRUE;
    }

    LOGI("[GUARD] Environnement sain");
    return JNI_FALSE;
}

extern "C"
JNIEXPORT jstring JNICALL
Java_com_example_nativeguard_NativeGuard_greetFromNative(
        JNIEnv* env,
        jobject /* this */) {
    return env->NewStringUTF("Bonjour depuis le code C++ natif !");
}

extern "C"
JNIEXPORT jlong JNICALL
Java_com_example_nativeguard_NativeGuard_computePower(
        JNIEnv* env,
        jobject /* this */,
        jint base,
        jint exp) {

    if (exp < 0) return -1L;
    long long result = 1;
    for (int i = 0; i < exp; i++) {
        result *= base;
    }
    return static_cast<jlong>(result);
}