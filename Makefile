#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

#---------------------------------------------------------------------------------
# TARGET is the name of the output
# BUILD is the directory where object files & intermediate files will be placed
# SOURCES is a list of directories containing source code
# DATA is a list of directories containing data files
# INCLUDES is a list of directories containing header files
# GRAPHICS is a list of directories containing graphics files
# GFXBUILD is the directory where converted graphics files will be placed
#   If set to $(BUILD), it will statically link in the converted
#   files as if they were data files.
#
# NO_SMDH: if set to anything, no SMDH file is generated.
# ROMFS is the directory which contains the RomFS, relative to the Makefile (Optional)
# APP_TITLE is the name of the app stored in the SMDH file (Optional)
# APP_DESCRIPTION is the description of the app stored in the SMDH file (Optional)
# APP_AUTHOR is the author of the app stored in the SMDH file (Optional)
# ICON is the filename of the icon (.png), relative to the project folder.
#   If not set, it attempts to use one of the following (in this order):
#     - <Project name>.png
#     - icon.png
#     - <libctru folder>/default_icon.png
#---------------------------------------------------------------------------------
TARGET		:=	$(notdir $(CURDIR))
BUILD		:=	build
SOURCES		:=	source source/system source/system/util source/system/draw
DATA		:=	data
INCLUDES	:=	include library/include
GRAPHICS	:=	gfx
ROMFS		:=	romfs
GFXBUILD	:=	$(ROMFS)/gfx
#---------------------------------------------------------------------------------
APP_VER				:= 1152
APP_TITLE			:= Video player for 3DS
APP_DESCRIPTION		:= Video player for 3DS v1.8.0
APP_AUTHOR			:= Core_2_Extreme
PRODUCT_CODE		:= CTR-Vid
UNIQUE_ID			:= 0xEC600

BANNER_AUDIO		:= resource/banner.wav
BANNER_IMAGE		:= resource/banner.png
ICON				:= resource/icon.png
RSF_PATH			:= resource/app.rsf
RSF_HIGH_RAM_PATH	:= resource/app_high_ram.rsf

#---------------------------------------------------------------------------------
#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH		:= -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=cp15

#We don't use :
#-Wfloat-equal -Wunsuffixed-float-constants -Wpacked -Wpadded -Waggregate-return -Wdate-time -Wconversion -Wcast-align
#-Wbad-function-cast -Wtraditional -Wstrict-overflow=5 -Wuseless-cast -Wformat-nonliteral
CFLAGS		:= -Wall -Wextra -Wpedantic -g -O3 -mword-relocations -fomit-frame-pointer -ffunction-sections -fdata-sections $(ARCH) $(INCLUDE) -D__3DS__
CFLAGS		+= -Wformat=2 -Wformat-overflow=2 -Wformat-signedness -Wnull-dereference -Winit-self -Wimplicit-fallthrough=3 -Wshift-overflow=2
CFLAGS		+= -Wunused-const-variable=2 -Wuse-after-free=3 -Wuninitialized -Wstrict-aliasing=3 -Wstring-compare -Wstringop-overflow=4
CFLAGS		+= -Walloca -Warith-conversion -Warray-bounds=2 -Wbidi-chars=any -Wduplicated-cond -Wtrampolines -Wshadow -Wundef -Wunused-macros
CFLAGS		+= -Wwrite-strings -Wdangling-else -Wdangling-pointer=2 -Wflex-array-member-not-at-end -Wlogical-op -Winvalid-utf8
CFLAGS		+= -Wdouble-promotion -Wdisabled-optimization -Winline -Winvalid-pch -Wredundant-decls -Wcast-qual -Wduplicated-branches
CFLAGS		+= -Walloc-zero -Wformat-truncation=1 -Wstack-usage=16384 -Wno-format-nonliteral

CXXFLAGS	:= $(CFLAGS) -fno-rtti -fno-exceptions -std=c++11

#C only flags.
#-U__STRICT_ANSI__ is needed for citro2d.
CFLAGS		+= -U__STRICT_ANSI__ -std=c99
CFLAGS		+= -Wjump-misses-init -Wstrict-prototypes -Wnested-externs -Wmissing-prototypes -Wmissing-variable-declarations

