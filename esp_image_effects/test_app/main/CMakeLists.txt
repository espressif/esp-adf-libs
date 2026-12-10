set(src_dirs                "./")

set(public_include_dirs     "./")

set(priv_requires           unity
                            fatfs
                            esp_hw_support
                            esp_timer
                            esp_image_effects)

idf_component_register(SRC_DIRS "${src_dirs}"
                       INCLUDE_DIRS "${public_include_dirs}"
                       PRIV_REQUIRES "${priv_requires}"
                       WHOLE_ARCHIVE)

# Test-only fault injection for the scale bypass configuration rollback.
target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_imgfx_get_image_size")
