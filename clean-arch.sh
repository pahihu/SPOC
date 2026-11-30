#
# Clean the selected architecture.
#

set -e

if [ ! -f "$SPOC/build/ARCH" ]; then
  echo "no ARCH file in $SPOC/build"
  echo "do make select ARCH=<arch> in $SPOC/build"
  exit 1
fi

"${GNUMAKE:-make}" -C "$SPOC/build" clean
