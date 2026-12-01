# Engine build configuration shared by every target.
#
# A board application Makefile includes this file and builds with ENGINE_SOURCES,
# ENGINE_INCLUDES and ENGINE_DEFINES. ENGINE_SOURCES covers both the Doom engine
# (src/) and the board-independent glue (platform/). The defines select the
# rp2040-doom low-memory code paths; a board with more memory can override
# individual ones.

ENGINE_DIR:=$(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST))))
DOOM_SRC=$(ENGINE_DIR)/src

DOOM_COMMON=$(addprefix $(DOOM_SRC)/, \
	aes_prng.c d_event.c d_iwad.c d_loop.c d_mode.c deh_str.c gusconf.c \
	m_argv.c m_bbox.c m_cheat.c m_config.c m_controls.c m_fixed.c \
	m_misc.c net_client.c sha1.c memio.c tables.c v_video.c w_checksum.c \
	w_main.c w_wad.c w_file.c z_zone.c i_sound.c)
DOOM_CORE=$(filter-out $(DOOM_SRC)/doom/p_saveg.c,$(wildcard $(DOOM_SRC)/doom/*.c))
ENGINE_SOURCES=$(DOOM_COMMON) \
	$(DOOM_CORE) \
	$(addprefix $(DOOM_SRC)/, pd_render.cpp deh_io.c deh_main.c deh_mapping.c deh_text.c \
		tiny_huff.c image_decoder.c) \
	$(wildcard $(ENGINE_DIR)/platform/*.c)

# Default game image (shareware episode) linked by every board app.
ENGINE_WHX=$(ENGINE_DIR)/data/doom1.whx

ENGINE_INCLUDES=$(ENGINE_DIR)/include $(ENGINE_DIR)/compat \
	$(DOOM_SRC) $(DOOM_SRC)/doom

ENGINE_DEFINES=DOOM_ONLY=1 DOOM_SMALL=1 DOOM_CONST=1 DOOM_TINY=1 MICRO_DOOM=1 \
	DEMO1_ONLY=1 FIXED_SCREENWIDTH=1 USE_FLAT_MAX_256=1 \
	USE_SINGLE_IWAD=1 SHRINK_MOBJ=1 USE_RAW_MAPNODE=1 \
	USE_RAW_MAPVERTEX=1 USE_RAW_MAPSEG=1 USE_RAW_MAPLINEDEF=1 \
	USE_RAW_MAPTHING=1 USE_INDEX_LINEBUFFER=1 NO_Z_ZONE_ID=1 \
	USE_THINKER_POOL=1 NO_INTERCEPTS_OVERRUN=1 USE_LIGHTMAP_INDEXES=1 \
	Z_MALOOC_EXTRA_DATA=1 \
	NO_DRAW_MID=1 NO_DRAW_TOP=1 NO_DRAW_BOTTOM=1 NO_DRAW_MASKED=1 \
	NO_DRAW_SKY=1 NO_DRAW_SPRITES=1 NO_DRAW_PSPRITES=1 \
	NO_VISPLANE_GUTS=1 NO_VISPLANE_CACHES=1 NO_DRAWSEGS=1 \
	NO_VISSPRITES=1 NO_MASKED_FLOOR_CLIP=1 \
	PD_DRAW_COLUMNS=1 PD_DRAW_MARKERS=1 PD_DRAW_PLANES=1 \
	PD_SCALE_SORT=1 PD_CLIP_WALLS=1 PD_QUANTIZE=1 PD_SANITY=1 \
	PD_COLUMNS=1 PICO_NO_RENDER_STATS=1 NO_USE_DS_COLORMAP=1 \
	NO_USE_DC_COLORMAP=1 USE_CORE1_FOR_REGULAR=0 \
	NO_USE_ZLIGHT=1 MERGE_DISTSCALE0_INTO_VIEWCOSSINANGLE=1 \
	USE_MEMMAP_ONLY=1 USE_MEMORY_WAD=1 USE_WHD=1 WHD_SUPER_TINY=1 \
	NO_USE_CHECKSUM=1 NO_USE_RELOAD=1 NO_USE_DEH=1 \
	NO_USE_NET=1 NO_USE_JOYSTICK=1 NO_USE_MUSIC_PACKS=1 \
	NO_USE_TIMIDITY=1 NO_USE_GUS=1 NO_USE_LIBSAMPLERATE=1 \
	NO_USE_WIPE=1 NO_USE_LOADING_DISK=1 NO_USE_ARGS=1 PICO_NO_TIMING_DEMO=1 \
	NO_RDRAW=1 \
	NO_USE_SAVE=1 NO_USE_LOAD=1 NO_USE_SAVE_CONFIG=1 NO_USE_EXIT=1 \
	USE_CONST_SFX=1 USE_CONST_MUSIC=1 NO_DEMO_RECORDING=1 \
	NO_USE_ENDDOOM=1 PICO_ON_DEVICE=0 PICO_BUILD=0 \
	NO_IERROR=0 USE_ZONE_FOR_MALLOC=0 NO_SCREENSHOT=1 \
	NO_USE_FINALE_CAST=1 NO_USE_FINALE_BUNNY=1 NO_FILE_ACCESS=1 \
	NO_USE_BOUND_CONFIG=1 PICO_DOOM=1