#Libavutil uses `[[]]` and `#pragma GCC diagnostic ignored` doesn't work for some reasons, so we must put it here.
CFLAGS		+= -Wno-c11-c23-compat

ASFLAGS		:= $(ARCH)
LDFLAGS		= -specs=3dsx.specs $(ARCH) -Wl,-Map,$(notdir $*.map) -z noexecstack

#Wrap everything.
#Allocator related.
LDFLAGS		+= -Wl,--wrap,malloc,--wrap,calloc,--wrap,realloc,--wrap,free,--wrap,_free_r,--wrap,memalign,--wrap,linearAlloc
LDFLAGS		+= -Wl,--wrap,linearMemAlign,--wrap,linearRealloc,--wrap,linearGetSize,--wrap,linearFree,--wrap,linearSpaceFree
#CPU usage monitor related.
LDFLAGS		+= -Wl,--wrap,APT_GetAppCpuTimeLimit,--wrap,APT_SetAppCpuTimeLimit
#NVS usage monitor related.
LDFLAGS		+= -Wl,--wrap,FSUSER_CreateFile,--wrap,FSUSER_CreateDirectory,--wrap,FSUSER_OpenFile,--wrap,FSUSER_OpenFileDirectly
LDFLAGS		+= -Wl,--wrap,FSUSER_OpenDirectory,--wrap,FSUSER_OpenArchive,--wrap,FSFILE_OpenSubFile,--wrap,FSUSER_RenameFile
LDFLAGS		+= -Wl,--wrap,FSUSER_RenameDirectory,--wrap,FSUSER_DeleteFile,--wrap,FSUSER_DeleteDirectory,--wrap,FSUSER_DeleteDirectoryRecursively
LDFLAGS		+= -Wl,--wrap,FSFILE_Read,--wrap,FSDIR_Read,--wrap,FSFILE_Write,--wrap,FSFILE_GetSize,--wrap,FSFILE_SetSize
LDFLAGS		+= -Wl,--wrap,FSFILE_GetAttributes,--wrap,FSFILE_SetAttributes,--wrap,FSFILE_SetPriority,--wrap,FSFILE_GetPriority
LDFLAGS		+= -Wl,--wrap,FSFILE_Flush,--wrap,FSUSER_CloseArchive,--wrap,FSFILE_Close,--wrap,FSDIR_Close
#pthread related.
LDFLAGS		+= -Wl,--wrap,pthread_mutex_init,--wrap,pthread_mutex_lock,--wrap,pthread_mutex_unlock,--wrap,pthread_mutex_destroy
LDFLAGS		+= -Wl,--wrap,pthread_once,--wrap,pthread_cond_init,--wrap,pthread_cond_wait,--wrap,pthread_cond_timedwait
LDFLAGS		+= -Wl,--wrap,pthread_cond_signal,--wrap,pthread_cond_broadcast,--wrap,pthread_cond_destroy,--wrap,pthread_create
LDFLAGS		+= -Wl,--wrap,pthread_join,--wrap,pthread_attr_init,--wrap,pthread_attr_destroy,--wrap,pthread_attr_setstacksize
#OpenSSL related.
LDFLAGS		+= -Wl,--wrap,ossl_pool_acquire_entropy

#Ugly hack to disable decoders/encoders without rebuilding FFmpeg.
#Final binary will be smaller thanks to ld and it's very easy to undo☢️.
LDFLAGS		+= -Wl,-u,ff_anull_decoder -Wl,-u,ff_vnull_decoder -Wl,-u,ff_anull_encoder -Wl,-u,ff_vnull_encoder

