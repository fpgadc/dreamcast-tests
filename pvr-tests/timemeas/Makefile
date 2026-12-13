# The timed scenes of timemeas for a simulator of the core (main.c "TM_EMIT"): PC programs that print the command stream
# of a console run, each measured render preceded by "echo T <what> <a> <b> <c> <d>" (palette clock renders by "echo O
# ..."), for refsw3-offline or polly2-rtl's p2-offline. Nothing is timed on the PC: the simulator's clocks of each render
# make the console's "T ... W ..." line (polly2-rtl tools/timing/tm_log.py), so that analyze.py and order.py read a
# simulated run as they read a console's log.
#
#   make -C pvr-tests/timemeas emit [EMIT=<folder>] [TM_REPS=<n>]
#       $(EMIT)/tm-<variant>, one program a variant:
#         all       the default build (every scene of run_all but the TM_CUT and TM_ORDER ones)
#         cut       -DTM_CUT     the cutting scenes (cut, cutn)
#         order     -DTM_ORDER   the palette clock scenes (order 0-24)
#         setupk    -DTM_ORDER -DTM_SETUPK     order scenes 25-31
#         sortoff   -DTM_ORDER -DTM_SORTOFF    order scenes 32-42
#         setupk2   -DTM_SETUPK2               T6's palette clock scenes (3 .. 128, main.c TM_SETUPK2)
#         span2     -DTM_SPAN2                 T7's planes and share2 scenes
#         t7b       -DTM_T7B                   T7b's planes2 and trk scenes
#         d19       -DTM_D19                   the D19 (c) probe, all of it (SPAN_SORT_CFG set by the program)
#         d19t      -DTM_D19 -DTM_D19_PART=1   its measured scenes (d19a, d19s)
#         d19o      -DTM_D19 -DTM_D19_PART=2   its palette clock scenes (D / O lines)
#         d19c      ... -DTM_D19_OWN            those scenes in colours of their own (d19.py --check; not for a console)
#         d20       -DTM_D20                   the D20 (1) probe (K-OWN's capture point; SPAN_SORT_CFG set by the program)
#         d20c      -DTM_D20 -DTM_D20_OWN      its scenes in colours of their own (d20.py --check; not for a console)
#         d20b      -DTM_D20B                  the second D20 (1) probe (K30, v 0's re-setup, LTN, the writer / reader classes)
#         d20bc     -DTM_D20B -DTM_D20B_OWN    its scenes in colours of their own (d20b.py --check; not for a console)
#       and, for the console logs taken with SPAN_SORT_CFG overridden (run2.sh timemeas+030=<v>):
#         <variant>-sort<v>  for order, setupk, sortoff and setupk2 and v in SORTCFGS (0 1 100 101 10101)
#   ./tm-<variant> <folder> | refsw3-offline -      (<folder>: where the order variants' readbacks go)
#   make -C pvr-tests/timemeas emit-clean
#
# TM_REPS (1): renders of each scene (with more, the first is a warm-up and the rest are timed, as on a console).
EMIT     ?= /tmp/pvr_tests/timemeas-emit
CC       ?= gcc
TM_REPS  ?= 1
COMMON    = ../../common
CFLAGS_E  = -O1 -Wall -Wno-unused-function -I$(COMMON) -DTM_EMIT -DTM_REPS=$(TM_REPS)
DEPS      = main.c $(wildcard $(COMMON)/*.h) Makefile
SORTCFGS  = 0 1 100 101 10101

DEF_all     =
DEF_cut     = -DTM_CUT
DEF_order   = -DTM_ORDER
DEF_setupk  = -DTM_ORDER -DTM_SETUPK
DEF_sortoff = -DTM_ORDER -DTM_SORTOFF
DEF_setupk2 = -DTM_SETUPK2
DEF_span2   = -DTM_SPAN2
DEF_t7b     = -DTM_T7B
DEF_d19     = -DTM_D19
DEF_d19t    = -DTM_D19 -DTM_D19_PART=1
DEF_d19o    = -DTM_D19 -DTM_D19_PART=2
DEF_d19c    = -DTM_D19 -DTM_D19_PART=2 -DTM_D19_OWN
DEF_d20     = -DTM_D20
DEF_d20c    = -DTM_D20 -DTM_D20_OWN
DEF_d20b    = -DTM_D20B
DEF_d20bc   = -DTM_D20B -DTM_D20B_OWN
BASE      = all cut order setupk sortoff setupk2 span2 t7b d19 d19t d19o d19c d20 d20c d20b d20bc
OVR       = $(foreach v,order setupk sortoff setupk2,$(foreach c,$(SORTCFGS),$(v)-sort$(c)))

.PHONY: emit emit-clean
emit: $(addprefix $(EMIT)/tm-,$(BASE) $(OVR))

define base_rule
$(EMIT)/tm-$(1): $(DEPS)
	@mkdir -p $(EMIT)
	$(CC) $(CFLAGS_E) $(DEF_$(1)) -o $$@ main.c
endef
define ovr_rule
$(EMIT)/tm-$(1)-sort$(2): $(DEPS)
	@mkdir -p $(EMIT)
	$(CC) $(CFLAGS_E) $(DEF_$(1)) "-DREG_OVERRIDE={0x030,0x$(2)}" -o $$@ main.c
endef
$(foreach v,$(BASE),$(eval $(call base_rule,$(v))))
$(foreach v,order setupk sortoff setupk2,$(foreach c,$(SORTCFGS),$(eval $(call ovr_rule,$(v),$(c)))))

emit-clean:
	rm -f $(addprefix $(EMIT)/tm-,$(BASE) $(OVR))
