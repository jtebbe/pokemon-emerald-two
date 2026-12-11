# party files are run through trainerproc, which is a tool that converts party data to an output file
# matching the current trainer .h formatting

AUTO_GEN_TARGETS += src/data/trainers.h
AUTO_GEN_TARGETS += src/data/trainers_frlg.h
AUTO_GEN_TARGETS += src/data/battle_partners.h
AUTO_GEN_TARGETS += test/battle/trainer_control.h
AUTO_GEN_TARGETS += test/battle/partner_control.h
AUTO_GEN_TARGETS += src/data/debug_trainers.h
AUTO_GEN_TARGETS += src/data/eeveelutions.h
AUTO_GEN_TARGETS += src/data/premade.h

src/data/premade.h: src/data/premade.party $(TRAINERPROC) trainer_rules.mk
	$(CPP) $(CPPFLAGS) -traditional-cpp - < $< | $(TRAINERPROC) -p -o $@ -i $< -

%.h: %.party $(TRAINERPROC)
	$(CPP) $(CPPFLAGS) -traditional-cpp - < $< | $(TRAINERPROC) -o $@ -i $< -
