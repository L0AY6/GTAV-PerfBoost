#include <windows.h>
#include <stdint.h>

typedef void (*scriptRegister_t)(HMODULE, void(*)());
typedef void (*scriptWait_t)(DWORD);
typedef void (*nativeInit_t)(uint64_t hash);
typedef void (*nativePush64_t)(uint64_t val);
typedef uint64_t* (*nativeCall_t)();
typedef int (*worldGetAllVeh_t)(int* arr, int arrSize);
typedef int (*worldGetAllPed_t)(int* arr, int arrSize);

scriptWait_t pScriptWait = nullptr;
nativeInit_t pNativeInit = nullptr;
nativePush64_t pNativePush64 = nullptr;
nativeCall_t pNativeCall = nullptr;
worldGetAllVeh_t pWorldGetAllVeh = nullptr;
worldGetAllPed_t pWorldGetAllPed = nullptr;

uint64_t CallNative(uint64_t hash) {
    if (!pNativeInit || !pNativeCall) return 0;
    pNativeInit(hash);
    uint64_t* r = pNativeCall();
    return r ? *r : 0;
}

uint64_t CallNative1(uint64_t hash, uint64_t a1) {
    if (!pNativeInit || !pNativePush64 || !pNativeCall) return 0;
    pNativeInit(hash);
    pNativePush64(a1);
    uint64_t* r = pNativeCall();
    return r ? *r : 0;
}

uint64_t CallNative2(uint64_t hash, uint64_t a1, uint64_t a2) {
    if (!pNativeInit || !pNativePush64 || !pNativeCall) return 0;
    pNativeInit(hash);
    pNativePush64(a1);
    pNativePush64(a2);
    uint64_t* r = pNativeCall();
    return r ? *r : 0;
}

uint64_t F2U(float f) {
    uint32_t u = 0;
    memcpy(&u, &f, sizeof(float));
    return (uint64_t)u;
}

void CleanupPools() {
    if (!pWorldGetAllVeh || !pWorldGetAllPed) return;

    int* pool = (int*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 256 * sizeof(int));
    if (!pool) return;

    int playerPed = (int)CallNative(0xD80958FC74E988A6); // PLAYER_PED_ID
    int playerVeh = (int)CallNative2(0x9A9112A0FE9A4713, (uint64_t)playerPed, 0); // GET_VEHICLE_PED_IS_IN

    int vehCount = pWorldGetAllVeh(pool, 256);
    for (int i = 0; i < vehCount; i++) {
        int v = pool[i];
        if (v != 0 && v != playerVeh) {
            bool isMission = CallNative1(0x0A7B270912999B3C, (uint64_t)v) != 0; // IS_ENTITY_A_MISSION_ENTITY
            int driver = (int)CallNative2(0xBB40DD2270B65366, (uint64_t)v, (uint64_t)-1); // GET_PED_IN_VEHICLE_SEAT
            if (!isMission && driver == 0) {
                CallNative1(0xB736A491E64A32CF, (uint64_t)&v); // SET_VEHICLE_AS_NO_LONGER_NEEDED
            }
        }
    }

    int pedCount = pWorldGetAllPed(pool, 256);
    for (int i = 0; i < pedCount; i++) {
        int p = pool[i];
        if (p != 0 && p != playerPed) {
            bool isMission = CallNative1(0x0A7B270912999B3C, (uint64_t)p) != 0;
            bool inVeh = CallNative2(0x997ABD671D25CA0B, (uint64_t)p, 0) != 0;
            if (!isMission && !inVeh) {
                CallNative1(0x2595DD4236549CE3, (uint64_t)&p); // SET_PED_AS_NO_LONGER_NEEDED
            }
        }
    }

    HeapFree(GetProcessHeap(), 0, pool);
}

void ScriptMain() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);

    for (int w = 0; w < 250; w++) {
        if (pScriptWait) pScriptWait(0);
        else Sleep(16);
    }

    int frameCounter = 0;
    while (true) {
        // تخفيف ضغط الذكاء الاصطناعي للمشاة والمرور البعيدين بدون تفريغ الشوارع
        CallNative1(0x95E3D6257B166CF2, F2U(0.70f)); // SET_PED_DENSITY_MULTIPLIER_THIS_FRAME
        CallNative1(0x245A6883D966D537, F2U(0.75f)); // SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME
        CallNative1(0xB3B3359379FE77D3, F2U(0.70f)); // SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME
        CallNative1(0xEAE6DCC7EEE3DB1D, F2U(0.65f)); // SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME
        CallNative1(0x7A556143A1C03898, F2U(0.65f)); // SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME

        // تعطيل تسجيل Rockstar Editor في الخلفية لتوفير دورات المعالج
        CallNative(0x88BB3507ED41A240); // STOP_RECORDING_AND_DISCARD_CLIP

        frameCounter++;
        if (frameCounter >= 1200) { // تنظيف كل ~20 ثانية
            frameCounter = 0;
            CleanupPools();
        }

        if (pScriptWait) pScriptWait(0);
        else Sleep(16);
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HMODULE hSHV = GetModuleHandleA("ScriptHookV.dll");
        if (!hSHV) hSHV = LoadLibraryA("ScriptHookV.dll");

        if (hSHV) {
            auto pRegister = (scriptRegister_t)GetProcAddress(hSHV, "?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z");
            pScriptWait = (scriptWait_t)GetProcAddress(hSHV, "?scriptWait@@YAXK@Z");
            pNativeInit = (nativeInit_t)GetProcAddress(hSHV, "?nativeInit@@YAX_K@Z");
            pNativePush64 = (nativePush64_t)GetProcAddress(hSHV, "?nativePush64@@YAX_K@Z");
            pNativeCall = (nativeCall_t)GetProcAddress(hSHV, "?nativeCall@@YAPEA_KXZ");
            pWorldGetAllVeh = (worldGetAllVeh_t)GetProcAddress(hSHV, "?worldGetAllVehicles@@YAHPEAHH@Z");
            pWorldGetAllPed = (worldGetAllPed_t)GetProcAddress(hSHV, "?worldGetAllPeds@@YAHPEAHH@Z");

            if (pRegister) pRegister(hModule, ScriptMain);
        }
    }
    return TRUE;
}
