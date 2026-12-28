package com.hackerworld.mods;

import java.lang.reflect.Field;
import java.lang.reflect.Method;

/** Reads the state of the MAZ key system (it lives in its own dex, loaded by the native part). */
final class MazGate {
    private static Field instF, verF;
    private static Method leftM;
    private MazGate() {}

    /** -1 = key system not present (never lock the menu out), 0 = no accepted key, >0 = key accepted. */
    static long millisLeft(ClassLoader nativeLoader) {
        try {
            if (instF == null || verF == null) {
                Class<?> boot = null;
                if (nativeLoader != null) {
                    try { boot = nativeLoader.loadClass("com.maz.keyauth.MazBoot"); } catch (Throwable ignored) {}
                }
                if (boot == null) {
                    try { boot = Class.forName("com.maz.keyauth.MazBoot"); } catch (Throwable ignored) {}
                }
                if (boot == null) return -1;
                Field i = boot.getDeclaredField("instance");
                i.setAccessible(true);
                Field v = boot.getDeclaredField("verified");
                v.setAccessible(true);
                instF = i;
                verF = v;
            }
            Object inst = instF.get(null);
            if (inst == null) return 0;
            Object info = verF.get(inst);
            if (info == null) return 0;
            if (leftM == null) leftM = info.getClass().getMethod("millisLeft");
            Object left = leftM.invoke(info);
            long ms = (left instanceof Long) ? (Long) left : 0L;
            return ms > 0 ? ms : 0;
        } catch (Throwable t) {
            return -1;
        }
    }
}
