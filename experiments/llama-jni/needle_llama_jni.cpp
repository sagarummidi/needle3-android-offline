#include <jni.h>
#include <llama.h>

extern "C" JNIEXPORT jstring JNICALL
Java_com_cactus_needle_inference_NativeRuntime_nativeBuildInfo(
        JNIEnv * env, jclass) {
    const char * info = llama_print_system_info();
    return env->NewStringUTF(info != nullptr ? info : "llama.cpp system info unavailable");
}
