#!/usr/bin/env python3
"""Regenerate the packed factual runtime table source (no original assets).

Supply a directory containing the previously independently reviewed exact
tables listed below. No automatic download, game code, audio or texture input.
Produces a new source file, never overwrites an existing file.
"""
import argparse,hashlib,pathlib,zlib
TABLES = [('reviewed-local.vcs', 303900, '74875ed58f039b9606a0008920d1e17f9ffad17ae3e6bb65b8eb98f950c1401d'), ('mining-local.vmi', 39772, '86dfdc5c62f036e502bf892b75ac3fb443c85dde2b87fe08fdc6a844786ea2a2'), ('tool-mining-local.vmt', 544406, '1afd2c4545c7fc1dc39bf187e5edad607a18c382db315cc01f95dbe9234bfa5e'), ('stack-limits-local.vsl', 10160, '7ed43be1eb5413336b03d49b2250af565eac5d34ca84b707052fb1c586a47df3'), ('grid-craft-expanded-local.vcp', 1556, 'f9c148b174c361552aa59c45590bac96677c0c71a065f62f5e595d28d5ff04c1'), ('table-craft-remainders-local.vct', 3804, '1b4cfa91d290b5e73a8c7eab7155445ecec00da237002819044566a4b33df501'), ('brew-furnace-rules-local.vfm', 164, '9638a64f9297dc25b7d65b38d849014b2a76050cf62074612ad589b04c2ae78d'), ('potion-hashes-local.vph', 428, 'd7b978dbb0109c8bafb524585780efef61db653403ca589a48bb4a5005de8a9f'), ('smithing-rules-local.vsm', 188, 'a52ad89fec5a76b343ccc2e7d7ce3a23e0031a4b755506a8fd0bf37e4d4552de'), ('enchant-rules-local.vet', 352, '5a65b1cfa5ce1bbfd51e23647f72abd103f908dc92af1f2dcc652612f7c1fb46'), ('anvil-repair-local.vra', 3104, '2f2e9f7ca65ae991ad1c2b95aec537f3fcedad2821693500a5d02b337648cf7b'), ('player-transfer-local.vit', 6448, '4d2284f643a0e858cecd3de41ee7c8ef1a26c80dd956671d557a6584f487934f'), ('official-state-emission-779.vle', 37852, 'e5f1fda4d55748c1fe31d871b7260621c67d3754d70f720e3207e0120f0283e7'), ('m8-fluid-slabs.vfl', 37852, '49f618f25069ea648dde526e0c8dd4ac27cfca64b788f26d30cf0ae22faee3a1'), ('vanilla-779.vfl', 37852, 'df87b820c2f0584f2a2e131adbe81cb08bafa90b1a9166551a62473651c3f762'), ('vanilla-779-v2.vbt', 4314, 'a8df2ffc6cfb6565eef302dd4325526fb013ed2f05df696fe8305ab9360820fc'), ('vanilla-779-types.vrs', 10081, 'f6e41fcdf05837740ee892bef9149ab4cc582b0af6dc251bc1f40680d1bb2b12'), ('vanilla-779.vse', 303, 'd38fbf1be7f7b651d81928ed086190200b5671476575b21bc97a954f0e434993'), ('recipe-catalog-local.vrc', 34876, 'fe7008eb311db723a1ebc99e6329a2cc92c35cc986b2c40763f6154856726b54'), ('tool-mining-full.vmt', 92482, '95f115004b3f3aa2e89388a1ffa46fce58e8a4426e99347bfb5bc06fe9ec8a10'), ('collision-full.vcs', 161280, '9cccbaf071fcd845ef08df7f7fb18291feee795e6486dfd748182e946f11941b'), ('tool-mining-dynamic.vmt', 110306, '2b818c0fffc01b75012bf05faa7261f7243522647619056b8a298ba8642404f0')]
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("facts",type=pathlib.Path)
    parser.add_argument("output",type=pathlib.Path)
    a=parser.parse_args()
    out=["// Independently derived factual 779 protocol/gameplay tables. No textures, sounds, game code,\n// raw resource files, auth material or executable game content. Zlib-compressed local table records.\n"]
    entries=[]
    for i,(name,length,sha) in enumerate(TABLES):
        path=a.facts/name
        if not path.is_file() or path.is_symlink() or path.stat().st_size!=length:raise SystemExit(name+" length/type mismatch")
        b=path.read_bytes()
        if hashlib.sha256(b).hexdigest()!=sha:raise SystemExit(name+" digest mismatch")
        v=zlib.compress(b,9)
        out.append("static constexpr uint8_t facts%d[]={\n"%i+"\n".join(",".join("0x%02x"%x for x in v[j:j+32])+"," for j in range(0,len(v),32))+"\n};\n")
        entries.append('{"%s",%d,"%s",facts%d,sizeof(facts%d)},\n'%(name,length,sha,i,i))
    out.append("static constexpr FactTable fact_tables[]={\n"+"".join(entries)+"};\n")
    with a.output.open("x") as f:f.write("".join(out))
if __name__=="__main__":main()
