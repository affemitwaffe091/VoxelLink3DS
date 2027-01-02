#pragma once
#include "native_static_content.hpp"
namespace mc {
// The independently authored local reference is available only in explicitly
// built private Fabric qualification candidates. It is not a general executable
// mod declaration and does not change Microsoft/server authentication.
enum class NativeFixtureRevision:uint8_t {initial=1,identity_handshake=2};
bool native_reference_fixture_identity(NativeFixtureRevision,NativeCompatibilityIdentity&,std::string& source_sha256);
bool native_reference_fixture_identity(NativeCompatibilityIdentity&,std::string& source_sha256);
bool native_reference_fixture_contract(NativeFixtureRevision,NativeStaticContentContract&);
bool native_reference_fixture_contract(NativeStaticContentContract&);
bool native_reference_fixture_endpoint(NativeFixtureRevision,std::string_view host,uint16_t port);
bool native_reference_fixture_endpoint(std::string_view host,uint16_t port);
bool prepare_native_reference_fixture(NativeGameplayFacts&,NativeStaticContentModule&,NativeModuleDescriptor&);
}
