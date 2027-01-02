# 779 packet support audit (M8 v23, functional source 48490e7)

Factual packet names/IDs derived from the locally authorized official server packet report. This matrix describes application handling, not complete feature parity or actual physical qualification. Unlisted semantic handling is intentionally unsupported, never assumed implemented. Public identity authorization remains gated. The table is scoped to the sealed ordinary v23 candidate (host/ARM only; physically installed v22 remains separate). See the functional checkpoint for real official-server host witnesses.

## handshake serverbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | intention | status or authorized controlled fixture login |

## status clientbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | status_response | status JSON only |
| 1 | pong_response | not implemented / ignored |

## status serverbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | status_request | status request |
| 1 | ping_request | not implemented / ignored |

## login clientbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | login_disconnect | validated fixture session |
| 1 | key | synthetic fixture only (conditional crypto); public approval gated |
| 2 | login_finished | validated fixture session |
| 3 | setup_compression | validated fixture session |
| 4 | custom_query | negative/absent reply |
| 5 | cookie_request | negative/absent reply |
| 6 | apply_options | validated fixture session |

## login serverbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | hello | fixture session or negative reply |
| 1 | key | conditional synthetic key exchange only |
| 2 | custom_query_answer | fixture session or negative reply |
| 3 | login_acknowledged | fixture session or negative reply |
| 4 | cookie_response | fixture session or negative reply |
| 5 | options_applied | fixture session or negative reply |

## configuration clientbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | cookie_request | cookie absent/no storage |
| 1 | custom_payload | not implemented / ignored |
| 2 | disconnect | disconnect |
| 3 | finish_configuration | validated protocol/registry metadata |
| 4 | keep_alive | validated protocol/registry metadata |
| 5 | ping | validated protocol/registry metadata |
| 6 | reset_chat | not implemented / ignored |
| 7 | registry_data | validated protocol/registry metadata |
| 8 | resource_pack_pop | bounded offer/pop; explicit decline or local preview only; required unsupported |
| 9 | resource_pack_push | bounded offer/pop; explicit decline or local preview only; required unsupported |
| 10 | post_effects | not implemented / ignored |
| 11 | store_cookie | cookie absent/no storage |
| 12 | transfer | explicit unsupported, no action |
| 13 | update_enabled_features | validated protocol/registry metadata |
| 14 | update_tags | validated protocol/registry metadata |
| 15 | select_known_packs | validated protocol/registry metadata |
| 16 | custom_report_details | not implemented / ignored |
| 17 | server_links | not implemented / ignored |
| 18 | clear_dialog | not implemented / ignored |
| 19 | show_dialog | not implemented / ignored |
| 20 | code_of_conduct | explicit unsupported, no action |
| 21 | commands | not implemented / ignored |

## configuration serverbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | client_information | bounded protocol/negative pack or cookie response |
| 1 | cookie_response | bounded protocol/negative pack or cookie response |
| 2 | custom_payload | bounded protocol/negative pack or cookie response |
| 3 | finish_configuration | bounded protocol/negative pack or cookie response |
| 4 | keep_alive | bounded protocol/negative pack or cookie response |
| 5 | pong | bounded protocol/negative pack or cookie response |
| 6 | resource_pack | bounded protocol/negative pack or cookie response |
| 7 | select_known_packs | bounded protocol/negative pack or cookie response |
| 8 | custom_click_action | not implemented / ignored |
| 9 | accept_code_of_conduct | not implemented / ignored |

