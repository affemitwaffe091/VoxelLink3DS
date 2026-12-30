// Standalone physical-readiness probe; never initiates an account sign-in.
#ifdef __3DS__
#include "auth_readiness.hpp"
#include "auth_trust.hpp"
#include <3ds.h>
#include <curl/curl.h>
#include <atomic>
#include <malloc.h>
#include <cstdio>
#include <ctime>
namespace {
mc::AuthClockSample sample() {
    return {static_cast<int64_t>(std::time(nullptr)),osGetTime(),svcGetSystemTick()/(SYSCLOCK_ARM11/1000)};
}
struct Worker {
    mc::AuthReadiness probe;
    std::atomic<bool> stop{false};
};
void entry(void* p){
    auto& w=*static_cast<Worker*>(p);
    while(!w.stop.load()){
        w.probe.service(sample());
        svcSleepThread(50000000);
    }
}
}
int main() {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM,nullptr);
    constexpr size_t socket_bytes=1024*1024;
    auto* memory=static_cast<u32*>(memalign(0x1000,socket_bytes));
    const bool filesystem=R_SUCCEEDED(romfsInit());
    const bool trust=filesystem&&mc::verify_reviewed_ca_bundle("romfs:/ca.pem");
    const bool sockets=memory && R_SUCCEEDED(socInit(memory,socket_bytes));
    const bool curl_ready=sockets && curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
    Worker worker;
    Thread thread=trust&&curl_ready?threadCreate(entry,&worker,64*1024,0x32,0,false):nullptr;
    auto previous=static_cast<mc::AuthReadinessState>(255);
    while(aptMainLoop()) {
        hidScanInput();
        const auto keys=hidKeysDown();
        if(keys&KEY_START)break;
        if(keys&KEY_B)worker.probe.cancel();
        if(thread && (keys&KEY_Y))worker.probe.prepare(sample(),true);
        if(thread && (keys&KEY_A))worker.probe.confirm(sample(),true);
        auto v=worker.probe.snapshot();
        if(v.state!=previous || (keys&(KEY_Y|KEY_A|KEY_B))) {
            previous=v.state;
            char utc_label[40]{};
            const std::time_t wall=static_cast<std::time_t>(v.displayed.unix_seconds);
            const auto* utc=std::gmtime(&wall);
            if(utc&&v.displayed.unix_seconds)std::strftime(utc_label,sizeof utc_label,"%Y-%m-%d %H:%M:%S UTC",utc);
            std::printf("\x1b[2J\x1b[1;1HVoxelLink3DS TLS readiness\nNo login or token requests.\nReviewed CA: %s\nSockets: %s; worker: %s\n",trust?"present":"missing",sockets?"ready":"failed",thread?"ready":"unavailable");
            if(v.state==mc::AuthReadinessState::confirm_utc)std::printf("Compare displayed UTC to real UTC:\n%s\nA: confirm and check public metadata\n30-second confirmation lifetime.\n",utc_label);
            else if(v.state==mc::AuthReadinessState::queued||v.state==mc::AuthReadinessState::running)std::printf("Public HTTPS check in progress.\n");
            else if(v.state==mc::AuthReadinessState::complete)std::printf("Probe status %u HTTP %ld bytes %lu\n",static_cast<unsigned>(v.result.status),v.result.http_status,static_cast<unsigned long>(v.result.received_bytes));
            else if(v.state==mc::AuthReadinessState::cancelled)std::printf("Cancelled; results discarded.\n");
            std::printf("Y: show UTC  B: cancel\nSTART: exit\n");
        }
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }
    worker.probe.cancel();
    worker.stop.store(true);
    if(thread){threadJoin(thread,UINT64_MAX);threadFree(thread);}
    if(curl_ready)curl_global_cleanup();
    if(sockets)socExit();
    if(memory)free(memory);
    if(filesystem)romfsExit();
    gfxExit();
    return 0;
}
#endif
