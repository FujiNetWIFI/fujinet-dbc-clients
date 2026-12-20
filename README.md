# fujinet-dbc-clients

The code that runs on the console side of FujiNet's Direct Bus Controllers (DBCs), the
cartridge, card and expansion-bus firmware in
[fujinet-firmware](https://github.com/FujiNetWIFI/fujinet-firmware)'s `pico/`: loaders, boot
blocks, boot ROMs, and the bring-up clients such as `hello`, `fujitest` and `fujiboot`.

## How it fits

- Each directory is the console side of a fujinet-firmware `pico/<cart>/`, moved here with
  its history (FujiNetWIFI/fujinet-firmware#2686).
- The firmware owns each DBC's `fuji_mailbox.h`. Each build makes its mailbox equates from
  it with `common/mkequates.py`, and the C clients include it, so no address is copied here.
- The builds run the firmware's tools for console images (`checkrom.py` and others) from the
  same checkout, so a `firmware/include/` or `tools/` path in a comment here may be in the
  firmware's `pico/<cart>/`.
- Every build, CI's included, uses the firmware commit `FIRMWARE_COMMIT` names in
  `common/env.sh`, so a firmware change reaches the clients only when that pin moves. A
  mailbox address in use is never moved or reused, only added, so moving the pin forward
  doesn't break a client; a change that has to break one bumps `FN_PROTO_VER`.
- A push to `main` sends the ROMs the firmware embeds, listed in `roms.txt`, to its
  `pico/roms/` in a pull request from `dbc-clients-autorun`, when any of them differ.

## Build

```sh
make                # every cart
make nes            # one
```

The first build fetches `FIRMWARE_COMMIT`'s `pico/` into `build/`. To build against another
fujinet-firmware checkout, such as one with a header change not merged yet, set `FW` to it.
The toolchains (cc65, z88dk, Macroassembler AS, zmac, and a host C compiler for
`common/mkequates.py`) are all in the defoogi image CI uses:

```sh
docker run --rm -v "$PWD":/src -w /src fozztexx/defoogi:1.4.9 make
docker run --rm -v "$PWD":/src -v "$FW":/fw -e FW=/fw -w /src fozztexx/defoogi:1.4.9 make
```

The ColecoVision clients also need [os7lib](https://github.com/tschak909/os7lib), built with
its `make`; `OS7LIB` names it, default `~/Workspace/os7lib`.

## License

GPL-3.0, as fujinet-firmware. The firmware's vendored tools, such as 7800sign, keep their own.