## play clientbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | bundle_delimiter | delimiter validated; no atomic bundle semantics |
| 1 | add_entity | bounded gameplay subset; see feature notes |
| 2 | add_entity_motion | bounded gameplay subset; see feature notes |
| 3 | animate | bounded observed animation metadata |
| 4 | award_stats | not implemented / ignored |
| 5 | block_changed_ack | bounded gameplay subset; see feature notes |
| 6 | block_destruction | not implemented / ignored |
| 7 | block_entity_data | world/lifecycle validated |
| 8 | block_event | bounded observed block event; loaded sections only, no mutation |
| 9 | block_update | world/lifecycle validated |
| 10 | boss_event | not implemented / ignored |
| 11 | change_difficulty | authoritative metadata; not all effects rendered |
| 12 | chunk_batch_finished | world/lifecycle validated |
| 13 | chunk_batch_start | not implemented / ignored |
| 14 | chunks_biomes | world/lifecycle validated |
| 15 | clear_titles | not implemented / ignored |
| 16 | command_suggestions | not implemented / ignored |
| 17 | commands | not implemented / ignored |
| 18 | container_close | bounded gameplay subset; see feature notes |
| 19 | container_set_content | bounded gameplay subset; see feature notes |
| 20 | container_set_data | bounded gameplay subset; see feature notes |
| 21 | container_set_slot | bounded gameplay subset; see feature notes |
| 22 | cookie_request | cookie absent/no storage |
| 23 | cooldown | not implemented / ignored |
| 24 | custom_chat_completions | not implemented / ignored |
| 25 | custom_payload | not implemented / ignored |
| 26 | damage_event | bounded gameplay subset; see feature notes |
| 27 | debug/block_value | not implemented / ignored |
| 28 | debug/chunk_value | not implemented / ignored |
| 29 | debug/entity_value | not implemented / ignored |
| 30 | debug/event | not implemented / ignored |
| 31 | debug_sample | not implemented / ignored |
| 32 | delete_chat | not implemented / ignored |
| 33 | disconnect | disconnect |
| 34 | disguised_chat | not implemented / ignored |
| 35 | entity_event | bounded use-completion/equipment-break observation |
| 36 | entity_position_sync | bounded gameplay subset; see feature notes |
| 37 | explode | not implemented / ignored |
| 38 | add_transient_block | not implemented / ignored |
| 39 | forget_level_chunk | world/lifecycle validated |
| 40 | game_event | authoritative metadata; not all effects rendered |
| 41 | game_rule_values | authoritative metadata; not all effects rendered |
| 42 | game_test_highlight_pos | not implemented / ignored |
| 43 | mount_screen_open | not implemented / ignored |
| 44 | hurt_animation | bounded observed hurt metadata |
| 45 | initialize_border | authoritative metadata; not all effects rendered |
| 46 | keep_alive | keepalive/ping response |
| 47 | level_chunk_with_light | world/lifecycle validated |
| 48 | level_event | not implemented / ignored |
| 49 | level_particles | not implemented / ignored |
| 50 | light_update | world/lifecycle validated |
| 51 | login | world/lifecycle validated |
| 52 | low_disk_space_warning | not implemented / ignored |
| 53 | map_item_data | not implemented / ignored |
| 54 | merchant_offers | bounded real offer/cost/uses metadata and reviewed simple trades |
| 55 | move_entity_pos | bounded gameplay subset; see feature notes |
| 56 | move_entity_pos_rot | bounded gameplay subset; see feature notes |
| 57 | move_minecart_along_track | not implemented / ignored |
| 58 | move_entity_rot | bounded gameplay subset; see feature notes |
| 59 | move_vehicle | not implemented / ignored |
| 60 | open_book | not implemented / ignored |
| 61 | open_screen | bounded gameplay subset; see feature notes |
| 62 | open_sign_editor | not implemented / ignored |
| 63 | ping | keepalive/ping response |
| 64 | pong_response | not implemented / ignored |
| 65 | place_ghost_recipe | not implemented / ignored |
| 66 | player_abilities | bounded gameplay subset; see feature notes |
| 67 | player_chat | not implemented / ignored |
| 68 | player_combat_end | not implemented / ignored |
| 69 | player_combat_enter | not implemented / ignored |
| 70 | player_combat_kill | not implemented / ignored |
| 71 | player_info_remove | not implemented / ignored |
| 72 | player_info_update | not implemented / ignored |
| 73 | player_look_at | not implemented / ignored |
| 74 | player_position | world/lifecycle validated |
| 75 | player_rotation | not implemented / ignored |
| 76 | recipe_book_add | not implemented / ignored |
| 77 | recipe_book_remove | not implemented / ignored |
| 78 | recipe_book_settings | not implemented / ignored |
| 79 | remove_entities | bounded gameplay subset; see feature notes |
| 80 | remove_mob_effect | bounded gameplay subset; see feature notes |
| 81 | reset_score | not implemented / ignored |
| 82 | resource_pack_pop | bounded offer/pop; explicit decline or local preview only; required unsupported |
| 83 | resource_pack_push | bounded offer/pop; explicit decline or local preview only; required unsupported |
| 84 | post_effects | not implemented / ignored |
| 85 | respawn | world/lifecycle validated |
| 86 | rotate_head | bounded gameplay subset; see feature notes |
| 87 | section_blocks_update | world/lifecycle validated |
| 88 | select_advancements_tab | not implemented / ignored |
| 89 | server_data | not implemented / ignored |
| 90 | set_action_bar_text | not implemented / ignored |
| 91 | set_border_center | authoritative metadata; not all effects rendered |
| 92 | set_border_lerp_size | authoritative metadata; not all effects rendered |
| 93 | set_border_size | authoritative metadata; not all effects rendered |
| 94 | set_border_warning_delay | authoritative metadata; not all effects rendered |
| 95 | set_border_warning_distance | authoritative metadata; not all effects rendered |
| 96 | set_camera | not implemented / ignored |
| 97 | set_chunk_cache_center | authoritative metadata; not all effects rendered |
| 98 | set_chunk_cache_radius | authoritative metadata; not all effects rendered |
| 99 | set_cursor_item | bounded gameplay subset; see feature notes |
| 100 | set_default_spawn_position | authoritative metadata; not all effects rendered |
| 101 | set_display_objective | not implemented / ignored |
| 102 | set_entity_data | bounded gameplay subset; see feature notes |
| 103 | set_entity_link | not implemented / ignored |
| 104 | set_entity_motion | bounded gameplay subset; see feature notes |
| 105 | set_equipment | bounded gameplay subset; see feature notes |
| 106 | set_experience | bounded gameplay subset; see feature notes |
| 107 | set_health | bounded gameplay subset; see feature notes |
| 108 | set_held_slot | bounded gameplay subset; see feature notes |
| 109 | set_objective | not implemented / ignored |
| 110 | set_passengers | not implemented / ignored |
| 111 | set_player_inventory | bounded gameplay subset; see feature notes |
| 112 | set_player_team | not implemented / ignored |
| 113 | set_score | not implemented / ignored |
| 114 | set_simulation_distance | authoritative metadata; not all effects rendered |
| 115 | set_subtitle_text | not implemented / ignored |
| 116 | set_time | authoritative metadata; not all effects rendered |
| 117 | set_title_text | not implemented / ignored |
| 118 | set_titles_animation | not implemented / ignored |
| 119 | sound_entity | bounded decode; native audio held (no playback) |
| 120 | sound | bounded decode; native audio held (no playback) |
| 121 | start_configuration | world/lifecycle validated |
| 122 | stop_sound | bounded stop decode; native audio held |
| 123 | store_cookie | cookie absent/no storage |
| 124 | swing_animation | not implemented / ignored |
| 125 | system_chat | bounded gameplay subset; see feature notes |
| 126 | tab_list | not implemented / ignored |
| 127 | tag_query | not implemented / ignored |
| 128 | take_item_entity | bounded gameplay subset; see feature notes |
| 129 | teleport_entity | bounded gameplay subset; see feature notes |
| 130 | test_instance_block_status | not implemented / ignored |
| 131 | ticking_state | authoritative metadata; not all effects rendered |
| 132 | ticking_step | authoritative metadata; not all effects rendered |
| 133 | transfer | explicit unsupported, no transfer |
| 134 | update_advancements | not implemented / ignored |
| 135 | update_attributes | bounded gameplay subset; see feature notes |
| 136 | update_mob_effect | bounded gameplay subset; see feature notes |
| 137 | update_recipes | bounded property sets and selectable stonecutting recipes |
| 138 | update_tags | world/lifecycle validated |
| 139 | projectile_power | bounded observed acceleration metadata |
| 140 | custom_report_details | not implemented / ignored |
| 141 | server_links | not implemented / ignored |
| 142 | waypoint | not implemented / ignored |
| 143 | clear_dialog | not implemented / ignored |
| 144 | show_dialog | not implemented / ignored |

