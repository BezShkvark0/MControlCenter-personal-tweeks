#!/bin/bash -e
# Builds the RPM packages from the last commit of this checkout.
# Needs: sudo dnf install rpm-build && sudo dnf builddep packaging/mcontrolcenter.spec

cd "$(dirname "$0")"

SPEC='../packaging/mcontrolcenter.spec'
VERSION=$(rpmspec -q --srpm --qf '%{version}' $SPEC)

if ! git -C .. diff --quiet HEAD; then
    echo "Warning: uncommitted changes are not included in the package"
fi

TOPDIR=$(mktemp -d)
trap 'rm -rf "$TOPDIR"' EXIT
mkdir "$TOPDIR/SOURCES"

git -C .. archive --format=tar.gz --prefix="mcontrolcenter-$VERSION/" \
    -o "$TOPDIR/SOURCES/mcontrolcenter-$VERSION.tar.gz" HEAD

rpmbuild -ba --define "_topdir $TOPDIR" $SPEC

cp -v "$TOPDIR"/RPMS/*/mcontrolcenter-$VERSION-*.rpm "$TOPDIR"/SRPMS/*.src.rpm .

echo "RPM packages created successfully"
