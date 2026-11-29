# weechat's Python plugin must find the target's Python headers, not the host's.
inherit python3-dir
EXTRA_OECMAKE:append = " -DPython_INCLUDE_DIR=${STAGING_INCDIR}/${PYTHON_DIR}"
