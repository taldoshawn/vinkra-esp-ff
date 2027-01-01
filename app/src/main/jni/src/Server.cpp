// BKLKILL / espd — external, READ-ONLY ESP daemon for Free Fire 1.135.1
// Alvo: com.dts.freefireth (arm64-v8a) — offsets vindos de offsets.txt (Rev. 2)
// + confirmacao de RVAs no dump.cs 1.135.1.
//
// Garantias de desenho:
//  - nenhum Write / process_vm_writev / ptrace neste arquivo; apenas pread em
//    /proc/<pid>/mem (O_RDONLY). O jogo nunca e modificado.
//  - nenhuma thread de input/mira; a unica funcao e ler o estado e projetar.
//  - leituras validadas por pread (falha vira zero, nunca crash do daemon).

#include <arpa/inet.h>
#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <android/log.h>

#include "Socket/server.h"
#include "Shared.h"
#include "Unity/Vector3.hpp"

#define LOG_TAG "espd"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace off {
// Proveniencia: dump.cs 1.135.1 + leitura viva em partida (30/12/2026).
// Endereco de runtime = g_libBase + RVA.

// Il2CppClass* GameFacade (global TypeInfo)
constexpr uintptr_t GameFacadeTypeInfo = 0xA97B770;
constexpr uintptr_t CLASS_StaticFields = 0xB8;
constexpr uintptr_t SF_CurrentGame = 0x0;   // sf[0]: FrontEndGame ou MatchGame

// MatchGame (EIJPMNHLIFK em partida)
constexpr uintptr_t GM_Match = 0x90;       // HGLGCJPLLHH*
constexpr uintptr_t GM_CamMgr = 0x90 + 0x50; // 0xE0 CameraControllerManager*
constexpr uintptr_t CAMMGR_GameCam = 0x20; // Camera* managed
constexpr uintptr_t CAMMGR_AltCam = 0x28;  // segunda Camera* do manager
constexpr uintptr_t CAM_Native = 0x10;     // Camera* -> native Camera*
constexpr uintptr_t CAM_View = 0x80;       // Matrix4x4 (16 floats)
constexpr uintptr_t CAM_Proj = 0xC0;       // Matrix4x4 (16 floats)
constexpr uintptr_t CAM_VP = 0x100;        // ViewMatrix/VP combinada nativa

// HGLGCJPLLHH (m_Match)
constexpr uintptr_t MG_LocalPlayer = 0xD8; // Player*
constexpr uintptr_t MG_PlayersDict = 0x128; // Dictionary<*, Player>*

// Dictionary (entries de 0x28; value em +0x20)
constexpr uintptr_t DICT_Entries = 0x18;   // Entry[]*
constexpr uintptr_t DICT_Count = 0x20;     // int
constexpr uintptr_t ARR_Data = 0x20;       // primeiro elemento
constexpr int ENTRY_STRIDE = 0x28;
constexpr uintptr_t ENTRY_Player = 0x20;
constexpr int MAX_ENTITIES = 64;

// Player
constexpr uintptr_t PL_Dead = 0x7C;
constexpr uintptr_t PL_Team = 0x4A8;
constexpr uintptr_t PL_Nick = 0x508;
constexpr uintptr_t PL_Role = 0xC64;
constexpr uintptr_t PL_Pool = 0x70;        // PRIDataPool*
constexpr uintptr_t PL_Root = 0x748;       // ADMNGLOGIDL* (ITransformNode)
constexpr uintptr_t PL_AnkleL = 0x758;
constexpr uintptr_t PL_AnkleR = 0x760;
constexpr uintptr_t PL_HandR = 0x798;
constexpr uintptr_t PL_HandL = 0x7A0;
constexpr uintptr_t PL_Spine = 0xA80;
constexpr uintptr_t PL_Shoulder = 0xA88;
constexpr uintptr_t PL_RightLeg = 0xA90;
constexpr uintptr_t PL_Head = 0xA98;
constexpr uintptr_t PL_Hips = 0xAA0;

// ITransformNode (ADMNGLOGIDL): campo 0 = Transform*
constexpr uintptr_t NODE_Transform = 0x10;

