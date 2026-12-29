#include "auth_https.hpp"

#if defined(__3DS__) && defined(VOXELLINK_AUTH_LOCAL_TEST)
#error Local TLS fixture transport is host-only
#endif

#if defined(VOXELLINK_AUTH_CURL)
#include <curl/curl.h>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string_view>

namespace mc {
namespace {
constexpr size_t max_metadata_bytes = 32 * 1024;
constexpr const char* public_metadata =
    "https://login.microsoftonline.com/consumers/v2.0/.well-known/openid-configuration";
struct Receive {
    size_t bytes = 0;
    char first = 0;
    bool overflow = false;
};
size_t receive(char* data, size_t size, size_t nmemb, void* opaque) noexcept {
    auto& out = *static_cast<Receive*>(opaque);
    if (size && nmemb > std::numeric_limits<size_t>::max() / size) {
        out.overflow = true; return 0;
    }
    const size_t count = size * nmemb;
    if (count > max_metadata_bytes - out.bytes) {
        out.overflow = true; return 0;
    }
    for (size_t i = 0; !out.first && i < count; ++i) {
        if (data[i] != ' ' && data[i] != '\n' && data[i] != '\r' && data[i] != '\t')
            out.first = data[i];
    }
    out.bytes += count;
    return count;
}
AuthMetadataResult probe(const char* url, const char* trusted_ca) noexcept {
    if (!trusted_ca || !*trusted_ca) return {AuthMetadataStatus::invalid_trust_store};
    CURL* easy = curl_easy_init();
    if (!easy) return {AuthMetadataStatus::setup_failed};
    Receive out{};
    // Fail at setup if any mandatory policy option is unsupported. No auth
    // headers, request body, cookie file or response body retained.
    const bool configured =
        curl_easy_setopt(easy, CURLOPT_URL, url) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_PROTOCOLS_STR, "https") == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_PROXY, "") == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_FOLLOWLOCATION, 0L) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_SSL_VERIFYPEER, 1L) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_SSL_VERIFYHOST, 2L) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_CAINFO, trusted_ca) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_HTTPGET, 1L) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_USERAGENT, "VoxelLink3DS metadata check") == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_NOSIGNAL, 1L) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_CONNECTTIMEOUT_MS, 4000L) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_TIMEOUT_MS, 10000L) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_WRITEFUNCTION, receive) == CURLE_OK &&
        curl_easy_setopt(easy, CURLOPT_WRITEDATA, &out) == CURLE_OK;
    if (!configured) {
        curl_easy_cleanup(easy);
        return {AuthMetadataStatus::setup_failed};
    }
    const CURLcode result = curl_easy_perform(easy);
    AuthMetadataResult answer{AuthMetadataStatus::network_failure, 0, out.bytes};
    char* content_type = nullptr;
    if (result == CURLE_OK) {
        if (curl_easy_getinfo(easy, CURLINFO_RESPONSE_CODE, &answer.http_status) == CURLE_OK &&
            curl_easy_getinfo(easy, CURLINFO_CONTENT_TYPE, &content_type) == CURLE_OK &&
            answer.http_status == 200 && content_type &&
            (std::string_view(content_type) == "application/json" ||
             std::string_view(content_type).substr(0,17) == "application/json;") &&
            out.bytes > 1 && out.first == '{') {
            answer.status = AuthMetadataStatus::ok;
        } else {
            answer.status = AuthMetadataStatus::invalid_response;
        }
    } else if (result == CURLE_SSL_CACERT_BADFILE) {
        answer.status = AuthMetadataStatus::invalid_trust_store;
    } else if (result == CURLE_PEER_FAILED_VERIFICATION || result == CURLE_SSL_CONNECT_ERROR) {
        answer.status = AuthMetadataStatus::tls_rejected;
    } else if (out.overflow) {
        answer.status = AuthMetadataStatus::invalid_response;
    }
    curl_easy_cleanup(easy);
    return answer;
}
} // namespace
AuthMetadataResult probe_public_identity_metadata(const char* trusted_ca_file) noexcept {
    return probe(public_metadata, trusted_ca_file);
}

#ifdef VOXELLINK_AUTH_LOCAL_TEST
AuthMetadataResult probe_local_identity_fixture(const char* trusted_ca_file,
                                                uint16_t port,
                                                AuthMetadataTestCase which) noexcept {
    if (!port) return {AuthMetadataStatus::setup_failed};
    const char* path = nullptr;
    switch (which) {
        case AuthMetadataTestCase::success: path = "success"; break;
        case AuthMetadataTestCase::redirect: path = "redirect"; break;
        case AuthMetadataTestCase::non_json: path = "non-json"; break;
        case AuthMetadataTestCase::oversized: path = "oversized"; break;
    }
    if (!path) return {AuthMetadataStatus::setup_failed};
    char url[96];
    const int len = std::snprintf(url, sizeof url, "https://localhost:%u/%s",
                                  static_cast<unsigned>(port), path);
    if (len <= 0 || static_cast<size_t>(len) >= sizeof url)
        return {AuthMetadataStatus::setup_failed};
    return probe(url, trusted_ca_file);
}
#endif
}
#else
namespace mc {
AuthMetadataResult probe_public_identity_metadata(const char*) noexcept { return {}; }
#ifdef VOXELLINK_AUTH_LOCAL_TEST
AuthMetadataResult probe_local_identity_fixture(const char*, uint16_t,
                                                AuthMetadataTestCase) noexcept { return {}; }
#endif
}
#endif
