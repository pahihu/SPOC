#
# Rebuild for the selected architecture.
#

set -e
GNUMAKE=${GNUMAKE:-make}
export GNUMAKE

if [ ! -f "$SPOC/build/ARCH" ]; then
  echo "no ARCH file in $SPOC/build"
  echo "do make select ARCH=<arch> in $SPOC/build"
  exit 1
fi

ARCH=$(cat "$SPOC/build/ARCH")
export ARCH
"$GNUMAKE" -C "$SPOC/build" clean
"$GNUMAKE" -C "$SPOC/build" select ARCH="$ARCH"
"$GNUMAKE" -C "$SPOC/build" all
"$GNUMAKE" -C "$SPOC/build" lib-install
