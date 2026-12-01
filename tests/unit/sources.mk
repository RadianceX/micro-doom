# Source lists for the host unit tests, taken from the firmware's engine.mk.

REPO := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)

include $(REPO)/engine/engine.mk

PLATFORM_SOURCES := $(sort $(wildcard $(REPO)/engine/platform/*.c))
ENGINE_FW_SOURCES := $(filter-out $(PLATFORM_SOURCES),$(abspath $(ENGINE_SOURCES)))
ENGINE_FW_INCLUDES := $(abspath $(ENGINE_INCLUDES))
ENGINE_FW_DEFINES := $(ENGINE_DEFINES)

# Everything the firmware links from engine/ (engine/src and engine/platform).
ENGINE_ALL := $(ENGINE_FW_SOURCES) $(PLATFORM_SOURCES)

# Sources a test binary links besides its own file, Unity and the host support
# code. Set SRC_test_<name> for each test; the default is nothing.

SRC_test_boot := $(ENGINE_ALL)
SRC_test_fixed_tables := $(REPO)/engine/src/m_fixed.c $(REPO)/engine/src/tables.c
SRC_test_bbox_misc := $(REPO)/engine/src/m_bbox.c $(REPO)/engine/src/m_misc.c $(REPO)/engine/platform/system.c
SRC_test_zone := $(REPO)/engine/src/z_zone.c $(REPO)/engine/platform/system.c $(REPO)/engine/src/m_argv.c
SRC_test_hash_prng := $(REPO)/engine/src/sha1.c $(REPO)/engine/src/aes_prng.c $(REPO)/engine/src/memio.c $(REPO)/engine/src/z_zone.c $(REPO)/engine/platform/system.c $(REPO)/engine/src/m_argv.c
SRC_test_wad := $(REPO)/engine/src/w_wad.c $(REPO)/engine/src/w_file.c $(REPO)/engine/platform/wad_file.c $(REPO)/engine/src/z_zone.c $(REPO)/engine/platform/system.c $(REPO)/engine/src/m_argv.c
SRC_test_cheat := $(REPO)/engine/src/m_cheat.c
SRC_test_modes := $(REPO)/engine/src/d_mode.c $(REPO)/engine/src/d_iwad.c $(REPO)/engine/src/d_event.c
SCENARIO := $(REPO)/tests/unit/support/scenario.c
SRC_test_scn_level := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_maps := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_menu := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_automap := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_cheats := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_flow := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_monsters := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_zoo := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_specials := $(ENGINE_ALL) $(SCENARIO)
SRC_test_scn_items := $(ENGINE_ALL) $(SCENARIO)
SRC_test_platform_input := $(ENGINE_ALL)
SRC_test_platform_system := $(ENGINE_ALL)
SRC_test_platform_sound := $(REPO)/engine/platform/sound_stub.c
SRC_test_platform_video := $(ENGINE_ALL) $(SCENARIO)

# Board port tests: the port's sources it exercises, plus the fakes behind the stand-in headers.
BOARD_FAKES := $(REPO)/tests/unit/board/fakes.c
BOARD_DIR := $(REPO)/doom-062/source
SRC_test_board_platform := $(BOARD_DIR)/platform.c $(BOARD_DIR)/main.c $(BOARD_FAKES)
SRC_test_board_input := $(BOARD_DIR)/input.c $(BOARD_FAKES)
SRC_test_board_debug_uart := $(BOARD_DIR)/debug_uart.c $(BOARD_FAKES)
SRC_test_board_storage := $(BOARD_DIR)/storage.c $(BOARD_FAKES)
SRC_test_board_display := $(BOARD_DIR)/display.c $(BOARD_FAKES)
SRC_test_scn_controls := $(ENGINE_ALL) $(SCENARIO)
