#!/usr/bin/env python3
"""Create separate exact private 1.1 reference runtime without touching 1.0 world/profile."""
import argparse,pathlib,json,hashlib
p=argparse.ArgumentParser();p.add_argument('reference',type=pathlib.Path);a=p.parse_args();ref=a.reference.resolve();prior=ref/'runtime';next=ref/'runtime-next';assert not next.exists();assert (prior/'fabric-server-launch.jar').is_file() and (prior/'server.jar').is_file() and (prior/'libraries').is_dir();next.mkdir();(next/'mods').mkdir();
# Exact original official binary inputs are reused via links. No account data,
# world, player cache, operator list or server properties copied.
for name in ('fabric-server-launch.jar','server.jar','libraries'):(next/name).symlink_to((prior/name).resolve())
remap='.fabric/remappedJars/minecraft-1.21.1-0.15.11/server-intermediary.jar';target=next/remap;target.parent.mkdir(parents=True);target.symlink_to((prior/remap).resolve());
api=ref/'artifacts/fabric-api-0.116.19+1.21.1.jar';(next/'mods'/api.name).symlink_to(api)
(next/'eula.txt').write_text('eula=true\n');(next/'server.properties').write_text('server-ip=127.0.0.1\nserver-port=25590\nonline-mode=true\nenforce-secure-profile=true\nlevel-name=reference-world-next\nlevel-seed=624313\nview-distance=3\nsimulation-distance=3\nspawn-protection=16\nenable-query=false\nenable-rcon=false\nmax-players=1\n');print(next)
