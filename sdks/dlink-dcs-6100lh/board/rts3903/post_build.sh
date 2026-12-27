#/bin/sh

mkdir -p $TARGET_DIR/overlay
mkdir -p $TARGET_DIR/rom
mkdir -p $TARGET_DIR/usr/conf

mkdir -p $TARGET_DIR/lib/firmware
if [ ! -f $O/suitcase/isp.fw ]; then
	echo "Warning: ISP firmware not provided."
else
	cp -afrv $O/suitcase/isp.fw $TARGET_DIR/lib/firmware/isp.fw
fi

# Process common files
[ -f $BR2_EXTERNAL_platform_PATH/board/common/motd ] && \
	cp -fv $BR2_EXTERNAL_platform_PATH/board/common/motd $TARGET_DIR/etc/

# Purge unneeded files
if [ -n $TARGET_DIR ];then
	echo "Purging rootfs ..."
	rm -fr $TARGET_DIR/usr/include
	rm -fr $TARGET_DIR/usr/share/aclocal
	rm -fr $TARGET_DIR/usr/share/man
	rm -fr $TARGET_DIR/usr/lib/pkgconfig
	rm $TARGET_DIR/etc/hosts
	ln -s ../var/conf/hosts  $TARGET_DIR/etc/hosts
	rm $TARGET_DIR/etc/resolv.conf
	ln -s ../var/nm/resolv.conf  $TARGET_DIR/etc/resolv.conf
fi

$HOST_DIR/bin/rsdk-linux-lstrip $TARGET_DIR --lib_dirs lib:usr/lib