// PRIDataPool: m_Datas[varID] (ReplicationData); GetDataUInt16 RVA 0x86FED58
constexpr uintptr_t POOL_Datas = 0x10;     // ReplicationData[]*
constexpr uintptr_t POOL_MaxVars = 0x18;   // int
constexpr uintptr_t RD_Value = 0x18;       // union u16 dentro de ReplicationData
constexpr int VAR_CurHP = 0;
constexpr int VAR_MaxHP = 1;

// Unity Transform 2018.4 (nao validado em partida ainda)
constexpr uintptr_t TF_Object = 0x10;
constexpr uintptr_t TF_Matrix = 0x38;
constexpr uintptr_t TF_Index = 0x40;
constexpr uintptr_t MX_List = 0x18;
constexpr uintptr_t MX_Indices = 0x20;
constexpr uintptr_t MX_Stride = 0x30;
constexpr int TF_MAX_TRIES = 50;
} // namespace off

struct Matrix30 {
    float px, py, pz, pw;
    float rx, ry, rz, rw;
    float sx, sy, sz, sw;
};

struct D3DMatrix {
    float _11, _12, _13, _14;
    float _21, _22, _23, _24;
    float _31, _32, _33, _34;
    float _41, _42, _43, _44;
};

static int g_memFd = -1;
static int g_pid = 0;
static uintptr_t g_libBase = 0;
static std::atomic<bool> g_teamCheck{false};
static std::atomic<bool> g_skeleton{false};
static std::atomic<int> g_maxDistance{250};
static std::atomic<bool> g_running{true};

static bool ReadMem(uintptr_t addr, void* out, size_t size) {
    if (g_memFd < 0 || addr < 0x10000 || size == 0 || size > 0x1000) return false;
    if (addr > 0x00007fffffffffffULL) return false;
    ssize_t r = pread(g_memFd, out, size, (off_t)addr);
    return r == (ssize_t)size;
}

template <typename T>
static T Rd(uintptr_t addr, T def = T{}) {
    T v{};
    if (!ReadMem(addr, &v, sizeof(T))) return def;
    return v;
}

static bool ReadPtr(uintptr_t addr, uintptr_t* out) {
    uint64_t v = 0;
    if (!ReadMem(addr, &v, sizeof(v))) return false;
    if (v < 0x10000 || v > 0x00007fffffffffffULL) return false;
    *out = (uintptr_t)v;
    return true;
}

static uintptr_t Ptr(uintptr_t addr) {
    uintptr_t v = 0;
    return ReadPtr(addr, &v) ? v : 0;
}

static uintptr_t FindPidByName(const char* pkg) {
    DIR* d = opendir("/proc");
    if (!d) return 0;
    uintptr_t found = 0;
    struct dirent* e;
    char path[64], buf[256];
    while ((e = readdir(d)) != nullptr) {
        if (e->d_name[0] < '1' || e->d_name[0] > '9') continue;
        snprintf(path, sizeof(path), "/proc/%s/cmdline", e->d_name);
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd < 0) continue;
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        close(fd);
        if (n <= 0) continue;
        buf[n] = 0;
        if (strcmp(buf, pkg) == 0) {
            found = (uintptr_t)atoi(e->d_name);
            break;
        }
    }
    closedir(d);
    return found;
}

