extern "C" JNIEXPORT jstring JNICALL
Java_com_bernzy_LoginActivity_getObfuscatedString(JNIEnv *env, jclass clazz, jint id) {
    switch(id) {
        case 0: return env->NewStringUTF(OBFUSCATE("Bernzy"));
        case 1: return env->NewStringUTF(OBFUSCATE(" Modz"));
        case 3: return env->NewStringUTF(OBFUSCATE("LOGIN"));
        case 4: return env->NewStringUTF(OBFUSCATE("@bernzy01"));
        case 10: return env->NewStringUTF(OBFUSCATE("Select Root Method"));
        case 11: return env->NewStringUTF(OBFUSCATE("Root Selected : "));
        case 12: return env->NewStringUTF(OBFUSCATE("Select"));
        case 15: return env->NewStringUTF(OBFUSCATE("Autenticando..."));
        case 19: return env->NewStringUTF(OBFUSCATE("Kernel Driver"));
        default: return env->NewStringUTF("");
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_com_bernzy_LoginActivity_getObfuscatedColor(JNIEnv *env, jclass clazz, jint id) {
    switch(id) {
        case 50: return (jint)0xFF0A0A0C;
        case 51: return (jint)0xFF0F0F12;
        case 52: return (jint)0xFF1C1C24;
        case 53: return (jint)0xFF0051FF;
        case 54: return (jint)0xFFFFFFFF;
        case 55: return (jint)0xFF62626E;
        case 56: return (jint)0xFF2A1414;
        case 57: return (jint)0xFF142A19;
        case 58: return (jint)0xFFE53935;
        case 59: return (jint)0xFF43A047;
        case 60: return (jint)0xFFFFCDD2;
        case 61: return (jint)0xFFC8E6C9;
        default: return (jint)0xFFFFFFFF;
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_bernzy_Floater_getObfuscatedString(JNIEnv *env, jclass clazz, jint id) {
    switch(id) {
        case 100: return env->NewStringUTF(OBFUSCATE("Bernzy Modz"));
        case 101: return env->NewStringUTF(OBFUSCATE("CLOSE"));
        case 102: return env->NewStringUTF(OBFUSCATE("Authentification"));
        case 103: return env->NewStringUTF(OBFUSCATE("Login Succesful!"));
        case 120: return env->NewStringUTF(OBFUSCATE("White"));
        case 121: return env->NewStringUTF(OBFUSCATE("Green"));
        case 122: return env->NewStringUTF(OBFUSCATE("Blue"));
        case 123: return env->NewStringUTF(OBFUSCATE("Red"));
        case 124: return env->NewStringUTF(OBFUSCATE("Black"));
        case 125: return env->NewStringUTF(OBFUSCATE("Yellow"));
        case 126: return env->NewStringUTF(OBFUSCATE("Cyan"));
        case 127: return env->NewStringUTF(OBFUSCATE("Magenta"));
        case 128: return env->NewStringUTF(OBFUSCATE("Azure"));
        case 129: return env->NewStringUTF(OBFUSCATE("Purple"));
        case 130: return env->NewStringUTF(OBFUSCATE("#ffffff"));
        case 131: return env->NewStringUTF(OBFUSCATE("#00FF00"));
        case 132: return env->NewStringUTF(OBFUSCATE("#0000FF"));
        case 133: return env->NewStringUTF(OBFUSCATE("#FF0000"));
        case 134: return env->NewStringUTF(OBFUSCATE("#000000"));
        case 135: return env->NewStringUTF(OBFUSCATE("#FFFF00"));
        case 136: return env->NewStringUTF(OBFUSCATE("#00FFFF"));
        case 137: return env->NewStringUTF(OBFUSCATE("#FF00FF"));
        case 138: return env->NewStringUTF(OBFUSCATE("#0050FF"));
        case 139: return env->NewStringUTF(OBFUSCATE("#A020F0"));
        case 140: return env->NewStringUTF(OBFUSCATE("Stroke"));
        case 141: return env->NewStringUTF(OBFUSCATE("Filled"));
        case 142: return env->NewStringUTF(OBFUSCATE("Corner"));
        case 150: return env->NewStringUTF(OBFUSCATE("Top"));
        case 151: return env->NewStringUTF(OBFUSCATE("Center"));
        case 152: return env->NewStringUTF(OBFUSCATE("Bottom"));
        default: return env->NewStringUTF("");
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_com_bernzy_Floater_getObfuscatedColor(JNIEnv *env, jclass clazz, jint id) {
    switch(id) {
        case 200: return (jint)0xFFE53935;
        case 201: return (jint)0xFF101116;
        case 202: return (jint)0x20FFFFFF;
        case 203: return (jint)0xFF80828C;
        case 204: return (jint)0xFF252630;
        case 205: return (jint)0xFF22232B;
        case 206: return (jint)0xFF90929C;
        case 207: return (jint)0xFF282A33;
        case 208: return (jint)0xFF2B2D36;
        case 209: return (jint)0xFFF0F0F3;
        case 210: return (jint)0xFFB71C1C;
        case 211: return (jint)0xFFFF5252;
        case 212: return (jint)0xFF00D783;
        case 213: return (jint)0xFFFF5B6E;
        case 214: return (jint)0xFFF2F2F5;
        case 215: return (jint)0xFF000000;
        case 216: return (jint)0x00000000;
        case 217: return (jint)0xFF17181F;
        case 218: return (jint)0xFF272831;
        case 219: return (jint)0xFF15161C;
        default: return (jint)0xFFFFFFFF;
    }
}
