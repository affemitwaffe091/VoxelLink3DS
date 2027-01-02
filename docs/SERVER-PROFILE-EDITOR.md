# Owner-local Java server profiles

VLP1 files remain readable. VLP2 adds one field per record: `unknown`
or `vanilla779`. The latter is an explicit per-profile assumption that
the selected ordinary Java server uses standard Vanilla 26.4.1 block
state and registry mappings. It is not demonstrated compatibility merely
because the status version/protocol matches; custom registries, modded
servers or incompatible data must be reported honestly. This setting
does not authenticate a user, grant server access, modify transport
permissions or initiate a connection. It is rejected for fixture/Bedrock
profiles; editing the address or port clears the assumption. The owner
chooses the profile and connection separately.

Local profile editor: create a bounded server-N label or edit the selected
normal Java profile; native keyboard A/address entry; X/touch explicit
mapping toggle, Y/touch save, B/touch cancel. A save is a local file
transaction only. Normal profile selection/connect stays separate. The
editor validates addresses, cannot accept credentials, and does not
communicate with external servers.

The local repository uses alternating VLPJ1 .a/.b generation records to
avoid replacing an existing FAT destination by rename. The old VLP1
file and latest valid journal slot remain untouched; invalid slots are
not silently overwritten. A physical SD qualification is still needed.
No account data is part of these records; never export private server
addresses to diagnostic traces, screenshots or remote messages.

Strict host tests cover legacy/VLP2 parse, local edit, explicit toggle,
endpoint changes, malformed fixture/Bedrock mapping, durable readback
and torn inactive slot retention. ARM compilation passed. The owner main
loop is responsible for menu routing and actual explicit login/connection.
