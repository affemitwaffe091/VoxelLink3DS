#include "auth_native_utc.hpp"
#ifdef __3DS__
#include "auth_panel.hpp"
#include "auth_worker.hpp"
#include <3ds.h>
#include <ctime>
#include <mutex>
extern "C" time_t __real_time(time_t*);
namespace {
mc::AuthMailboxMutex mutex;
mc::AuthLocalClock clock_gate;
bool confirmed=false,activated=false;
uint64_t mono(){return svcGetSystemTick()/SYSCLOCK_ARM11;}
}
namespace mc {
int64_t auth_raw_rtc_seconds() noexcept {return int64_t(__real_time(nullptr));}
bool auth_native_utc_confirm(int minutes,bool local) noexcept {
    if(!local)return false;
    std::lock_guard<AuthMailboxMutex> lock(mutex);
    activated=true;confirmed=clock_gate.set_offset_minutes(minutes,true)&&clock_gate.confirm(auth_raw_rtc_seconds(),osGetTime(),mono(),true);
    return confirmed;
}
void auth_native_utc_clear() noexcept {std::lock_guard<AuthMailboxMutex> lock(mutex);clock_gate.clear();confirmed=false;}
bool auth_native_utc_valid(int64_t corrected) noexcept {
    std::lock_guard<AuthMailboxMutex> lock(mutex);if(!confirmed)return false;
    auto v=clock_gate.view(auth_raw_rtc_seconds(),osGetTime(),mono());
    return v.confirmed&&corrected>=v.unix_seconds-2&&corrected<=v.unix_seconds+2;
}
}
extern "C" time_t __wrap_time(time_t* out){
    const auto raw=__real_time(nullptr);time_t result=raw;
    {std::lock_guard<mc::AuthMailboxMutex> lock(mutex);if(activated){const auto view=clock_gate.view(int64_t(raw),osGetTime(),mono());result=confirmed&&view.confirmed?static_cast<time_t>(view.unix_seconds):static_cast<time_t>(-1);}}
    if(out)*out=result;
    return result;
}
#endif
