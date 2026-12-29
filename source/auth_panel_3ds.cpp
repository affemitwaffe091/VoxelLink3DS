#include "auth_panel.hpp"
#ifdef __3DS__
#include <3ds.h>
#include <cstdio>
namespace mc {
AuthPanelAction auth_panel_3ds_input(uint32_t keys) noexcept {
    if (keys & KEY_TOUCH) {
        touchPosition pos{};
        hidTouchRead(&pos);
        return auth_panel_touch(pos.px, pos.py);
    }
    if (keys & KEY_A) return AuthPanelAction::sign_in;
    if (keys & KEY_B) return AuthPanelAction::cancel;
    if (keys & KEY_X) return AuthPanelAction::sign_out;
    if (keys & KEY_Y) return AuthPanelAction::tls_probe;
    return AuthPanelAction::none;
}
void auth_panel_3ds_draw(const AuthPanelView& v) noexcept {
    // Caller selects the actual local bottom-screen console. No file/network logging.
    std::printf("\x1b[2J\x1b[1;1H VoxelLink3DS - Sign in\n");
    if(v.goal==AuthGoal::microsoft_identity_only) std::printf(" Microsoft-only sign-in check\\n No Minecraft login or token storage.\\n");
    switch(v.notice) {
        case AuthPanelNotice::registration_required: std::printf(" Own app registration required.\n"); break;
        case AuthPanelNotice::review_pending: std::printf(" Minecraft API review pending.\n"); break;
        case AuthPanelNotice::provider_required: std::printf(" Auth provider not provisioned.\n"); break;
        case AuthPanelNotice::tls_probe_requested: std::printf(" TLS connectivity check requested.\n"); break;
        case AuthPanelNotice::clock_invalid: std::printf(" Check console date/time.\n"); break;
        default: break;
    }
    if (v.status == AuthStatus::failed) std::printf(" %s\n", v.error);
    if (v.prompt) {
        std::printf(" On your own browser open:\n %s\n Enter local code: %.32s\n", AuthPrompt::verification_uri, v.prompt->code.data());
        std::printf(" Never send this code to someone.\n");
    } else if(v.profile) std::printf(" Signed in: %.16s\n",v.profile->name.data());
    else if(v.status == AuthStatus::identity_verified) std::printf(" Microsoft identity check complete.\\n No Minecraft session issued.\\n");
    else if(v.cancel_enabled) std::printf(" Authentication in progress...\n");
    std::printf("\x1b[20;3H[A] Sign in %s\x1b[22;3H[B] Cancel %s\x1b[24;3H[X] Sign out %s\x1b[26;3H[Y] TLS check",
       v.sign_in_enabled ? "" : "(not ready)",v.cancel_enabled ? "" : "(inactive)",v.sign_out_enabled ? "" : "(inactive)");
}
}
#endif
