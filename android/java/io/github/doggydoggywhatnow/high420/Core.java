package io.github.doggydoggywhatnow.high420;

/** Native methods implemented in android/jni/bridge.c. */
final class Core {
    static native void init(byte[] dir);
    static native byte[] snapshot();
    static native void create(int kind, int bowl, int substance, int goal, byte[] title, byte[] people);
    static native void count(byte[] id, int person, int delta);
    static native void addPeople(byte[] id, byte[] names);
    static native void removePerson(byte[] id, int person);
    static native void stopwatch(byte[] id, boolean reset);
    static native void delete(byte[] id);
    static native void deleteAll();
    static native void settings(int theme, boolean confirmDelete, boolean newestFirst);
}
