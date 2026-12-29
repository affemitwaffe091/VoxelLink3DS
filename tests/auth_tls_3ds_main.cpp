// Standalone physical-readiness probe; never initiates an account sign-in.
// Lead may package with an independently reviewed CA bundle in ROMFS /ca.pem.
#ifdef __3DS__
#include "auth_panel.hpp"
#include "auth_trust.hpp"
#include <3ds.h>
#include <curl/curl.h>
#include <malloc.h>
#include <cstdio>
#include <ctime>
int main() {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM,nullptr);
    constexpr size_t socket_bytes=1024*1024;
    auto* memory=static_cast<u32*>(memalign(0x1000,socket_bytes));
    const bool filesystem=R_SUCCEEDED(romfsInit());
    const bool trust=filesystem&&mc::verify_reviewed_ca_bundle("romfs:/ca.pem");
    const bool sockets=memory && R_SUCCEEDED(socInit(memory,socket_bytes));
    const bool curl_ready=sockets && curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
    const auto timestamp=std::time(nullptr);
    const bool clock_ok=mc::auth_clock_consistent(static_cast<int64_t>(timestamp),osGetTime());
    const auto utc=std::gmtime(&timestamp); char clock_label[40]{};
    if(utc)std::strftime(clock_label,sizeof clock_label,"%Y-%m-%d %H:%M:%S UTC",utc);
    std::printf("VoxelLink3DS TLS readiness\nNo account login or token requests.\nReviewed CA bundle: %s\nSockets: %s\nClock check: %s\n%s\nCompare displayed UTC to real UTC.\nA: confirm UTC and public check\nSTART: exit\n",trust?"present":"missing",sockets?"ready":"failed",clock_ok?"consistent":"failed",clock_label);
    while(aptMainLoop()) {
        hidScanInput();
        const auto keys=hidKeysDown();
        if(keys&KEY_START)break;
        if(keys&KEY_A) {
            if(!trust || !curl_ready || !mc::verify_reviewed_ca_bundle("romfs:/ca.pem"))std::printf("Unavailable: trust/socket setup\n");
            else if(!clock_ok || !mc::auth_clock_consistent(static_cast<int64_t>(std::time(nullptr)),osGetTime()))std::printf("Unavailable: clock check failed\n");
            else {
                const auto result=mc::auth_probe_if_clock_valid("romfs:/ca.pem",static_cast<int64_t>(std::time(nullptr)));
                std::printf("Probe status %u HTTP %ld bytes %lu\n",static_cast<unsigned>(result.status),result.http_status,static_cast<unsigned long>(result.received_bytes));
            }
        }
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }
    if(curl_ready)curl_global_cleanup();
    if(sockets)socExit();
    if(memory)free(memory);
    if(filesystem)romfsExit();
    gfxExit();
    return 0;
}
#endif
