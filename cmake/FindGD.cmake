find_path(GD_INCLUDE_DIR gd.h)
find_library(GD_LIBRARY NAMES gd libgd)

include(FindPackageHandleStandardArgs)
if(MINGW)
  find_program(GD_RUNTIME_LIBRARY libgd.dll)
  find_program(JPEG_RUNTIME_LIBRARY libjpeg-8.dll)
  find_program(TIFF_RUNTIME_LIBRARY libtiff-6.dll)
  find_program(WEBP_RUNTIME_LIBRARY libwebp-7.dll)
  find_program(LZMA_RUNTIME_LIBRARY liblzma-5.dll)
  find_program(SHARPYUV_RUNTIME_LIBRARY libsharpyuv-0.dll)

  find_package_handle_standard_args(GD DEFAULT_MSG
                                    GD_LIBRARY GD_INCLUDE_DIR
                                    GD_RUNTIME_LIBRARY
                                    JPEG_RUNTIME_LIBRARY
                                    TIFF_RUNTIME_LIBRARY
                                    WEBP_RUNTIME_LIBRARY
                                    LZMA_RUNTIME_LIBRARY
                                    SHARPYUV_RUNTIME_LIBRARY
  )

  set(GD_RUNTIME_LIBRARIES
    ${GD_RUNTIME_LIBRARY}
    ${JPEG_RUNTIME_LIBRARY}
    ${TIFF_RUNTIME_LIBRARY}
    ${WEBP_RUNTIME_LIBRARY}
    ${LZMA_RUNTIME_LIBRARY}
    ${SHARPYUV_RUNTIME_LIBRARY}
  )
elseif(WIN32)
  find_program(GD_RUNTIME_LIBRARY libgd.dll)
  find_program(AOM_RUNTIME_LIBRARY aom.dll)
  find_program(AVIF_RUNTIME_LIBRARY avif.dll)
  find_program(BROTLI_RUNTIME_LIBRARY brotlicommon.dll)
  find_program(BROTLIDEC_RUNTIME_LIBRARY brotlidec.dll)
  find_program(BROTLIENC_RUNTIME_LIBRARY brotlienc.dll)
  find_program(BZ2_RUNTIME_LIBRARY bz2.dll)
  find_program(EXPAT_RUNTIME_LIBRARY libexpat.dll)
  find_program(FONTCONFIG_RUNTIME_LIBRARY fontconfig-1.dll)
  find_program(FREETYPE_RUNTIME_LIBRARY freetype.dll)
  find_program(JPEG_RUNTIME_LIBRARY jpeg62.dll)
  find_program(JPEGTURBO_RUNTIME_LIBRARY turbojpeg.dll)
  find_program(PNG_RUNTIME_LIBRARY libpng16.dll)
  find_program(SPNG_RUNTIME_LIBRARY spng.dll)
  find_program(TIFF_RUNTIME_LIBRARY tiff.dll)
  find_program(WEBP_RUNTIME_LIBRARY libwebp.dll)
  find_program(WEBPDECODER_RUNTIME_LIBRARY libwebpdecoder.dll)
  find_program(WEBPDEMUX_RUNTIME_LIBRARY libwebpdemux.dll)
  find_program(WEBPMUX_RUNTIME_LIBRARY libwebpmux.dll)
  find_program(LZMA_RUNTIME_LIBRARY liblzma.dll)
  find_program(SHARPYUV_RUNTIME_LIBRARY libsharpyuv.dll)
  find_program(YUV_RUNTIME_LIBRARY libyuv.dll)
  find_program(ZLIB_RUNTIME_LIBRARY z.dll)

  find_package_handle_standard_args(GD DEFAULT_MSG
                                    GD_LIBRARY GD_INCLUDE_DIR
                                    GD_RUNTIME_LIBRARY
                                    AOM_RUNTIME_LIBRARY
                                    AVIF_RUNTIME_LIBRARY
                                    BROTLI_RUNTIME_LIBRARY
                                    BROTLIDEC_RUNTIME_LIBRARY
                                    BROTLIENC_RUNTIME_LIBRARY
                                    BZ2_RUNTIME_LIBRARY
                                    EXPAT_RUNTIME_LIBRARY
                                    FONTCONFIG_RUNTIME_LIBRARY
                                    FREETYPE_RUNTIME_LIBRARY
                                    JPEG_RUNTIME_LIBRARY
                                    JPEGTURBO_RUNTIME_LIBRARY
                                    PNG_RUNTIME_LIBRARY
                                    SPNG_RUNTIME_LIBRARY
                                    TIFF_RUNTIME_LIBRARY
                                    WEBP_RUNTIME_LIBRARY
                                    WEBPDECODER_RUNTIME_LIBRARY
                                    WEBPDEMUX_RUNTIME_LIBRARY
                                    WEBPMUX_RUNTIME_LIBRARY
                                    LZMA_RUNTIME_LIBRARY
                                    SHARPYUV_RUNTIME_LIBRARY
                                    YUV_RUNTIME_LIBRARY
                                    ZLIB_RUNTIME_LIBRARY
  )

  set(GD_RUNTIME_LIBRARIES
    ${GD_RUNTIME_LIBRARY}
    ${AOM_RUNTIME_LIBRARY}
    ${AVIF_RUNTIME_LIBRARY}
    ${BROTLI_RUNTIME_LIBRARY}
    ${BROTLIDEC_RUNTIME_LIBRARY}
    ${BROTLIENC_RUNTIME_LIBRARY}
    ${BZ2_RUNTIME_LIBRARY}
    ${EXPAT_RUNTIME_LIBRARY}
    ${FONTCONFIG_RUNTIME_LIBRARY}
    ${FREETYPE_RUNTIME_LIBRARY}
    ${JPEG_RUNTIME_LIBRARY}
    ${JPEGTURBO_RUNTIME_LIBRARY}
    ${PNG_RUNTIME_LIBRARY}
    ${SPNG_RUNTIME_LIBRARY}
    ${TIFF_RUNTIME_LIBRARY}
    ${WEBP_RUNTIME_LIBRARY}
    ${WEBPDECODER_RUNTIME_LIBRARY}
    ${WEBPDEMUX_RUNTIME_LIBRARY}
    ${WEBPMUX_RUNTIME_LIBRARY}
    ${LZMA_RUNTIME_LIBRARY}
    ${SHARPYUV_RUNTIME_LIBRARY}
    ${YUV_RUNTIME_LIBRARY}
    ${ZLIB_RUNTIME_LIBRARY}
  )