static uintptr_t FindLibBase(int pid) {
    char mapsPath[64];
    snprintf(mapsPath, sizeof(mapsPath), "/proc/%d/maps", pid);
    FILE* maps = fopen(mapsPath, "r");
    if (!maps) return 0;

    char line[512];
    uintptr_t xStart = 0, xOff = 0, elf0 = 0;
    int haveX = 0;
    while (fgets(line, sizeof(line), maps)) {
        if (!strstr(line, "libil2cpp.so")) continue;
        unsigned long start = 0, end = 0, fileoff = 0;
        char perms[8] = {};
        if (sscanf(line, "%lx-%lx %7s %lx", &start, &end, perms, &fileoff) != 4) continue;
        if (!haveX && perms[2] == 'x') { xStart = (uintptr_t)start; xOff = (uintptr_t)fileoff; haveX = 1; }
        if (!elf0 && fileoff == 0) elf0 = (uintptr_t)start;
    }
    fclose(maps);
    if (!haveX || !elf0) return 0;

    uint64_t phoff = Rd<uint64_t>(elf0 + 0x20, 0);
    uint16_t phentsize = Rd<uint16_t>(elf0 + 0x36, 0);
    uint16_t phnum = Rd<uint16_t>(elf0 + 0x38, 0);
    if (!phoff || !phentsize || !phnum) return 0;
    uint64_t delta = 0;
    bool found = false;
    for (int i = 0; i < phnum && i < 32; i++) {
        uintptr_t ph = elf0 + (uintptr_t)phoff + (uintptr_t)i * phentsize;
        uint32_t pType = Rd<uint32_t>(ph, 0);
        uint32_t pFlags = Rd<uint32_t>(ph + 4, 0);
        uint64_t pOffset = Rd<uint64_t>(ph + 8, 0);
        uint64_t pVaddr = Rd<uint64_t>(ph + 0x10, 0);
        if (pType == 1 && (pFlags & 1)) {
            delta = (pVaddr & ~0xfffULL) - (pOffset & ~0xfffULL);
            found = true;
            break;
        }
    }
    if (!found) return 0;
    return xStart - xOff - (uintptr_t)delta;
}

static bool AttachProcess() {
    if (g_memFd >= 0) {
        close(g_memFd);
        g_memFd = -1;
    }
    g_pid = 0;
    g_libBase = 0;
    uintptr_t pid = FindPidByName("com.dts.freefireth");
    if (!pid) return false;
    char path[64];
    snprintf(path, sizeof(path), "/proc/%lu/mem", (unsigned long)pid);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    g_memFd = fd;
    g_pid = (int)pid;
    g_libBase = FindLibBase(g_pid);
    if (!g_libBase) {
        LOGI("libil2cpp.so base not found for pid %d", g_pid);
        close(g_memFd);
        g_memFd = -1;
        g_pid = 0;
        return false;
    }
    LOGI("attached pid=%d libil2cpp=0x%lx", g_pid, (unsigned long)g_libBase);
    return true;
}

static bool ProcessAlive() {
    if (g_memFd < 0 || g_pid <= 0) return false;
    return kill(g_pid, 0) == 0;
}

static bool ClassNameIs(uintptr_t obj, const char* prefix) {
    if (!obj) return false;
    uintptr_t klass = Rd<uint64_t>(obj, 0);
    if (klass < 0x10000) return false;
    uintptr_t namePtr = Rd<uint64_t>(klass + 0x10, 0);
    if (namePtr < 0x10000) return false;
    char buf[64] = {};
    if (!ReadMem(namePtr, buf, sizeof(buf) - 1)) return false;
    return strncmp(buf, prefix, strlen(prefix)) == 0;
}

static uintptr_t CurrentGame() {
    uintptr_t klass = Ptr(g_libBase + off::GameFacadeTypeInfo);
    if (!klass) return 0;
    uintptr_t sf = Ptr(klass + off::CLASS_StaticFields);
    if (!sf) return 0;
    return Ptr(sf + off::SF_CurrentGame);
}