#Decoders.
#nm -S --defined-only library/lib/libavcodec.a | grep "R ff_.*_decoder$"
UNDEF_A_DEC ?=
#UNDEF_A_DEC += ff_aac_decoder ff_ac3_decoder ff_dvdsub_decoder ff_flac_decoder ff_mp1_decoder
#UNDEF_A_DEC += ff_mp2_decoder ff_mp3_decoder ff_opus_decoder ff_sbc_decoder ff_vorbis_decoder
#UNDEF_A_DEC += ff_adpcm_4xm_decoder ff_adpcm_afc_decoder ff_adpcm_agm_decoder ff_adpcm_aica_decoder ff_adpcm_argo_decoder ff_adpcm_circus_decoder ff_adpcm_ct_decoder ff_adpcm_dtk_decoder ff_adpcm_ea_decoder ff_adpcm_ea_maxis_xa_decoder ff_adpcm_ea_r1_decoder ff_adpcm_ea_r2_decoder ff_adpcm_ea_r3_decoder ff_adpcm_ea_xas_decoder ff_adpcm_ima_acorn_decoder ff_adpcm_ima_alp_decoder ff_adpcm_ima_amv_decoder ff_adpcm_ima_apc_decoder ff_adpcm_ima_apm_decoder ff_adpcm_ima_citrix_decoder ff_adpcm_ima_cunning_decoder ff_adpcm_ima_dat4_decoder ff_adpcm_ima_dk3_decoder ff_adpcm_ima_dk4_decoder ff_adpcm_ima_ea_eacs_decoder ff_adpcm_ima_ea_sead_decoder ff_adpcm_ima_escape_decoder ff_adpcm_ima_hvqm2_decoder ff_adpcm_ima_hvqm4_decoder ff_adpcm_ima_iss_decoder ff_adpcm_ima_magix_decoder ff_adpcm_ima_moflex_decoder ff_adpcm_ima_mtf_decoder ff_adpcm_ima_oki_decoder ff_adpcm_ima_pda_decoder ff_adpcm_ima_qt_decoder ff_adpcm_ima_rad_decoder ff_adpcm_ima_smjpeg_decoder ff_adpcm_ima_ssi_decoder ff_adpcm_ima_wav_decoder ff_adpcm_ima_ws_decoder ff_adpcm_ima_xbox_decoder ff_adpcm_ms_decoder ff_adpcm_mtaf_decoder ff_adpcm_n64_decoder ff_adpcm_psxc_decoder ff_adpcm_psx_decoder ff_adpcm_rhetorex_decoder ff_adpcm_sanyo_decoder ff_adpcm_sbpro_2_decoder ff_adpcm_sbpro_3_decoder ff_adpcm_sbpro_4_decoder ff_adpcm_swf_decoder ff_adpcm_thp_decoder ff_adpcm_thp_le_decoder ff_adpcm_xa_decoder ff_adpcm_xmd_decoder ff_adpcm_yamaha_decoder ff_adpcm_zork_decoder ff_adpcm_adx_decoder ff_adpcm_vima_decoder ff_adpcm_g722_decoder ff_adpcm_g726_decoder ff_adpcm_g726le_decoder
#UNDEF_A_DEC += ff_cbd2_dpcm_decoder ff_derf_dpcm_decoder ff_gremlin_dpcm_decoder ff_interplay_dpcm_decoder ff_roq_dpcm_decoder ff_sdx2_dpcm_decoder ff_sol_dpcm_decoder ff_wady_dpcm_decoder ff_xan_dpcm_decoder
#UNDEF_A_DEC += ff_pcm_bluray_decoder ff_pcm_pamf_decoder ff_pcm_dvd_decoder ff_pcm_dvda_decoder ff_pcm_alaw_decoder ff_pcm_f16le_decoder ff_pcm_f24le_decoder ff_pcm_f32be_decoder ff_pcm_f32le_decoder ff_pcm_f64be_decoder ff_pcm_f64le_decoder ff_pcm_lxf_decoder ff_pcm_mulaw_decoder ff_pcm_s16be_decoder ff_pcm_s16be_planar_decoder ff_pcm_s16le_decoder ff_pcm_s16le_planar_decoder ff_pcm_s24be_decoder ff_pcm_s24daud_decoder ff_pcm_s24le_decoder ff_pcm_s24le_planar_decoder ff_pcm_s32be_decoder ff_pcm_s32le_decoder ff_pcm_s32le_planar_decoder ff_pcm_s64be_decoder ff_pcm_s64le_decoder ff_pcm_s8_decoder ff_pcm_s8_planar_decoder ff_pcm_sga_decoder ff_pcm_u16be_decoder ff_pcm_u16le_decoder ff_pcm_u24be_decoder ff_pcm_u24le_decoder ff_pcm_u32be_decoder ff_pcm_u32le_decoder ff_pcm_u8_decoder ff_pcm_vidc_decoder
UNDEF_V_DEC ?=
#UNDEF_V_DEC += ff_h261_decoder ff_h263_decoder ff_h263p_decoder ff_h264_decoder ff_hevc_decoder ff_jpeg2000_decoder
#UNDEF_V_DEC += ff_libdav1d_decoder ff_mjpeg_decoder ff_ipu_decoder ff_mpeg1video_decoder ff_mpeg2video_decoder
#UNDEF_V_DEC += ff_mpegvideo_decoder ff_mpeg4_decoder ff_msmpeg4v1_decoder ff_msmpeg4v2_decoder ff_msmpeg4v3_decoder
#UNDEF_V_DEC += ff_theora_decoder ff_vp3_decoder ff_vp8_decoder ff_vp9_decoder ff_vvc_decoder ff_webp_decoder ff_wmv1_decoder
UNDEF_S_DEC ?=
#UNDEF_S_DEC += ff_pgssub_decoder ff_subrip_decoder ff_subviewer_decoder ff_subviewer1_decoder ff_webvtt_decoder ff_movtext_decoder
LDFLAGS		+= $(foreach s,$(UNDEF_A_DEC),-Wl,--defsym,$(s)=ff_anull_decoder)
LDFLAGS		+= $(foreach s,$(UNDEF_V_DEC),-Wl,--defsym,$(s)=ff_vnull_decoder)
#There's no ff_snull_decoder.
LDFLAGS		+= $(foreach s,$(UNDEF_S_DEC),-Wl,--defsym,$(s)=ff_anull_decoder)

