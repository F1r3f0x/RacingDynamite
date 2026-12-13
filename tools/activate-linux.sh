# Source from Bash: source tools/activate-linux.sh
_ignition_checkout="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
export IGNITION_VC42="${IGNITION_VC42:-$(dirname -- "$_ignition_checkout")/toolchain/msvc420}"
export IGNITION_MATCH_WINEPREFIX="${IGNITION_MATCH_WINEPREFIX:-$(dirname -- "$_ignition_checkout")/runtime/wine-msvc420}"
unset _ignition_checkout