// --- Unity Transform -> world position (leitura hierarquica, sem chamar o jogo)
static Vector3 GetPosition(uintptr_t transform) {
    if (!transform) return Vector3::Zero();
    uintptr_t tObj = Ptr(transform + off::TF_Object);
    if (!tObj) return Vector3::Zero();

    uintptr_t indexValue = Ptr(tObj + off::TF_Index);
    uintptr_t matrixValue = Ptr(tObj + off::TF_Matrix);
    if (!matrixValue || indexValue > 0x20000) return Vector3::Zero();

    uintptr_t matrixList = Ptr(matrixValue + off::MX_List);
    uintptr_t matrixIndices = Ptr(matrixValue + off::MX_Indices);
    if (!matrixList || !matrixIndices) return Vector3::Zero();

    Vector3 result = Rd<Vector3>(matrixList + indexValue * off::MX_Stride, Vector3::Zero());
    if (!std::isfinite(result.X) || !std::isfinite(result.Y) || !std::isfinite(result.Z)) {
        return Vector3::Zero();
    }

    int transformIndex = Rd<int>(matrixIndices + indexValue * 4, -1);
    int tries = 0;
    while (transformIndex >= 0 && transformIndex <= 0x20000 && tries < off::TF_MAX_TRIES) {
        tries++;
        Matrix30 m = Rd<Matrix30>(matrixList + (uintptr_t)transformIndex * off::MX_Stride);
        if (m.sx == 0.0f && m.sy == 0.0f && m.sz == 0.0f) break;

        float scaleX = result.X * m.sx;
        float scaleY = result.Y * m.sy;
        float scaleZ = result.Z * m.sz;
        float rotX = m.rx, rotY = m.ry, rotZ = m.rz, rotW = m.rw;

        result.X = m.px + scaleX +
                   (scaleX * ((rotY * rotY * -2.0f) - (rotZ * rotZ * 2.0f))) +
                   (scaleY * ((rotW * rotZ * -2.0f) - (rotY * rotX * -2.0f))) +
                   (scaleZ * ((rotZ * rotX * 2.0f) - (rotW * rotY * -2.0f)));
        result.Y = m.py + scaleY +
                   (scaleX * ((rotX * rotY * 2.0f) - (rotW * rotZ * -2.0f))) +
                   (scaleY * ((rotZ * rotZ * -2.0f) - (rotX * rotX * 2.0f))) +
                   (scaleZ * ((rotW * rotX * -2.0f) - (rotZ * rotY * -2.0f)));
        result.Z = m.pz + scaleZ +
                   (scaleX * ((rotW * rotY * -2.0f) - (rotX * rotZ * -2.0f))) +
                   (scaleY * ((rotY * rotZ * 2.0f) - (rotW * rotX * -2.0f))) +
                   (scaleZ * ((rotX * rotX * -2.0f) - (rotY * rotY * 2.0f)));

        transformIndex = Rd<int>(matrixIndices + (uintptr_t)transformIndex * 4, -1);
    }

    if (tries >= off::TF_MAX_TRIES) return Vector3::Zero();
    if (!std::isfinite(result.X) || !std::isfinite(result.Y) || !std::isfinite(result.Z)) {
        return Vector3::Zero();
    }
    if (std::fabs(result.X) > 50000.0f || std::fabs(result.Y) > 50000.0f ||
        std::fabs(result.Z) > 50000.0f) {
        return Vector3::Zero();
    }
    return result;
}

static Vector3 GetNodePosition(uintptr_t node) {
    if (!node) return Vector3::Zero();
    uintptr_t tf = Ptr(node + 0x10);
    return tf ? GetPosition(tf) : Vector3::Zero();
}

static D3DMatrix MulMat(const D3DMatrix& a, const D3DMatrix& b) {
    D3DMatrix c{};
    const float* A = &a._11;
    const float* B = &b._11;
    float* C = &c._11;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            float sum = 0.0f;
            for (int k = 0; k < 4; k++) sum += A[i * 4 + k] * B[k * 4 + j];
            C[i * 4 + j] = sum;
        }
    }
    return c;
}

static Vector3 WorldToScreen(const D3DMatrix& m, const Vector3& p, int w, int h) {
    float v9 = (p.X * m._11) + (p.Y * m._21) + (p.Z * m._31) + m._41;
    float v10 = (p.X * m._12) + (p.Y * m._22) + (p.Z * m._32) + m._42;
    float v12 = (p.X * m._14) + (p.Y * m._24) + (p.Z * m._34) + m._44;
    if (v12 < 0.001f) return Vector3(-1, -1, 0);
    float hw = w * 0.5f, hh = h * 0.5f;
    float x = hw + (hw * v9) / v12;
    float y = hh - (hh * v10) / v12;
    if (!std::isfinite(x) || !std::isfinite(y)) return Vector3(-1, -1, 0);
    if (x < -2048 || x > w + 2048 || y < -2048 || y > h + 2048) return Vector3(-1, -1, 0);
    return Vector3(x, y, 1);
}

