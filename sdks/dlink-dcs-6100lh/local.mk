UBOOT_OVERRIDE_SRCDIR = $(BR2_EXTERNAL)/source/bootloader/uboot-$(BR2_TARGET_UBOOT_VERSION)
LINUX_OVERRIDE_SRCDIR = $(BR2_EXTERNAL)/source/kernel/linux-$(BR2_LINUX_KERNEL_VERSION)

# hook to avoid building complains of no such file
define DELETE_INSTALL_STAMP
	find $(BUILD_DIR) -name ".stamp_target_installed" | xargs rm -f;
endef
TARGET_FINALIZE_HOOKS += DELETE_INSTALL_STAMP

define TOUCH_HOSTS
	$(RM) $(TARGET_DIR)/etc/hosts; \
	touch $(TARGET_DIR)/etc/hosts;
endef

TARGET_FINALIZE_HOOKS += TOUCH_HOSTS

define UPDATE_VERSION
	cat $(BR2_EXTERNAL_platform_PATH)/VERSION > $(TARGET_DIR)/etc/version; \
	echo `whoami`"@"`hostname` >> $(TARGET_DIR)/etc/version; \
	echo `date "+%Y-%m-%d %H:%M:%S"` >> $(TARGET_DIR)/etc/version
endef

TARGET_FINALIZE_HOOKS += UPDATE_VERSION

pack:
	$(RM) $(BINARIES_DIR)/linux.bin
	$(RM) $(BINARIES_DIR)/raw.bin
	$(BR2_EXTERNAL_platform_PATH)/scripts/merge.py $(O)

rr:
	$(Q)$(call MESSAGE, "Reconstructing rootfs.")
	$(RM) -r $(BINARIES_DIR)
	$(RM) -r $(TARGET_DIR)
	$(RM) -r $(STAGING_DIR)
	$(RM) -r $(BASE_DIR)/staging
	find $(BUILD_DIR) -name ".stamp_staging_installed" | xargs rm -f
	find $(BUILD_DIR) -name ".stamp_target_installed" | xargs rm -f
	find $(BUILD_DIR) -name ".stamp_images_installed" | xargs rm -f
	truncate -s 0 $(BUILD_DIR)/packages-file-list.txt
	truncate -s 0 $(BUILD_DIR)/packages-file-list-host.txt
	truncate -s 0 $(BUILD_DIR)/packages-file-list-staging.txt
	$(MAKE1) -C $(BASE_DIR)

define PREPARE_FOR_REBUILD
	[ -f '$(BUILD_DIR)/$($(call UPPERCASE,$(1))_BASE_NAME)'/.stamp_patched ] \
		&& rm -fr '$(BUILD_DIR)/$($(call UPPERCASE,$(1))_BASE_NAME)'; \
	rm -fr '$(BUILD_DIR)/$($(call UPPERCASE,$(1))_BASE_NAME)'/.stamp_*
endef

rp:
	$(Q)$(call MESSAGE, "Rebuiding $(BR2_EXTERNAL_NAMES)")
	@:$(foreach p,$(EXTERNAL_ONLY_PACKAGES),$(if $(filter $p,$(PACKAGES)),\
		$(call MESSAGE, "$p is targeted for rebuild");\
		$(call PREPARE_FOR_REBUILD,$p))$(sep))
	$(MAKE1) -C $(BASE_DIR) rr