#Encoders.
#nm -S --defined-only library/lib/libavcodec.a | grep "R ff_.*_encoder$"
UNDEF_A_ENC ?=
UNDEF_A_ENC += ff_aac_encoder ff_ac3_encoder ff_libmp3lame_encoder ff_mp2_encoder
UNDEF_V_ENC ?=
UNDEF_V_ENC += ff_mjpeg_encoder ff_mpeg1video_encoder ff_mpeg2video_encoder
UNDEF_V_ENC += ff_mpeg4_encoder ff_h263_encoder ff_h263p_encoder ff_libx264_encoder
UNDEF_S_ENC ?=
LDFLAGS		+= $(foreach s,$(UNDEF_A_ENC),-Wl,--defsym,$(s)=ff_anull_encoder)
LDFLAGS		+= $(foreach s,$(UNDEF_V_ENC),-Wl,--defsym,$(s)=ff_vnull_encoder)
#There's no ff_snull_encoder.
LDFLAGS		+= $(foreach s,$(UNDEF_V_ENC),-Wl,--defsym,$(s)=ff_anull_encoder)

LIBS		:= -lswresample -lavformat -lswscale -lavcodec -lavutil -lcitro2d -lcitro3d -lx264 -lmp3lame
LIBS		+= -ldav1d -lcurl -lnghttp2 -lssl -lcrypto -lctru -lz -lm

#---------------------------------------------------------------------------------
# list of directories containing libraries, this must be the top level containing
# include and lib
#---------------------------------------------------------------------------------
LIBDIRS := library/lib

#---------------------------------------------------------------------------------
# no real need to edit anything past this point unless you need to add additional
# rules for different file extensions
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export TOPDIR	:=	$(CURDIR)

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
			$(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir)) \
			$(foreach dir,$(DATA),$(CURDIR)/$(dir))

export DEPSDIR	:=	$(CURDIR)/$(BUILD)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
PICAFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.v.pica)))
SHLISTFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.shlist)))
GFXFILES	:=	$(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.t3s)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

#---------------------------------------------------------------------------------
# use CXX for linking C++ projects, CC for standard C
#---------------------------------------------------------------------------------
ifeq ($(strip $(CPPFILES)),)
#---------------------------------------------------------------------------------
	export LD	:=	$(CC)
#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------
	export LD	:=	$(CXX)
#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------

#---------------------------------------------------------------------------------
ifeq ($(GFXBUILD),$(BUILD))
#---------------------------------------------------------------------------------
export T3XFILES := $(GFXFILES:.t3s=.t3x)
#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------
export ROMFS_T3XFILES	:=	$(patsubst %.t3s, $(GFXBUILD)/%.t3x, $(GFXFILES))
export T3XHFILES		:=	$(patsubst %.t3s, $(BUILD)/%.h, $(GFXFILES))
#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------

