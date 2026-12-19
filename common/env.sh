# env.sh -- sourced by the build.sh scripts that need it.
#
#   use_fw      FW is a fujinet-firmware checkout, default beside this repo: each DBC's
#               fuji_mailbox.h, and the tools the firmware uses too, come from it
#   use_z88dk   z88dk from $Z88DK (default ~/Workspace/z88dk) if there, else from PATH

use_fw() {
    : "${FW:=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)/fujinet-firmware}"
    [ -d "$FW/pico" ] || { echo "build.sh: no fujinet-firmware at $FW; set FW=" >&2; exit 1; }
    export FW
}

use_z88dk() {
    : "${Z88DK:=$HOME/Workspace/z88dk}"
    if [ -x "$Z88DK/bin/z88dk-z80asm" ]; then
        export ZCCCFG="$Z88DK/lib/config" PATH="$Z88DK/bin:$PATH"
    fi
    command -v z88dk-z80asm >/dev/null || { echo "build.sh: no z88dk; set Z88DK=" >&2; exit 1; }
}
