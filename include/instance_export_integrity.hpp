#pragma once
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>
namespace mc {
struct ExportFileDigest {
    std::string relative, sha256;
    uint64_t bytes=0;
};
// Whole downloadable archive plan plus bounded settings/receipt overhead.
inline constexpr uint64_t instance_transfer_cap=520u*1024u*1024u;
constexpr size_t export_manifest_cap=128u*1024u;
// All input paths are bounded regular files enumerated by the instance owner
// tree. Relative paths are independently canonicalized before hashing.
bool export_file_digests(const std::string& root,const std::vector<std::string>& files,
                         const std::string& excluded,std::vector<ExportFileDigest>& out,bool hash);
bool encode_export_digest_rows(const std::vector<ExportFileDigest>& rows,std::string& out);
bool decode_export_digest_rows(std::istream& in,std::vector<ExportFileDigest>& out);
bool match_export_file_digests(const std::vector<ExportFileDigest>& expected,const std::vector<ExportFileDigest>& observed,bool hash);
}
