#pragma once
#include <cstdint>
namespace mc {
// Explicitly owner-confirmed local RTC offset. Does not write the console
// clock or weaken TLS verification. The wrapper only affects this app.
#ifdef __3DS__
int64_t auth_raw_rtc_seconds() noexcept;
bool auth_native_utc_confirm(int offset_minutes,bool local) noexcept;
void auth_native_utc_clear() noexcept;
bool auth_native_utc_valid(int64_t corrected_seconds) noexcept;
#endif
}
