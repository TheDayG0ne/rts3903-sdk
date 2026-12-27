include $(sort $(wildcard $(BR2_EXTERNAL_platform_PATH)/package/*/*.mk))
EXTERNAL_ONLY_PACKAGES = $(notdir $(patsubst %.mk,%,$(wildcard $(BR2_EXTERNAL_platform_PATH)/package/*/*.mk)))