// Camera no mundo a partir da view matrix (mesma inversao do projeto base).
static Vector3 CameraWorldPos(const D3DMatrix& m) {
    float a11 = m._11, a12 = m._21, a13 = m._31;
    float a21 = m._12, a22 = m._22, a23 = m._32;
    float a31 = m._14, a32 = m._24, a33 = m._34;
    float b1 = -m._41, b2 = -m._42, b3 = -m._44;
    float det = a11 * (a22 * a33 - a23 * a32) - a12 * (a21 * a33 - a23 * a31) +
                a13 * (a21 * a32 - a22 * a31);
    if (std::fabs(det) < 0.0001f) return Vector3::Zero();
    float inv = 1.0f / det;
    Vector3 r(
        (b1 * (a22 * a33 - a23 * a32) - a12 * (b2 * a33 - a23 * b3) + a13 * (b2 * a32 - a22 * b3)) * inv,
        (a11 * (b2 * a33 - a23 * b3) - b1 * (a21 * a33 - a23 * a31) + a13 * (a21 * b3 - b2 * a31)) * inv,
        (a11 * (a22 * b3 - b2 * a32) - a12 * (a21 * b3 - b2 * a31) + b1 * (a21 * a32 - a22 * a31)) * inv);
    if (!std::isfinite(r.X) || !std::isfinite(r.Y) || !std::isfinite(r.Z)) return Vector3::Zero();
    return r;
}

static void ReadNick(uintptr_t str, char* out, size_t cap) {
    out[0] = 0;
    if (!str || cap < 8) return;
    int32_t len = Rd<int32_t>(str + 0x10, 0);
    if (len <= 0 || len > 48) return;
    uint16_t wbuf[49];
    if (!ReadMem(str + 0x14, wbuf, (size_t)len * 2)) return;
    size_t j = 0;
    for (int i = 0; i < len && j + 4 < cap; i++) {
        uint16_t c = wbuf[i];
        if (c == 0) break;
        if (c < 0x80) {
            if (c < 0x20) c = '?';
            out[j++] = (char)c;
        } else if (c < 0x800) {
            out[j++] = (char)(0xC0 | (c >> 6));
            out[j++] = (char)(0x80 | (c & 0x3F));
        } else {
            out[j++] = (char)(0xE0 | (c >> 12));
            out[j++] = (char)(0x80 | ((c >> 6) & 0x3F));
            out[j++] = (char)(0x80 | (c & 0x3F));
        }
    }
    out[j] = 0;
}

static int ReadPoolU16(uintptr_t player, int varId) {
    uintptr_t pool = Ptr(player + off::PL_Pool);
    if (!pool) return 0;
    int maxVars = Rd<int>(pool + off::POOL_MaxVars, 0);
    if (varId < 0 || varId >= maxVars) return 0;
    uintptr_t arr = Ptr(pool + off::POOL_Datas);
    if (!arr) return 0;
    int maxLen = Rd<int>(arr + 0x18, 0);
    if (varId >= maxLen) return 0;
    uintptr_t rd = Ptr(arr + off::ARR_Data + (uintptr_t)varId * 8);
    if (!rd) return 0;
    return (int)Rd<uint16_t>(rd + off::RD_Value, 0);
}

static int ReadHealth(uintptr_t player) {
    int hp = ReadPoolU16(player, off::VAR_CurHP);
    if (hp < 0 || hp > 2000) return 0;
    return hp;
}

static bool ValidWorld(const Vector3& v) {
    return v.X != 0.0f || v.Y != 0.0f || v.Z != 0.0f;
}

struct RawPlayer {
    uintptr_t ptr;
    int team;
    bool dead;
    bool knocked;
    bool bot;
    char name[64];
    int hp;
    int maxhp;
    Vector3 rootPos;
    Vector3 headPos;
};

// Altura aproximada do personagem (raiz em pés, cabeça acima).
constexpr float kBodyHeight = 1.72f;

