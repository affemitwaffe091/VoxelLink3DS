#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host
${CXX:-g++} -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude tests/gameplay_session_test.cpp source/client_session.cpp source/vanilla_registry_names.cpp source/block_entity_visuals.cpp source/sign_editor_779.cpp source/map_data_779.cpp source/sound_events.cpp source/section_lighting.cpp source/app_endpoint.cpp source/mc_protocol.cpp source/resource_pack_stack.cpp source/resource_pack_local.cpp source/wire.cpp source/world.cpp source/gameplay.cpp source/gameplay_wire.cpp source/gameplay_controls.cpp source/gameplay_ui.cpp source/mods.cpp -lz -lcrypto -pthread -o build/host/gameplay_session
PYTHONDONTWRITEBYTECODE=1 python3 tests/gameplay_session_fixture.py build/host/gameplay_session
