package com.example.nativeguard;

public class NativeGuard {

    static {
        System.loadLibrary("native-guard");
    }

    public native boolean checkRuntimeIntegrity();
    public native String greetFromNative();
    public native long computePower(int base, int exp);
}