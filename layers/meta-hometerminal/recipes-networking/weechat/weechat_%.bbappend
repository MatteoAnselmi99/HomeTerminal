# Il plugin Python di weechat: FindPython di CMake cerca negli header di
# entrambi i sysroot e, quando c'e' anche python3-native, prende quelli
# del PC (x86_64): "LONG_BIT definition appears wrong for platform".
# Successo ricostruendo dopo l'aggiunta di "pam" alla distro. Gli header
# giusti sono quelli della scheda, nel sysroot della recipe.
inherit python3-dir
EXTRA_OECMAKE:append = " -DPython_INCLUDE_DIR=${STAGING_INCDIR}/${PYTHON_DIR}"
