#include "instance_export_integrity.hpp"
#include <cassert>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);std::string root=argv[1],a=root+"/settings.vls",b=root+"/servers.vlp";
    {std::ofstream f(a);f<<"abc";}
    {std::ofstream f(b);}
    std::vector<ExportFileDigest> rows,observed;
    assert(export_file_digests(root,{a,b},"",rows,true)&&rows.size()==2);
    assert(rows[0].relative=="servers.vlp"&&rows[0].bytes==0&&rows[0].sha256=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    assert(rows[1].relative=="settings.vls"&&rows[1].bytes==3&&rows[1].sha256=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    std::string encoded;assert(encode_export_digest_rows(rows,encoded));std::stringstream in(encoded);
    assert(decode_export_digest_rows(in,observed)&&match_export_file_digests(rows,observed,true));
    {std::ofstream f(a);f<<"xyz";}
    assert(export_file_digests(root,{a,b},"",observed,false)&&match_export_file_digests(rows,observed,false)&&!match_export_file_digests(rows,observed,true));
    assert(export_file_digests(root,{a,b},"",observed,true)&&!match_export_file_digests(rows,observed,true));
    assert(!export_file_digests(root,{a,a},"",observed,true));
    std::stringstream unsafe("1\n"+rows[0].sha256+"\t0\t../secret\nEND\n");assert(!decode_export_digest_rows(unsafe,observed));
    std::stringstream duplicate("2\n"+rows[0].sha256+"\t0\ta\n"+rows[0].sha256+"\t0\ta\nEND\n");assert(!decode_export_digest_rows(duplicate,observed));
    std::filesystem::create_symlink(a,root+"/link");assert(!export_file_digests(root,{root+"/link"},"",observed,true));
    // Large multiple mod artifacts are supported without reading them into RAM;
    // exact aggregate cap and overflow safe manifest rows are still enforced.
    std::vector<ExportFileDigest> large{{"packages/a.jar",std::string(64,'a'),192u*1024u*1024u},{"packages/b.jar",std::string(64,'b'),192u*1024u*1024u},{"packages/c.jar",std::string(64,'c'),128u*1024u*1024u}};
    assert(encode_export_digest_rows(large,encoded));std::stringstream large_record(encoded);
    assert(decode_export_digest_rows(large_record,observed)&&match_export_file_digests(large,observed,true));
    large.back().bytes+=9u*1024u*1024u;assert(!encode_export_digest_rows(large,encoded));
    puts("PASS SHA256 portable profile manifest exact empty/content hashes, malformed/traversal/duplicate/symlink/corruption refusal");
}