export OFILES_SOURCES 	:=	$(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)

export OFILES_BIN	:=	$(addsuffix .o,$(BINFILES)) \
			$(PICAFILES:.v.pica=.shbin.o) $(SHLISTFILES:.shlist=.shbin.o) \
			$(addsuffix .o,$(T3XFILES))

export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)

export HFILES	:=	$(PICAFILES:.v.pica=_shbin.h) $(SHLISTFILES:.shlist=_shbin.h) \
			$(addsuffix .h,$(subst .,_,$(BINFILES))) \
			$(GFXFILES:.t3s=.h)

export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
			-I$(CURDIR)/$(BUILD)

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(CURDIR)/$(dir))

export _3DSXDEPS	:=	$(if $(NO_SMDH),,$(OUTPUT).smdh)

ifeq ($(strip $(ICON)),)
	icons := $(wildcard *.png)
	ifneq (,$(findstring $(TARGET).png,$(icons)))
		export APP_ICON := $(TOPDIR)/$(TARGET).png
	else
		ifneq (,$(findstring icon.png,$(icons)))
			export APP_ICON := $(TOPDIR)/icon.png
		endif
	endif
else
	export APP_ICON := $(TOPDIR)/$(ICON)
endif

ifeq ($(strip $(NO_SMDH)),)
	export _3DSXFLAGS += --smdh=$(CURDIR)/$(TARGET).smdh
endif

ifneq ($(ROMFS),)
	export _3DSXFLAGS += --romfs=$(CURDIR)/$(ROMFS)
endif

.PHONY: all 3dsx cia_all cia_banner cia_icon cia_normal_ram cia_high_ram clean

#---------------------------------------------------------------------------------
MAKEROM					?= makerom
MAKEROM_ARGS			:= -elf "$(OUTPUT).elf" -rsf "$(RSF_PATH)" -banner "$(BUILD)/banner.bnr" -icon "$(BUILD)/icon.icn" -DAPP_TITLE="$(APP_TITLE)" -DAPP_PRODUCT_CODE="$(PRODUCT_CODE)" -DAPP_UNIQUE_ID="$(UNIQUE_ID)"
MAKEROM_HIGH_RAM_ARGS	:= -elf "$(OUTPUT).elf" -rsf "$(RSF_HIGH_RAM_PATH)" -banner "$(BUILD)/banner.bnr" -icon "$(BUILD)/icon.icn" -DAPP_TITLE="$(APP_TITLE)" -DAPP_PRODUCT_CODE="$(PRODUCT_CODE)" -DAPP_UNIQUE_ID="$(UNIQUE_ID)"

ifneq ($(strip $(LOGO)),)
	MAKEROM_ARGS			+= -logo "$(LOGO)"
	MAKEROM_HIGH_RAM_ARGS	+= -logo "$(LOGO)"
endif
ifneq ($(strip $(ROMFS)),)
	MAKEROM_ARGS			+= -DAPP_ROMFS="$(ROMFS)"
	MAKEROM_HIGH_RAM_ARGS	+= -DAPP_ROMFS="$(ROMFS)"
endif

BANNERTOOL		?= bannertool

ifeq ($(suffix $(BANNER_IMAGE)),.cgfx)
	BANNER_IMAGE_ARG := -ci
else
	BANNER_IMAGE_ARG := -i
endif

ifeq ($(suffix $(BANNER_AUDIO)),.cwav)
	BANNER_AUDIO_ARG := -ca
else
	BANNER_AUDIO_ARG := -a
endif
#

#---------------------------------------------------------------------------------

all: 3dsx cia_all

3dsx: $(BUILD) $(GFXBUILD) $(DEPSDIR) $(ROMFS_T3XFILES) $(T3XHFILES)
	@echo Building 3dsx...
	@$(MAKE) -j -s --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile
	@echo

cia_all: cia_normal_ram cia_high_ram