else()
  find_package_handle_standard_args(GD DEFAULT_MSG
                                    GD_LIBRARY GD_INCLUDE_DIR)
endif()

mark_as_advanced(GD_INCLUDE_DIR GD_LIBRARY GD_RUNTIME_LIBRARY)

set(GD_INCLUDE_DIRS ${GD_INCLUDE_DIR})
set(GD_LIBRARIES ${GD_LIBRARY})

find_package(PkgConfig)
if(PkgConfig_FOUND)
  pkg_check_modules(GDLIB gdlib>=2.0.33)
  if(NOT GDLIB_FOUND)
    set(GD_FOUND 0)
    unset(GD_LIBRARY)
  endif()
endif()

if(GD_LIBRARY)
  find_program(GDLIB_CONFIG gdlib-config)
  if(GDLIB_CONFIG)
    message(STATUS "Found gdlib-config: ${GDLIB_CONFIG}")
    execute_process(COMMAND ${GDLIB_CONFIG} --features
                    OUTPUT_VARIABLE GD_FEATURES
                    OUTPUT_STRIP_TRAILING_WHITESPACE
                    COMMAND_ERROR_IS_FATAL ANY)
    message(STATUS "Detected GD features: ${GD_FEATURES}")
    string(REPLACE " " ";" GD_FEATURES_LIST ${GD_FEATURES})
    if("GD_PNG" IN_LIST GD_FEATURES_LIST)
      set(HAVE_GD_PNG 1)
    endif()
    if("GD_JPEG" IN_LIST GD_FEATURES_LIST)
      set(HAVE_GD_JPEG 1)
    endif()
    if("GD_XPM" IN_LIST GD_FEATURES_LIST)
      set(HAVE_GD_XPM 1)
    endif()
    if("GD_FONTCONFIG" IN_LIST GD_FEATURES_LIST)
      set(HAVE_GD_FONTCONFIG 1)
    endif()
    if("GD_FREETYPE" IN_LIST GD_FEATURES_LIST)
      set(HAVE_GD_FREETYPE 1)
    endif()
  elseif(APPLE OR GDLIB_FOUND)
    # APPLE: At time of writing, Macports does not package libgd. So assume the
    #   user obtained this through Homebrew and hard code the options the
    #   Homebrew package enables.
    # GDLIB_FOUND: pkg-config found libgd for us above. Hardcode the feature set
    #   that is typically enabled in ecosystems that ship .pc files.
    set(HAVE_GD_PNG 1)
    set(HAVE_GD_JPEG 1)
    set(HAVE_GD_FONTCONFIG 1)
    set(HAVE_GD_FREETYPE 1)
  else()
    message(
      WARNING
      "gdlib-config/gdlib pkgconfig not found; skipping feature checks")
  endif()
endif()
