# Makefile -- build each cart's console code:
#
#   make               every cart
#   make <cart>        one, e.g. make nes
#
# FW is a fujinet-firmware checkout, default ../fujinet-firmware (common/env.sh).

CARTS = arcadia astrocade atari-2600 atari-5200 atari-7800 channelf coleco nes o2 s100 sms \
        studio2 trs80m1 zxspectrum

.PHONY: all clean $(CARTS)

all: $(CARTS)

arcadia:
	cd $@ && ./build.sh fujitest fujiboot fujicfg fujibank
astrocade:
	cd $@ && ./build.sh fujitest fujiboot fujicfg fujibank gamebank
channelf:
	cd $@ && ./build.sh hello romctest fujitest fujiboot fujicfg fujibank
nes:
	cd $@ && ./build.sh loader hello fujitest fujiboot
o2:
	cd $@ && ./build.sh hello fujitest fujiboot fujicfg apptest appmount
atari-2600 atari-5200 atari-7800 coleco s100 sms studio2 trs80m1 zxspectrum:
	cd $@ && ./build.sh

clean:
	rm -rf $(addsuffix /build,$(CARTS))
