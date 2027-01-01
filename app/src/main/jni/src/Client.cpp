#include <jni.h>
#include <pthread.h>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "Client.h"
#include "Includes/obfuscate.h"
#include "Unity/ESP.h"
#include "Unity/Vector2.hpp"
#include "Widgets/ImportWidgets.h"
#include "Namegun.h"

std::string g_selectedVersion = "v1.135.1";
bool g_useKernelDriver = false;

struct {
    bool connectClient = false;
    std::string server_msg = "";
} Connection;

std::atomic<int> uisid2iuwaw(8261);
int kbjisui8821 = 0;

struct EspCfg {
    bool active = false;
    bool box = false;
    bool line = false;
    bool name = false;
    bool health = false;
    bool distance = false;
    bool skeleton = false;
    bool count = false;
    bool watermark = true;
    bool teamCheck = false;
    int colorIdx = 6;      // cyan
    int boxType = 2;       // 2 corner
    int lineType = 1;      // center
    int textSize = 15;
    int boxThick = 2;
    int lineThick = 2;
    int maxDist = 300;
} g_cfg;

static Color PaletteColor(int idx, int alpha = 255) {
    switch (idx) {
        case 0: return Color(255, 255, 255, alpha);
        case 1: return Color(0, 255, 120, alpha);
        case 2: return Color(0, 100, 255, alpha);
        case 3: return Color(255, 40, 60, alpha);
        case 4: return Color(0, 0, 0, alpha);
        case 5: return Color(255, 230, 0, alpha);
        case 6: return Color(0, 255, 255, alpha);
        case 7: return Color(255, 0, 255, alpha);
        case 8: return Color(0, 80, 255, alpha);
        case 9: return Color(160, 32, 240, alpha);
        default: return Color(0, 255, 120, alpha);
    }
}

static bool ValidPoint(const Vector3& p) {
    return std::isfinite(p.X) && std::isfinite(p.Y) && p.Z > 0.0f &&
           p.X >= -100.0f && p.X <= 100000.0f && p.Y >= -100.0f && p.Y <= 100000.0f;
}

