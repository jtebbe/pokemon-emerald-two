# Relink a private ROM using copies of production objects. The shipping
# ROM keeps its normal entry point and no test hooks or exposed symbols.
FRONTIER_OBJS := $(filter-out src/main.o src/battle_main.o src/battle_controller_player.o src/bxpy_interface.o src/draft_house.o,$(OBJS_REL))
FRONTIER_OBJS += frontier_main.o frontier_battle.o frontier_controller.o frontier_preview.o frontier_driver.o
FRONTIER_ROM := $(OBJ_DIR)/frontier-playthrough

.PHONY: frontier-check
frontier-check: $(ROM)
	@cd $(OBJ_DIR) && $(OBJCOPY) --redefine-sym gInitialMainCB2=FrontierTestInit --redefine-sym HandleLinkConnection=FrontierTestFrame src/main.o frontier_main.o
	@cd $(OBJ_DIR) && $(OBJCOPY) --globalize-symbol=HandleTurnActionSelectionState --globalize-symbol=HandleEndTurn_BattleLost src/battle_main.o frontier_battle.o
	@cd $(OBJ_DIR) && $(OBJCOPY) --globalize-symbol=HandleInputChooseAction --globalize-symbol=PlayerHandleYesNoInput src/battle_controller_player.o frontier_controller.o
	@cd $(OBJ_DIR) && $(OBJCOPY) --globalize-symbol=Task_BXPY_PartySelection --globalize-symbol=Task_HandleMonMenu src/bxpy_interface.o frontier_preview.o
	@$(CPP) $(CPPFLAGS) $(if $(FRONTIER_AUDIT),-DFRONTIER_AUDIT) -x c tools/frontier_playthrough.c | $(PREPROC) -i tools/frontier_playthrough.c charmap.txt | $(CC1) $(CFLAGS) -o - - | cat - <(echo -e ".text\n\t.align\t2, 0") | $(AS) $(ASFLAGS) -o $(OBJ_DIR)/frontier_driver.o -
	@cd $(OBJ_DIR) && $(LD) --gc-sections --wrap=GetPreparedFrontierTrainer --wrap=ScriptMenu_Multichoice --wrap=DoSoftReset --wrap=ResumeFrontierRest -T ../../ld_script_modern.ld -o frontier-playthrough.elf $(FRONTIER_OBJS) $(LIB)
	@$(FIX) $(FRONTIER_ROM).elf -t"$(TITLE)" -c$(GAME_CODE) -m$(MAKER_CODE) -r$(REVISION) --silent
	@$(OBJCOPY) -O binary $(FRONTIER_ROM).elf $(FRONTIER_ROM).gba
	@$(FIX) $(FRONTIER_ROM).gba -p --silent
ifdef FRONTIER_AUDIT
	@timeout 180 $(ROMTEST) $(FRONTIER_ROM).gba 2>&1 | grep 'GBA Debug:' > $(FRONTIER_ROM).log
	@python3 tools/frontier_team_audit.py $(FRONTIER_ROM).log
else
	@timeout 180 $(ROMTEST) $(FRONTIER_ROM).gba 2>&1 | grep 'GBA Debug:' | tee $(FRONTIER_ROM).log
	@grep -q 'GBA Debug: Frontier playthrough passed' $(FRONTIER_ROM).log
endif

PC_TEST_OBJS := $(filter-out src/main.o src/swsh_storage_system.o,$(OBJS_REL))
PC_TEST_OBJS += pc_main.o pc_driver.o
PC_TEST_ROM := $(OBJ_DIR)/pc-playthrough

.PHONY: pc-check
pc-check: $(ROM)
	@cd $(OBJ_DIR) && $(OBJCOPY) --redefine-sym gInitialMainCB2=PCPlaythroughInit --redefine-sym HandleLinkConnection=PCPlaythroughFrame src/main.o pc_main.o
	@$(CPP) $(CPPFLAGS) $(if $(RECORD_SAVE_FIXTURE),-DRECORD_SAVE_FIXTURE) -iquote src -x c tools/pc_playthrough.c | $(PREPROC) -i tools/pc_playthrough.c charmap.txt | $(CC1) $(CFLAGS) -o - - | cat - <(echo -e ".text\n\t.align\t2, 0") | $(AS) $(ASFLAGS) -o $(OBJ_DIR)/pc_driver.o -
	@cd $(OBJ_DIR) && $(LD) --gc-sections -T ../../ld_script_modern.ld -o pc-playthrough.elf $(PC_TEST_OBJS) $(LIB)
	@$(FIX) $(PC_TEST_ROM).elf -t"$(TITLE)" -c$(GAME_CODE) -m$(MAKER_CODE) -r$(REVISION) --silent
	@$(OBJCOPY) -O binary $(PC_TEST_ROM).elf $(PC_TEST_ROM).gba
	@$(FIX) $(PC_TEST_ROM).gba -p --silent
	@timeout 90 $(ROMTEST) $(PC_TEST_ROM).gba 2>&1 | grep 'GBA Debug:' | tee $(PC_TEST_ROM).log
	@grep -q 'GBA Debug: PC playthrough passed' $(PC_TEST_ROM).log

.PHONY: save-check
save-check: src/data/battle_frontier/frontiermons.h include/constants/map_groups.h
	@python3 tools/check_save_layout.py $(PREFIX)
