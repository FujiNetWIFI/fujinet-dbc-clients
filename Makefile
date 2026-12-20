# Makefile -- build each cart's console code:
#
#   make               every cart
#   make <cart>        one, e.g. make nes
#
# FW is a fujinet-firmware checkout, default FIRMWARE_COMMIT fetched into build/ (common/env.sh).

CARTS = arcadia astrocade atari-2600 atari-5200 atari-7800 channelf coleco nes o2 s100 sms \
        studio2 trs80m1 zxspectrum

.PHONY: all clean fw $(CARTS)

all: $(CARTS)

# once, before carts built in parallel share it
$(CARTS): fw
fw:
	bash -c '. common/env.sh && use_fw'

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