## play serverbound

| ID | Name | Current handling |
|---:|---|---|
| 0 | accept_teleportation | bounded protocol/gameplay subset; user intent required for actions |
| 1 | attack | bounded protocol/gameplay subset; user intent required for actions |
| 2 | block_entity_tag_query | not implemented / ignored |
| 3 | bundle_item_selected | not implemented / ignored |
| 4 | change_difficulty | not implemented / ignored |
| 5 | change_game_mode | not implemented / ignored |
| 6 | chat_ack | not implemented / ignored |
| 7 | chat_command | not implemented / ignored |
| 8 | chat_command_signed | not implemented / ignored |
| 9 | chat | explicit controlled synthetic fixture only; signed public chat unsupported |
| 10 | chat_session_update | not implemented / ignored |
| 11 | chunk_batch_received | bounded protocol/gameplay subset; user intent required for actions |
| 12 | client_command | bounded protocol/gameplay subset; user intent required for actions |
| 13 | client_tick_end | bounded protocol/gameplay subset; user intent required for actions |
| 14 | client_information | not implemented / ignored |
| 15 | command_suggestion | not implemented / ignored |
| 16 | configuration_acknowledged | bounded protocol/gameplay subset; user intent required for actions |
| 17 | container_button_click | explicit reviewed stonecutter/enchant option |
| 18 | container_click | bounded protocol/gameplay subset; user intent required for actions |
| 19 | container_close | bounded protocol/gameplay subset; user intent required for actions |
| 20 | container_slot_state_changed | not implemented / ignored |
| 21 | cookie_response | bounded protocol/gameplay subset; user intent required for actions |
| 22 | custom_payload | not implemented / ignored |
| 23 | debug_subscription_request | not implemented / ignored |
| 24 | edit_book | not implemented / ignored |
| 25 | entity_tag_query | not implemented / ignored |
| 26 | interact | bounded protocol/gameplay subset; user intent required for actions |
| 27 | jigsaw_generate | not implemented / ignored |
| 28 | keep_alive | bounded protocol/gameplay subset; user intent required for actions |
| 29 | lock_difficulty | not implemented / ignored |
| 30 | move_player_pos | not implemented / ignored |
| 31 | move_player_pos_rot | bounded protocol/gameplay subset; user intent required for actions |
| 32 | move_player_rot | not implemented / ignored |
| 33 | move_player_status_only | not implemented / ignored |
| 34 | move_vehicle | not implemented / ignored |
| 35 | paddle_boat | not implemented / ignored |
| 36 | pick_item_from_block | not implemented / ignored |
| 37 | pick_item_from_entity | not implemented / ignored |
| 38 | ping_request | not implemented / ignored |
| 39 | place_recipe | not implemented / ignored |
| 40 | player_abilities | not implemented / ignored |
| 41 | player_action | bounded protocol/gameplay subset; user intent required for actions |
| 42 | player_command | not implemented / ignored |
| 43 | player_input | bounded protocol/gameplay subset; user intent required for actions |
| 44 | player_loaded | bounded protocol/gameplay subset; user intent required for actions |
| 45 | pong | bounded protocol/gameplay subset; user intent required for actions |
| 46 | punch | bounded protocol/gameplay subset; user intent required for actions |
| 47 | recipe_book_change_settings | not implemented / ignored |
| 48 | recipe_book_seen_recipe | not implemented / ignored |
| 49 | rename_item | explicit supported literal anvil name |
| 50 | resource_pack | bounded protocol/gameplay subset; user intent required for actions |
| 51 | seen_advancements | not implemented / ignored |
| 52 | select_trade | explicit reviewed merchant selection |
| 53 | set_beacon | not implemented / ignored |
| 54 | set_carried_item | bounded protocol/gameplay subset; user intent required for actions |
| 55 | set_command_block | not implemented / ignored |
| 56 | set_command_minecart | not implemented / ignored |
| 57 | set_creative_mode_slot | not implemented / ignored |
| 58 | set_game_rule | not implemented / ignored |
| 59 | set_jigsaw_block | not implemented / ignored |
| 60 | set_structure_block | not implemented / ignored |
| 61 | set_test_block | not implemented / ignored |
| 62 | sign_update | not implemented / ignored |
| 63 | spectator_action | not implemented / ignored |
| 64 | teleport_to_entity | not implemented / ignored |
| 65 | test_instance_block_action | not implemented / ignored |
| 66 | use_item_on | bounded protocol/gameplay subset; user intent required for actions |
| 67 | use_item | bounded protocol/gameplay subset; user intent required for actions |
| 68 | custom_click_action | not implemented / ignored |