cia_banner: $(BANNER_IMAGE) $(BANNER_AUDIO) | $(BUILD)
	@$(BANNERTOOL) makebanner $(BANNER_IMAGE_ARG) $(BANNER_IMAGE) $(BANNER_AUDIO_ARG) $(BANNER_AUDIO) -o $(BUILD)/banner.bnr

cia_icon: $(APP_ICON) | $(BUILD)
	@$(BANNERTOOL) makesmdh -s "$(APP_TITLE)" -l "$(APP_DESCRIPTION)" -p $(APP_AUTHOR) -i $(APP_ICON) -o $(BUILD)/icon.icn

cia_normal_ram: cia_banner cia_icon
	@echo Building cia...
	@$(MAKEROM) -f cia -o $(OUTPUT).cia -target t -exefslogo $(MAKEROM_ARGS) -ver $(APP_VER)
	@echo

cia_high_ram: cia_banner cia_icon
	@echo Building high ram cia...
	@$(MAKEROM) -f cia -o $(OUTPUT)_high_ram.cia -target t -exefslogo $(MAKEROM_HIGH_RAM_ARGS) -ver $(APP_VER)
	@echo

$(BUILD):
	@mkdir -p $@

ifneq ($(GFXBUILD),$(BUILD))
$(GFXBUILD):
	@mkdir -p $@
endif

ifneq ($(DEPSDIR),$(BUILD))
$(DEPSDIR):
	@mkdir -p $@
endif

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(OUTPUT).smdh $(TARGET).elf $(TARGET).cia $(TARGET)_high_ram.cia

#---------------------------------------------------------------------------------
$(GFXBUILD)/%.t3x	$(BUILD)/%.h	:	%.t3s
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	@tex3ds -i $< -H $(BUILD)/$*.h -d $(DEPSDIR)/$*.d -o $(GFXBUILD)/$*.t3x

#---------------------------------------------------------------------------------
else

#---------------------------------------------------------------------------------
# main targets
#---------------------------------------------------------------------------------
$(OUTPUT).3dsx	:	$(OUTPUT).elf $(_3DSXDEPS)

$(OFILES_SOURCES) : $(HFILES)

$(OUTPUT).elf	:	$(OFILES)

#---------------------------------------------------------------------------------
# you need a rule like this for each extension you use as binary data
#---------------------------------------------------------------------------------
%.bin.o	%_bin.h :	%.bin
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	@$(bin2o)

#---------------------------------------------------------------------------------
.PRECIOUS	:	%.t3x
#---------------------------------------------------------------------------------
%.t3x.o	%_t3x.h :	%.t3x
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	@$(bin2o)

#---------------------------------------------------------------------------------
# rules for assembling GPU shaders
#---------------------------------------------------------------------------------
define shader-as
	$(eval CURBIN := $*.shbin)
	$(eval DEPSFILE := $(DEPSDIR)/$*.shbin.d)
	echo "$(CURBIN).o: $< $1" > $(DEPSFILE)
	echo "extern const u8" `(echo $(CURBIN) | sed -e 's/^\([0-9]\)/_\1/' | tr . _)`"_end[];" > `(echo $(CURBIN) | tr . _)`.h
	echo "extern const u8" `(echo $(CURBIN) | sed -e 's/^\([0-9]\)/_\1/' | tr . _)`"[];" >> `(echo $(CURBIN) | tr . _)`.h
	echo "extern const u32" `(echo $(CURBIN) | sed -e 's/^\([0-9]\)/_\1/' | tr . _)`_size";" >> `(echo $(CURBIN) | tr . _)`.h
	picasso -o $(CURBIN) $1
	bin2s $(CURBIN) | $(AS) -o $*.shbin.o
endef

%.shbin.o %_shbin.h : %.v.pica %.g.pica
	@echo $(notdir $^)
	@$(call shader-as,$^)

%.shbin.o %_shbin.h : %.v.pica
	@echo $(notdir $<)
	@$(call shader-as,$<)

%.shbin.o %_shbin.h : %.shlist
	@echo $(notdir $<)
	@$(call shader-as,$(foreach file,$(shell cat $<),$(dir $<)$(file)))

#---------------------------------------------------------------------------------
%.t3x	%.h	:	%.t3s
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	@tex3ds -i $< -H $*.h -d $*.d -o $*.t3x

-include $(DEPSDIR)/*.d

#---------------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------------