void DrawESP(ESP esp) {
    const int screenWidth = esp.getWidth();
    const int screenHeight = esp.getHeight();
    if (!isConnected() || screenWidth <= 0 || screenHeight <= 0) return;

    if (g_cfg.watermark) {
        esp.DrawCenteredText(Color(255, 255, 255, 220), "AERO ESP  ·  FF 1.135.1",
                             Vector2(screenWidth / 2.0f, 40.0f), 16.0f);
    }

    if (kbjisui8821 != 9251) return;
    if (!g_cfg.active) return;

    Response response = getData(screenWidth, screenHeight);
    if (!response.Success) return;

    const float textSize = (float)g_cfg.textSize;
    const float boxThick = (float)g_cfg.boxThick;
    const float lineThick = (float)g_cfg.lineThick;
    Color baseColor = PaletteColor(g_cfg.colorIdx);

    if (g_cfg.count) {
        char info[80];
        std::snprintf(info, sizeof(info), "JOGADORES %d  ·  FRENTE %d  ·  TRAS %d",
                      response.PlayerCount, response.EnemiesInFront, response.EnemiesBehind);
        esp.DrawText(Color(255, 255, 255, 230), info, Vector2(28.0f, 70.0f), 14.0f);
    }

    for (int i = 0; i < response.PlayerCount && i < maxplayerCount; i++) {
        const PlayerData& p = response.Players[i];
        if (p.Distancia < 0.1f || p.Distancia > (float)g_cfg.maxDist) continue;
        if (!ValidPoint(p.Head) || !ValidPoint(p.Toe)) continue;

        const float top = std::min(p.Head.Y, p.Toe.Y);
        const float bottom = std::max(p.Head.Y, p.Toe.Y);
        const float rawHeight = bottom - top;
        if (!std::isfinite(rawHeight) || rawHeight < 8.0f) continue;

        const float topPad = std::min(6.0f, rawHeight * 0.06f);
        const float botPad = std::min(3.0f, rawHeight * 0.03f);
        const float boxHeight = rawHeight + topPad + botPad;
        const float width = std::max(8.0f, rawHeight * 0.72f);
        const float boxY = top - topPad;
        const float boxX = p.Head.X - width * 0.5f;
        const float cx = boxX + width * 0.5f;

        if (boxX + width < -100.0f || boxX > screenWidth + 100.0f ||
            boxY + boxHeight < -100.0f || boxY > screenHeight + 100.0f) continue;

        Color color = baseColor;

        if (g_cfg.line) {
            float endY;
            float startY;
            if (g_cfg.lineType == 1) {
                startY = screenHeight * 0.5f;
                endY = boxY + boxHeight * 0.5f;
            } else if (g_cfg.lineType == 2) {
                startY = screenHeight;
                endY = boxY + boxHeight + (g_cfg.distance ? textSize + 4.0f : 0.0f);
            } else {
                startY = 0.0f;
                endY = boxY - (g_cfg.name ? textSize : 0.0f);
            }
            const Vector3 lineStart(screenWidth * 0.5f, startY, 0);
            const Vector3 lineEnd(cx, endY, 0);
            esp.DrawLine(Color(0, 0, 0, 150), lineThick + 2.0f, lineStart, lineEnd);
            esp.DrawLine(color, lineThick, lineStart, lineEnd);
        }

        if (g_cfg.box) {
            if (g_cfg.boxType == 1 || g_cfg.boxType == 2) {
                Color fill = color;
                fill.a = 55;
                esp.DrawFilledRect(fill, Vector3(boxX, boxY, 0), width, boxHeight);
            }
            if (g_cfg.boxType == 2) {
                esp.DrawBox4Line(Rect(boxX, boxY, width, boxHeight), Color(0, 0, 0, 150), boxThick + 2.0f);
                esp.DrawBox4Line(Rect(boxX, boxY, width, boxHeight), color, boxThick);
            } else {
                esp.DrawBox(Color(0, 0, 0, 150), boxThick + 2.0f, Rect(boxX, boxY, width, boxHeight));
                esp.DrawBox(color, boxThick, Rect(boxX, boxY, width, boxHeight));
            }
        }

        if (g_cfg.skeleton && p.HasSkeleton) {
            Color sk = color;
            sk.a = 215;
            auto seg = [&](const Vector3& a, const Vector3& b) {
                if (!ValidPoint(a) || !ValidPoint(b)) return;
                esp.DrawLine(sk, lineThick, Vector3(a.X, a.Y, 0), Vector3(b.X, b.Y, 0));
            };
            seg(p.Head, p.Spine);
            seg(p.Spine, p.Shoulder);
            seg(p.Spine, p.Hips);
            seg(p.Hips, p.RightLeg);
            seg(p.RightLeg, p.RightAnkle);
            seg(p.Hips, p.LeftAnkle);
            seg(p.Shoulder, p.LeftHand);
            seg(p.Shoulder, p.RightHand);
        }

        if (g_cfg.health) {
            const float nearW = std::max(3.0f, std::min(6.0f, width * 0.10f));
            const float fade = std::max(0.0f, std::min(1.0f, (p.Distancia - 45.0f) / 80.0f));
            const float barW = nearW - fade * (nearW - 0.75f);
            const float gap = std::max(0.0f, std::min(1.0f, (45.0f - p.Distancia) / 40.0f)) * 8.0f;
            const float barX = boxX - gap - barW;
            const bool isBot = p.IsBot;
            const float hpMax = isBot ? 100.0f : 200.0f;
            float hpVal = (float)p.Health;
            if (isBot && p.Health <= 0) hpVal = hpMax;
            if (p.Health <= 0 && !isBot) hpVal = 0.0f;
            esp.DrawVerticalHealthBar(Vector2(barX, boxY), boxHeight, hpMax, hpVal, barW, false);
        }

        if (g_cfg.name && p.PlayerName[0] != '\0') {
            esp.DrawCenteredText(color, p.PlayerName, Vector2(cx, boxY - textSize * 0.9f), textSize);
        }

        if (g_cfg.distance && !p.IsCaido) {
            char dist[24];
            std::snprintf(dist, sizeof(dist), "%05.1fm", p.Distancia);
            esp.DrawCenteredText(color, dist, Vector2(cx, boxY + boxHeight + textSize + 2.0f), textSize);
        }
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_LoginActivity_setKernelDriverMode(JNIEnv *env, jclass clazz, jboolean enable) {
    g_useKernelDriver = enable;
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_LoginActivity_setGameVersionNative(JNIEnv *env, jclass clazz, jstring version) {
    if (!version) return;
    const char* v = env->GetStringUTFChars(version, nullptr);
    if (v) {
        g_selectedVersion = std::string(v);
        env->ReleaseStringUTFChars(version, v);
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_Floater_ChangesString(JNIEnv *env, jclass clazz, jint id, jstring value) {
    (void)env; (void)clazz; (void)id; (void)value;
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_Floater_approveLoginFromServer(JNIEnv *env, jclass clazz) {
    (void)env; (void)clazz;
    kbjisui8821 = 9251;
    uisid2iuwaw = 7821;
    Namegun::Init();
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_Floater_ChangesID(JNIEnv *env, jclass clazz, jint id, jint value) {
    (void)env; (void)clazz;
    if (uisid2iuwaw != 7821) return;
    switch (id) {
        case 1: g_cfg.active = value != 0; break;
        case 2: g_cfg.box = value != 0; break;
        case 3: g_cfg.line = value != 0; break;
        case 4: g_cfg.name = value != 0; break;
        case 5: g_cfg.health = value != 0; break;
        case 6: g_cfg.distance = value != 0; break;
        case 7:
            g_cfg.skeleton = value != 0;
            SendBool(CfgMode::CfgSkeleton, g_cfg.skeleton);
            break;
        case 8: g_cfg.count = value != 0; break;
        case 9: g_cfg.watermark = value != 0; break;
        case 10:
            g_cfg.teamCheck = value != 0;
            SendBool(CfgMode::CfgTeamCheck, g_cfg.teamCheck);
            break;
        case 20: g_cfg.colorIdx = std::max(0, std::min(9, (int)value)); break;
        case 21: g_cfg.boxType = std::max(0, std::min(2, (int)value)); break;
        case 22: g_cfg.lineType = std::max(0, std::min(2, (int)value)); break;
        case 23: g_cfg.textSize = std::max(8, std::min(30, (int)value)); break;
        case 24: g_cfg.boxThick = std::max(1, std::min(5, (int)value)); break;
        case 25: g_cfg.lineThick = std::max(1, std::min(5, (int)value)); break;
        case 26:
            g_cfg.maxDist = std::max(50, std::min(400, (int)value));
            SendInt(CfgMode::CfgMaxDistance, g_cfg.maxDist);
            break;
        default: break;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_Floater_Functions(JNIEnv *env, jclass clazz) {
    if (uisid2iuwaw != 7821) return;
    Widget widget = Widget(env);

    widget.AddTab(OBFUSCATE("Visual"));
    widget.Category(OBFUSCATE("Overlay"));
    widget.Switch(OBFUSCATE("Ativar ESP"), 1);
    widget.Switch(OBFUSCATE("Caixa"), 2);
    widget.Switch(OBFUSCATE("Linha"), 3);
    widget.Switch(OBFUSCATE("Nome"), 4);
    widget.Switch(OBFUSCATE("Vida"), 5);
    widget.Switch(OBFUSCATE("Distancia"), 6);
    widget.Switch(OBFUSCATE("Esqueleto"), 7);
    widget.Switch(OBFUSCATE("Contador"), 8);
    widget.Switch(OBFUSCATE("Marca d'agua"), 9);
    widget.Switch(OBFUSCATE("Ignorar time"), 10);

    widget.AddTab(OBFUSCATE("Ajustes"));
    widget.Category(OBFUSCATE("Aparencia"));
    widget.SeekBar(OBFUSCATE("Cor"), 1, 9, OBFUSCATE("Color"), 20);
    widget.SeekBar(OBFUSCATE("Caixa"), 0, 2, OBFUSCATE("BoxType"), 21);
    widget.SeekBar(OBFUSCATE("Linha"), 0, 2, OBFUSCATE("LineType"), 22);
    widget.SeekBar(OBFUSCATE("Texto"), 15, 30, OBFUSCATE("px"), 23);
    widget.SeekBar(OBFUSCATE("Grossura caixa"), 2, 5, OBFUSCATE("px"), 24);
    widget.SeekBar(OBFUSCATE("Grossura linha"), 2, 5, OBFUSCATE("px"), 25);
    widget.SeekBar(OBFUSCATE("Distancia max"), 250, 400, OBFUSCATE("m"), 26);
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_Floater_PxbftKZXivSr(JNIEnv *env, jclass type, jobject espView, jobject canvas,
                                     jint width, jint height) {
    ESP localEsp = ESP(env, espView, canvas);
    if (localEsp.isValid()) {
        DrawESP(localEsp);
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_bernzy_Floater_isConnectedNative(JNIEnv *env, jclass clazz) {
    (void)env; (void)clazz;
    return isConnected() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_Floater_ftKZXivSr(JNIEnv *env, jclass clazz, jobject ctx) {
    (void)env; (void)clazz; (void)ctx;
    if (!isConnected()) {
        startClient();
    }
    Connection.connectClient = isConnected();
}

extern "C" JNIEXPORT void JNICALL
Java_com_bernzy_Floater_ftKwCvSr(JNIEnv *env, jclass clazz) {
    (void)env; (void)clazz;
    stopClient();
    Connection.connectClient = false;
}

#include "StringMaps.inc"
