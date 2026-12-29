#include "auth_https.hpp"
#include <cassert>
#include <cstdlib>
#include <iostream>
#if defined(VOXELLINK_AUTH_CURL) && defined(VOXELLINK_AUTH_LOCAL_TEST)
#include <curl/curl.h>
#endif
using namespace mc;
int main(int argc, char** argv) {
#if defined(VOXELLINK_AUTH_CURL) && defined(VOXELLINK_AUTH_LOCAL_TEST)
    assert(argc == 5);
    assert(curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK);
    const auto good_port = static_cast<uint16_t>(std::strtoul(argv[2],nullptr,10));
    const auto wrong_host_port = static_cast<uint16_t>(std::strtoul(argv[4],nullptr,10));
    const auto success = probe_local_identity_fixture(argv[1], good_port, AuthMetadataTestCase::success);
    assert(success.status == AuthMetadataStatus::ok && success.http_status == 200);
    assert(probe_local_identity_fixture(argv[1],good_port,AuthMetadataTestCase::redirect).status ==
           AuthMetadataStatus::invalid_response);
    assert(probe_local_identity_fixture(argv[1],good_port,AuthMetadataTestCase::non_json).status ==
           AuthMetadataStatus::invalid_response);
    assert(probe_local_identity_fixture(argv[1],good_port,AuthMetadataTestCase::oversized).status ==
           AuthMetadataStatus::invalid_response);
    assert(probe_local_identity_fixture(argv[3],good_port,AuthMetadataTestCase::success).status ==
           AuthMetadataStatus::tls_rejected);
    assert(probe_local_identity_fixture(argv[3],wrong_host_port,AuthMetadataTestCase::success).status ==
           AuthMetadataStatus::tls_rejected);
    assert(probe_public_identity_metadata(nullptr).status == AuthMetadataStatus::invalid_trust_store);
    curl_global_cleanup();
    std::cout << "TLS loopback fixtures: PASS (peer+hostname verify, redirects blocked, bounded body)\n";
#else
    (void)argc; (void)argv;
    assert(probe_public_identity_metadata(nullptr).status == AuthMetadataStatus::unavailable);
    std::cout << "Default credential-free metadata transport disabled: PASS\n";
#endif
}