static void FillEntity(const RawPlayer& rp, const D3DMatrix& view, int sw, int sh,
                       const Vector3& localPos, PlayerData* out) {
    memset(out, 0, sizeof(PlayerData));

    Vector3 headW = ValidWorld(rp.headPos) ? rp.headPos
            : (g_skeleton.load() ? GetNodePosition(Ptr(rp.ptr + off::PL_Head)) : Vector3::Zero());
    Vector3 rootW = ValidWorld(rp.rootPos) ? rp.rootPos : GetNodePosition(Ptr(rp.ptr + off::PL_Root));

    // Fallback: se o nó de raiz não está disponível, deriva a cabeça
    // a partir da raiz (a raiz é a base do corpo).
    if (ValidWorld(rootW)) {
        if (!ValidWorld(headW) || headW.Y <= rootW.Y + 0.5f) {
            headW = Vector3(rootW.X, rootW.Y + kBodyHeight, rootW.Z);
        }
    } else if (ValidWorld(headW)) {
        // A raiz não está disponível, mas a cabeça é; deriva a raiz.
        rootW = Vector3(headW.X, headW.Y - kBodyHeight, headW.Z);
    }
    Vector3 hipsW = Vector3::Zero();
    Vector3 spineW = Vector3::Zero();
    Vector3 shoulderW = Vector3::Zero();
    Vector3 rightLegW = Vector3::Zero();
    Vector3 ankleLW = Vector3::Zero();
    Vector3 ankleRW = Vector3::Zero();
    Vector3 handLW = Vector3::Zero();
    Vector3 handRW = Vector3::Zero();
    if (g_skeleton.load()) {
        hipsW = GetNodePosition(Ptr(rp.ptr + off::PL_Hips));
        spineW = GetNodePosition(Ptr(rp.ptr + off::PL_Spine));
        shoulderW = GetNodePosition(Ptr(rp.ptr + off::PL_Shoulder));
        rightLegW = GetNodePosition(Ptr(rp.ptr + off::PL_RightLeg));
        ankleLW = GetNodePosition(Ptr(rp.ptr + off::PL_AnkleL));
        ankleRW = GetNodePosition(Ptr(rp.ptr + off::PL_AnkleR));
        handLW = GetNodePosition(Ptr(rp.ptr + off::PL_HandL));
        handRW = GetNodePosition(Ptr(rp.ptr + off::PL_HandR));
    }

    out->Head = WorldToScreen(view, headW, sw, sh);
    out->Toe = WorldToScreen(view, rootW, sw, sh);
    out->Hips = WorldToScreen(view, hipsW, sw, sh);
    out->Spine = WorldToScreen(view, spineW, sw, sh);
    out->Shoulder = WorldToScreen(view, shoulderW, sw, sh);
    out->RightLeg = WorldToScreen(view, rightLegW, sw, sh);
    out->LeftAnkle = WorldToScreen(view, ankleLW, sw, sh);
    out->RightAnkle = WorldToScreen(view, ankleRW, sw, sh);
    out->LeftHand = WorldToScreen(view, handLW, sw, sh);
    out->RightHand = WorldToScreen(view, handRW, sw, sh);

    out->HasSkeleton = out->Head.Z > 0 && out->Hips.Z > 0 && out->Spine.Z > 0 &&
                       out->Shoulder.Z > 0 && out->RightLeg.Z > 0;

    out->IsCaido = rp.knocked;
    out->IsBot = rp.bot;
    out->Team = rp.team;
    out->Health = rp.hp;
    out->MaxHealth = rp.maxhp;
    out->Distancia = Vector3::Distance(localPos, rootW);
    if (out->Distancia <= 0.0f || !std::isfinite(out->Distancia)) {
        out->Distancia = Vector3::Distance(localPos, headW);
    }
    out->SpecialAbilities = TransType::None;
    out->WeaponId = 0;
    memcpy(out->PlayerName, rp.name, sizeof(out->PlayerName));
    out->PlayerName[sizeof(out->PlayerName) - 1] = 0;
}

