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
        esp.DrawCenteredText(Color(255, 255, 255, 205), "SIXTH SENSE  ·  FF 1.135.1",
                             Vector2(screenWidth / 2.0f, 30.0f), 14.0f);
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
        char info[64];
        std::snprintf(info, sizeof(info), "%02d PLAYERS", response.PlayerCount);
        const float chipW = 176.0f;
        const float chipH = 34.0f;
        const float chipX = (screenWidth - chipW) * 0.5f;
        const float chipY = 16.0f;
        esp.DrawFilledRect(Color(8, 12, 20, 220), Vector3(chipX, chipY, 0), chipW, chipH);
        esp.DrawBox(Color(25, 195, 230, 180), 1.5f, Rect(chipX, chipY, chipW, chipH));
        esp.DrawCenteredText(Color(25, 195, 230, 255), info,
                             Vector2(screenWidth / 2.0f, chipY + chipH - 9.0f), 16.0f);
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

        if (g_cfg.line) {
            float endY;
            float startY;
            if (g_cfg.lineType == 1) {
                startY = screenHeight * 0.5f;
                endY = boxY + boxHeight * 0.5f;
            } else if (g_cfg.lineType == 2) {
                startY = screenHeight;
                endY = boxY + boxHeight;
            } else {
                startY = 0.0f;
                endY = boxY;
            }
            const Vector3 lineStart(screenWidth * 0.5f, startY, 0);
            const Vector3 lineEnd(cx, endY, 0);
            esp.DrawLine(Color(0, 0, 0, 150), lineThick + 2.0f, lineStart, lineEnd);
            esp.DrawLine(baseColor, lineThick, lineStart, lineEnd);
        }

        if (g_cfg.box) {
            if (g_cfg.boxType == 1) {
                Color fill = baseColor;
                fill.a = 55;
                esp.DrawFilledRect(fill, Vector3(boxX, boxY, 0), width, boxHeight);
                esp.DrawBox(Color(0, 0, 0, 150), boxThick + 2.0f, Rect(boxX, boxY, width, boxHeight));
                esp.DrawBox(baseColor, boxThick, Rect(boxX, boxY, width, boxHeight));
            } else if (g_cfg.boxType == 2) {
                // estilo da referencia: contorno fino escuro + cantos
                esp.DrawBox(Color(8, 12, 20, 150), 1.0f, Rect(boxX, boxY, width, boxHeight));
                esp.DrawBox4Line(Rect(boxX, boxY, width, boxHeight), Color(0, 0, 0, 160), boxThick + 2.0f);
                esp.DrawBox4Line(Rect(boxX, boxY, width, boxHeight), baseColor, boxThick);
            } else {
                esp.DrawBox(Color(0, 0, 0, 150), boxThick + 2.0f, Rect(boxX, boxY, width, boxHeight));
                esp.DrawBox(baseColor, boxThick, Rect(boxX, boxY, width, boxHeight));
            }
        }

        if (g_cfg.skeleton) {
            Color sk = baseColor;
            sk.a = 235;
            auto lerpP = [](const Vector3& a, const Vector3& b, float t) -> Vector3 {
                return Vector3(a.X + (b.X - a.X) * t, a.Y + (b.Y - a.Y) * t, 1.0f);
            };
            auto pick = [](bool ok, const Vector3& a, const Vector3& b) -> Vector3 {
                return ok ? a : b;
            };

            Vector3 head = p.Head;
            Vector3 toe = p.Toe;
            Vector3 spine = pick(ValidPoint(p.Spine), p.Spine, lerpP(head, toe, 0.24f));
            Vector3 hips = pick(ValidPoint(p.Hips), p.Hips, lerpP(head, toe, 0.48f));
            Vector3 shoulder = pick(ValidPoint(p.Shoulder), p.Shoulder, lerpP(head, toe, 0.26f));
            Vector3 shL(shoulder.X - width * 0.20f, shoulder.Y, 1.0f);
            Vector3 shR(shoulder.X + width * 0.20f, shoulder.Y, 1.0f);
            Vector3 handL = pick(ValidPoint(p.LeftHand), p.LeftHand,
                                 Vector3(hips.X - width * 0.31f, hips.Y, 1.0f));
            Vector3 handR = pick(ValidPoint(p.RightHand), p.RightHand,
                                 Vector3(hips.X + width * 0.31f, hips.Y, 1.0f));
            Vector3 ankleL = pick(ValidPoint(p.LeftAnkle), p.LeftAnkle,
                                  Vector3(toe.X - width * 0.15f, toe.Y, 1.0f));
            Vector3 ankleR = pick(ValidPoint(p.RightAnkle), p.RightAnkle,
                                  Vector3(toe.X + width * 0.15f, toe.Y, 1.0f));
            Vector3 kneeL = lerpP(hips, ankleL, 0.55f);
            Vector3 kneeR = lerpP(hips, ankleR, 0.55f);
            Vector3 elbowL = lerpP(shL, handL, 0.55f);
            Vector3 elbowR = lerpP(shR, handR, 0.55f);

            auto seg = [&](const Vector3& a, const Vector3& b) {
                if (!ValidPoint(a) || !ValidPoint(b)) return;
                esp.DrawLine(sk, std::max(1.4f, lineThick * 0.8f), a, b);
            };
            seg(head, spine);
            seg(spine, shL);
            seg(spine, shR);
            seg(shL, elbowL);
            seg(elbowL, handL);
            seg(shR, elbowR);
            seg(elbowR, handR);
            seg(spine, hips);
            seg(hips, kneeL);
            seg(kneeL, ankleL);
            seg(hips, kneeR);
            seg(kneeR, ankleR);

            auto joint = [&](const Vector3& a) {
                if (!ValidPoint(a)) return;
                esp.DrawFilledRect(Color(240, 248, 255, 255),
                                   Vector3(a.X - 2.0f, a.Y - 2.0f, 0), 4.0f, 4.0f);
            };
            joint(head);
            joint(spine);
            joint(shL);
            joint(shR);
            joint(handL);
            joint(handR);
            joint(hips);
            joint(kneeL);
            joint(kneeR);
            joint(ankleL);
            joint(ankleR);
        }

        if (g_cfg.health) {
            float hpMax = p.MaxHealth > 0 ? (float)p.MaxHealth : (p.IsBot ? 100.0f : 200.0f);
            float hpVal = (float)p.Health;
            if (p.IsBot && hpVal <= 0.0f) hpVal = hpMax;
            if (!p.IsBot && hpVal <= 0.0f) hpVal = 0.0f;
            const float frac = std::max(0.0f, std::min(1.0f, hpVal / hpMax));
            const float barH = std::max(7.0f, std::min(10.0f, boxHeight * 0.05f));
            const float barY = boxY + boxHeight + 3.0f;
            esp.DrawFilledRect(Color(0, 0, 0, 210), Vector3(boxX, barY, 0), width, barH);
            Color hpColor = frac > 0.5f ? Color(40, 220, 80, 255)
                          : (frac > 0.25f ? Color(255, 190, 30, 255) : Color(255, 70, 70, 255));
            esp.DrawFilledRect(hpColor, Vector3(boxX, barY, 0), width * frac, barH);
            esp.DrawBox(Color(0, 0, 0, 160), 1.0f, Rect(boxX, barY, width, barH));
            char hpText[24];
            std::snprintf(hpText, sizeof(hpText), "%d HP", (int)hpVal);
            esp.DrawCenteredText(Color(255, 255, 255, 255), hpText,
                                 Vector2(cx, barY + barH - 2.0f), std::min(textSize, 11.0f));
        }

        char label[96];
        const bool hasName = g_cfg.name && p.PlayerName[0] != '\0';
        const bool hasDist = g_cfg.distance && !p.IsCaido;
        if (hasName || hasDist) {
            if (hasName && hasDist) {
                std::snprintf(label, sizeof(label), "%s [%.0fm]", p.PlayerName, p.Distancia);
            } else if (hasName) {
                std::snprintf(label, sizeof(label), "%s", p.PlayerName);
            } else {
                std::snprintf(label, sizeof(label), "[%.0fm]", p.Distancia);
            }
            esp.DrawCenteredText(Color(245, 248, 255, 255), label,
                                 Vector2(cx, boxY - textSize * 0.9f), textSize);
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
    widget.Category(OBFUSCATE("Sistema"));
    widget.SeekBar(OBFUSCATE("FPS do overlay"), 120, 120, OBFUSCATE("fps"), 27);
    widget.SeekBar(OBFUSCATE("Transparencia"), 100, 100, OBFUSCATE("%"), 28);
    widget.ButtonWidget(OBFUSCATE("Ativar 120 FPS"), 96);
    widget.ButtonWidget(OBFUSCATE("Restaurar aparelho"), 97);
    widget.ButtonWidget(OBFUSCATE("Fechar menu"), 99);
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
