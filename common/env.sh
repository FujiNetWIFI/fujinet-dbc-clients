# env.sh -- sourced by the build.sh scripts that need it.
#
#   use_fw      FW is the fujinet-firmware checkout the builds take each DBC's headers, and
#               the tools the firmware uses too, from. Unless FW is set (say, to a checkout
#               with a change not merged yet), it is FIRMWARE_COMMIT, fetched into build/ once
#   use_z88dk   z88dk from $Z88DK (default ~/Workspace/z88dk) if there, else from PATH

# A full hash, never a branch: move it when a client needs something newer.
FIRMWARE_COMMIT=e52c0268890bf3282fc62838b2f8d4a26e730c27

use_fw() {
    if [ -z "${FW:-}" ]; then
        local dir tmp
        dir=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/build/fujinet-firmware-$FIRMWARE_COMMIT
        if [ ! -d "$dir" ]; then
            mkdir -p "$(dirname "$dir")"
            tmp=$(mktemp -d "$dir.XXXXXX")
            { git -C "$tmp" init -q &&
              git -C "$tmp" remote add origin https://github.com/FujiNetWIFI/fujinet-firmware.git &&
              git -C "$tmp" sparse-checkout set pico &&
              git -C "$tmp" fetch -q --depth 1 --filter=blob:none origin "$FIRMWARE_COMMIT" &&
              git -C "$tmp" checkout -q FETCH_HEAD; } || {
                rm -rf "$tmp"
                echo "build.sh: cannot fetch fujinet-firmware $FIRMWARE_COMMIT" >&2
                exit 1
            }
            # another build may have fetched it meanwhile
            if [ -d "$dir" ]; then rm -rf "$tmp"; else mv "$tmp" "$dir"; fi
        fi
        FW=$dir
    fi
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