static bool ReadCameraVp(uintptr_t camMgr, uintptr_t camField, const Vector3& localPos,
                         int sw, int sh, D3DMatrix* outVp, float* outScore) {
    if (!camMgr) return false;
    uintptr_t cam = Ptr(camMgr + camField);
    if (!cam) return false;
    uintptr_t nat = Ptr(cam + off::CAM_Native);
    if (!nat) return false;

    auto project = [&](const D3DMatrix& m, float* score) -> bool {
        Vector3 s = WorldToScreen(m, localPos, sw, sh);
        if (s.Z <= 0.5f) return false;
        if (s.X < 0.0f || s.X > (float)sw || s.Y < 0.0f || s.Y > (float)sh) return false;
        float dx = s.X - sw * 0.5f;
        float dy = s.Y - sh * 0.90f;
        if (score) *score = dx * dx + dy * dy;
        return true;
    };

    D3DMatrix view{}, proj{};
    if (!ReadMem(nat + off::CAM_View, &view, sizeof(view)) ||
        !ReadMem(nat + off::CAM_Proj, &proj, sizeof(proj))) {
        return false;
    }

    D3DMatrix cand[3] = {};
    int n = 0;
    D3DMatrix nativeVp{};
    if (ReadMem(nat + off::CAM_VP, &nativeVp, sizeof(nativeVp))) cand[n++] = nativeVp;
    cand[n++] = MulMat(view, proj);
    cand[n++] = MulMat(proj, view);

    for (int i = 0; i < n; i++) {
        float score = 0.0f;
        if (!project(cand[i], &score)) continue;
        if (outVp) *outVp = cand[i];
        if (outScore) *outScore = score;
        return true;
    }
    return false;
}

static void BuildEspResponse(Response& resp, int sw, int sh) {
    resp.Success = true;
    resp.PlayerCount = 0;
    resp.EnemiesInFront = 0;
    resp.EnemiesBehind = 0;
    if (!ProcessAlive()) {
        if (!AttachProcess()) return;
    }
    if (!g_libBase) return;

    uintptr_t game = CurrentGame();
    if (!game || ClassNameIs(game, "FrontEndGame")) return;

    uintptr_t mg = Ptr(game + off::GM_Match);
    if (!mg) return;
    uintptr_t local = Ptr(mg + off::MG_LocalPlayer);
    if (!local) return;

    int localTeam = Rd<int>(local + off::PL_Team, -1);
    Vector3 localPos = GetNodePosition(Ptr(local + off::PL_Root));
    if (!ValidWorld(localPos)) return;

    uintptr_t camMgr = Ptr(game + off::GM_CamMgr);
    D3DMatrix vp{};
    float bestScore = 0.0f;
    bool haveVp = ReadCameraVp(camMgr, off::CAMMGR_GameCam, localPos, sw, sh, &vp, &bestScore);
    D3DMatrix altVp{};
    float altScore = 0.0f;
    if (ReadCameraVp(camMgr, off::CAMMGR_AltCam, localPos, sw, sh, &altVp, &altScore)) {
        if (!haveVp || altScore < bestScore) {
            vp = altVp;
            haveVp = true;
            bestScore = altScore;
        }
    }
    if (!haveVp) return;

    uintptr_t dict = Ptr(mg + off::MG_PlayersDict);
    if (!dict) return;
    uintptr_t entries = Ptr(dict + off::DICT_Entries);
    int count = Rd<int>(dict + off::DICT_Count, 0);
    if (!entries || count <= 0) return;
    if (count > off::MAX_ENTITIES) count = off::MAX_ENTITIES;

    RawPlayer raw[off::MAX_ENTITIES];
    int nraw = 0;
    for (int i = 0; i < count; i++) {
        uintptr_t entry = entries + off::ARR_Data + (uintptr_t)i * off::ENTRY_STRIDE;
        uintptr_t player = Ptr(entry + off::ENTRY_Player);
        if (!player || player == local) continue;
        if (!ClassNameIs(player, "Player")) continue;

        RawPlayer rp{};
        rp.bot = !ClassNameIs(player, "PlayerNetwork");
        rp.ptr = player;
        rp.dead = Rd<uint8_t>(player + off::PL_Dead, 0) != 0;
        rp.knocked = false;
        rp.team = Rd<int>(player + off::PL_Team, -1);
        rp.hp = ReadHealth(player);
        rp.maxhp = ReadPoolU16(player, off::VAR_MaxHP);

        char name[64];
        ReadNick(Ptr(player + off::PL_Nick), name, sizeof(name));
        rp.bot = false;
        if (name[0] == 0) {
            strcpy(name, "BOT");
            rp.bot = true;
        } else {
            std::string low(name);
            for (char& c : low) c = (char)std::tolower((unsigned char)c);
            if (low.find("bot") != std::string::npos) {
                strcpy(name, "BOT");
                rp.bot = true;
            }
        }
        memcpy(rp.name, name, sizeof(rp.name));
        rp.name[63] = 0;

        rp.rootPos = GetNodePosition(Ptr(player + off::PL_Root));
        rp.headPos = g_skeleton.load() ? GetNodePosition(Ptr(player + off::PL_Head)) : Vector3::Zero();
        raw[nraw++] = rp;
    }
    if (nraw == 0) return;

    float maxDist = (float)g_maxDistance.load();
    bool teamCheck = g_teamCheck.load();

    for (int i = 0; i < nraw; i++) {
        const RawPlayer& rp = raw[i];
        if (rp.dead) continue;
        if (!ValidWorld(rp.rootPos) && !ValidWorld(rp.headPos)) continue;
        if (teamCheck && !rp.bot && rp.team == localTeam) continue;

        float dist = Vector3::Distance(localPos, ValidWorld(rp.rootPos) ? rp.rootPos : rp.headPos);
        if (!std::isfinite(dist) || dist <= 0.0f || dist > maxDist) continue;

        PlayerData& p = resp.Players[resp.PlayerCount];
        FillEntity(rp, vp, sw, sh, localPos, &p);
        if (p.Head.Z <= 0 && p.Toe.Z <= 0) continue;
        if (p.Toe.Z > 0 && p.Toe.Y < sh * 0.5f) resp.EnemiesInFront++;
        else resp.EnemiesBehind++;
        resp.PlayerCount++;
        if (resp.PlayerCount >= maxplayerCount) break;
    }
}

