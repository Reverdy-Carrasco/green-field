/* Base 84: the rooms of two entries of the firmware's that the base stands on (form "jump", profiles/op1f-1.7.3.json,
 * group base): the tape list's new tape and its copy. The base puts the eight bytes of each entry here, and a jump back
 * behind them. The logic is in module/build_b84_map_whole.cpp. Its third place, 0x8fc22e44, needs no stub: the eight bytes
 * there hand the firmware's rename its second path and call it, with the first path, the good map's, still in R0, so the
 * compiled op1f_map_swap stands there and takes that path; the firmware reads no answer. Its fourth and fifth, 0x8fc221da and 0x8d4fb41a, need none
 * either: the eight bytes there are one call, with four arguments as the compiler hands them, and op1f_map_open takes its place.
 */
.section .bss
.balign 4
.global op1f_map_new_room
.type op1f_map_new_room, STT_OBJECT
op1f_map_new_room:
    .space 16
.size op1f_map_new_room, .-op1f_map_new_room

.global op1f_map_copy_room
.type op1f_map_copy_room, STT_OBJECT
op1f_map_copy_room:
    .space 16
.size op1f_map_copy_room, .-op1f_map_copy_room
