# gci — verificador global (F0 #3). El oraculo se auto-hospeda:
# make -C modules/gci test corre el oraculo sobre el repo real con
# GCI_NO_SELF=1 (sin recursion).

test:
	sh ../../test/gci/test_gci.sh

clean:
	rm -rf build

.PHONY: test clean