int main(int argc, char** argv) {
    prctl(PR_SET_NAME, "dkservice", 0, 0, 0);
    signal(SIGPIPE, SIG_IGN);

    // Config via argv (--target=normal e aceito por compatibilidade).
    (void)argc;
    (void)argv;

    SocketServer server;
    if (!server.Create()) {
        LOGE("socket create failed");
        return 1;
    }
    if (!server.Bind()) {
        LOGE("socket bind failed");
        return 1;
    }
    if (!server.Listen()) {
        LOGE("socket listen failed");
        return 1;
    }
    LOGI("espd listening");

    while (g_running.load()) {
        if (!server.Accept()) {
            if (!g_running.load()) break;
            usleep(200 * 1000);
            continue;
        }
        LOGI("client connected");

        while (g_running.load()) {
            Request request{};
            size_t n = server.receive((void*)&request, sizeof(request));
            if (n != sizeof(request)) {
                LOGI("client disconnected");
                break;
            }
            Response resp{};
            switch (request.Mode) {
                case Mode::InitMode:
                    resp.Success = true;
                    break;
                case Mode::StopMode:
                    resp.Success = true;
                    server.send((void*)&resp, sizeof(resp));
                    g_running.store(false);
                    break;
                case Mode::EspMode: {
                    int sw = request.ScreenWidth > 0 ? request.ScreenWidth : 1920;
                    int sh = request.ScreenHeight > 0 ? request.ScreenHeight : 1080;
                    if (sw > 10000) sw = 10000;
                    if (sh > 10000) sh = 10000;
                    BuildEspResponse(resp, sw, sh);
                    break;
                }
                case CfgMode::CfgTeamCheck:
                    g_teamCheck.store(request.m_IsOn);
                    break;
                case CfgMode::CfgSkeleton:
                    g_skeleton.store(request.m_IsOn);
                    resp.Success = true;
                    break;
                case CfgMode::CfgMaxDistance: {
                    int d = request.value;
                    if (d < 20) d = 20;
                    if (d > 500) d = 500;
                    g_maxDistance.store(d);
                    resp.Success = true;
                    break;
                }
                default:
                    resp.Success = true;
                    break;
            }
            if (request.Mode != Mode::StopMode) {
                if (!server.send((void*)&resp, sizeof(resp))) {
                    LOGI("send failed; dropping client");
                    break;
                }
            }
        }
        server.CloseClient();
    }

    server.Close();
    if (g_memFd >= 0) close(g_memFd);
    return 0;
}
