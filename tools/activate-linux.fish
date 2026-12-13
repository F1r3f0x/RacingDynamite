# Source from Fish: source tools/activate-linux.fish
set -l ignition_checkout (path resolve (dirname (status filename))/..)
if not set -q IGNITION_VC42
    set -gx IGNITION_VC42 (dirname $ignition_checkout)/toolchain/msvc420
end
if not set -q IGNITION_MATCH_WINEPREFIX
    set -gx IGNITION_MATCH_WINEPREFIX (dirname $ignition_checkout)/runtime/wine-msvc420
end
