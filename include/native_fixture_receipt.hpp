#pragma once
#include "native_fixture_module.hpp"
#include "native_fact_install.hpp"
namespace mc {
// Independently reviewed actual development runtime receipt. No arbitrary
// files, generated self-declarations or admission in an ordinary release.
inline bool native_reference_fixture_receipt(NativeFactReceipt& out){
    NativeFactReceipt next;
    if(!native_reference_fixture_identity(next.identity,next.source_sha256))return false;
    next.format=4;next.bytes=2280793;
    next.sha1="ba262204cf6f3f2207f75ee136839131e1d472af";
    next.sha512="030202e7d11b6ae4c9e9a543a68087452afbada95810b5e561ebf63b57e024d1cd80aaad28480a298a1308f5b510820534c01cbaa25e83e74aac2aaa87376814";
    if(!next.valid())return false;
    out=std::move(next);return true;
}
}
