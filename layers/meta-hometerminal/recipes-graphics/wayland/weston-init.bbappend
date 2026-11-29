# weston-init is not in the image (pc-grafica starts Weston), but it is
# still built: without Xwayland in weston, it must not ask for it either.
PACKAGECONFIG:remove = "xwayland"
