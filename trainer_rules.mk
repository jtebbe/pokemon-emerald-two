# party files are run through trainerproc, which is a tool that converts party data to an output file
# matching the current trainer .h formatting

AUTO_GEN_TARGETS += src/data/trainers.h
AUTO_GEN_TARGETS += src/data/frontiertrainers.h
AUTO_GEN_TARGETS += src/data/battle_partners.h
AUTO_GEN_TARGETS += test/battle/trainer_control.h
AUTO_GEN_TARGETS += src/data/debug_trainers.h
AUTO_GEN_TARGETS += src/data/battle_frontier/frontiermons.h
AUTO_GEN_TARGETS += src/data/battle_frontier/frontierbrains.h

src/data/frontiertrainers.h: src/data/frontiertrainers.trainer src/data/frontiertrainers_data.h $(TRAINERPROC) trainer_rules.mk
	$(CPP) $(CPPFLAGS) -traditional-cpp - < $< | $(TRAINERPROC) -t -o $@ -i $< -

src/data/battle_frontier/frontiermons.h: src/data/battle_frontier/frontiermons.party $(TRAINERPROC) trainer_rules.mk
	$(CPP) $(CPPFLAGS) -traditional-cpp - < $< | $(TRAINERPROC) -f -o $@ -i $< -

src/data/battle_frontier/frontierbrains.h: src/data/battle_frontier/frontierbrains.party $(TRAINERPROC) trainer_rules.mk
	$(CPP) $(CPPFLAGS) -traditional-cpp - < $< | $(TRAINERPROC) -b -o $@ -i $< -

%.h: %.party $(TRAINERPROC) trainer_rules.mk
	$(CPP) $(CPPFLAGS) -traditional-cpp - < $< | $(TRAINERPROC) -o $@ -i $< -
