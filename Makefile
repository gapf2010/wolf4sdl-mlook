CONFIG ?= config.default
ifneq ($(DEBUG),1)
-include $(CONFIG)
endif


# Game version to build. Without GAME, the version chosen in version.h is
# built. Each game uses its own folder for object files (obj/<game>), so
# switching between them needs no "make clean".
#   make GAME=wl6   Wolfenstein 3D registered (.WL6)    -> wolf3d
#   make GAME=wl1   Wolfenstein 3D shareware (.WL1)     -> wolf3d-shareware
#   make GAME=sod   Spear of Destiny (.SOD, also the mission disks) -> spear
#   make GAME=sdm   Spear of Destiny demo (.SDM)        -> spear-demo
GAME ?=

GAME_DEFINES_wl6 := -DCARMACIZED -DGOODTIMES
GAME_DEFINES_wl1 := -DCARMACIZED -DUPLOAD
GAME_DEFINES_sod := -DCARMACIZED -DGOODTIMES -DSPEAR
GAME_DEFINES_sdm := -DCARMACIZED -DSPEAR -DSPEARDEMO

GAME_BINARY_wl6 := wolf3d
GAME_BINARY_wl1 := wolf3d-shareware
GAME_BINARY_sod := spear
GAME_BINARY_sdm := spear-demo

ifneq ($(GAME),)
ifeq ($(GAME_BINARY_$(GAME)),)
$(error Unknown GAME "$(GAME)", use one of: wl6 wl1 sod sdm)
endif
CFLAGS += -DVERSIONALREADYCHOSEN $(GAME_DEFINES_$(GAME))
GAMENAME := $(GAME)
BASENAME := $(GAME_BINARY_$(GAME))
else
GAMENAME := default
BASENAME := wolf3d
endif

# make DEBUG=1: debug build without optimization. It gets its own object
# folder and the executable name ends with -debug (e.g. spear-debug).
ifeq ($(DEBUG),1)
CFLAGS += -O0 -g
BINARY ?= $(BASENAME)-debug
OBJDIR ?= obj/$(GAMENAME)-debug
endif

BINARY    ?= $(BASENAME)
OBJDIR    ?= obj/$(GAMENAME)
PREFIX    ?= /usr/local
MANPREFIX ?= $(PREFIX)

INSTALL         ?= install
INSTALL_PROGRAM ?= $(INSTALL) -m 555 -s
INSTALL_MAN     ?= $(INSTALL) -m 444
INSTALL_DATA    ?= $(INSTALL) -m 444


PKG_CONFIG  ?= pkg-config
CFLAGS_SDL  ?= $(shell $(PKG_CONFIG) --cflags sdl3)
LDFLAGS_SDL ?= $(shell $(PKG_CONFIG) --libs sdl3)


CFLAGS += $(CFLAGS_SDL)

#CFLAGS += -Wall
#CFLAGS += -W
CFLAGS += -Wpointer-arith
CFLAGS += -Wreturn-type
CFLAGS += -Wwrite-strings
CFLAGS += -Wcast-align


CXXFLAGS += $(CFLAGS)

LDFLAGS += $(LDFLAGS_SDL)

SRCS :=
SRCS += fmopl.cpp
SRCS += id_ca.cpp
SRCS += id_in.cpp
SRCS += id_pm.cpp
SRCS += id_sd.cpp
SRCS += id_us_1.cpp
SRCS += id_vh.cpp
SRCS += id_vl.cpp
SRCS += signon.cpp
SRCS += wl_act1.cpp
SRCS += wl_act2.cpp
SRCS += wl_agent.cpp
SRCS += wl_atmos.cpp
SRCS += wl_cloudsky.cpp
SRCS += wl_debug.cpp
SRCS += wl_dir3dspr.cpp
SRCS += wl_draw.cpp
SRCS += wl_floorceiling.cpp
SRCS += wl_game.cpp
SRCS += wl_inter.cpp
SRCS += wl_main.cpp
SRCS += wl_menu.cpp
SRCS += wl_parallax.cpp
SRCS += wl_play.cpp
SRCS += wl_shade.cpp
SRCS += wl_state.cpp
SRCS += wl_states.cpp
SRCS += wl_text.cpp

DEPS = $(SRCS:%.cpp=$(OBJDIR)/%.d)
OBJS = $(SRCS:%.cpp=$(OBJDIR)/%.o)

.SUFFIXES:

Q ?= @

all: $(BINARY)

ifndef NO_DEPS
depend: $(DEPS)

ifeq ($(findstring $(MAKECMDGOALS), clean distclean depend Data),)
-include $(DEPS)
endif
endif

$(BINARY): $(OBJS)
	@echo '===> LD $@'
	$(Q)$(CXX) $(CFLAGS) $(OBJS) $(LDFLAGS) -o $@

$(OBJDIR)/%.o: %.cpp
	@echo '===> CXX $<'
	@mkdir -p $(@D)
	$(Q)$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/%.d: %.cpp
	@echo '===> DEP $<'
	@mkdir -p $(@D)
	$(Q)$(CXX) $(CXXFLAGS) -MM -MT '$(@:%.d=%.o) $@' $< > $@

clean:
	@echo '===> CLEAN'
	$(Q)rm -fr $(OBJDIR) $(BINARY)

distclean:
	@echo '===> DISTCLEAN'
	$(Q)rm -fr obj wolf3d wolf3d-shareware spear spear-demo *-debug

install: $(BINARY)
	@echo '===> INSTALL'
	$(Q)$(INSTALL) -d $(PREFIX)/bin
	$(Q)$(INSTALL_PROGRAM) $(BINARY) $(PREFIX)/bin
