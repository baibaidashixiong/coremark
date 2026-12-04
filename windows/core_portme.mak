# Copyright 2018 Embedded Microprocessor Benchmark Consortium (EEMBC)
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#    http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

OUTFLAG = -o

# Build a 32-bit Windows executable by default. Override CC to use another
# Windows-targeting compiler, for example CC=gcc in a native MinGW shell.
ifeq ($(origin CC),default)
CC = i686-w64-mingw32-gcc
endif

PORT_CFLAGS = -O2 -DWIN32_LEAN_AND_MEAN
FLAGS_STR = "$(PORT_CFLAGS) $(XCFLAGS) $(XLFLAGS) $(LFLAGS_END)"
CFLAGS = $(PORT_CFLAGS) -I$(PORT_DIR) -I. -DFLAGS_STR=\"$(FLAGS_STR)\"

LFLAGS_END = -static-libgcc
PORT_SRCS = $(PORT_DIR)/core_portme.c
EXTRA_DEPENDS += windows/core_portme.mak

LOAD = echo Loading done
RUN =

OEXT = .o
EXE = .exe

.PHONY: port_prebuild port_postbuild port_prerun port_postrun port_preload port_postload
port_pre% port_post%:

OPATH = ./
MKDIR = mkdir -p
